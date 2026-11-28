#!/usr/bin/env python3
"""Exercise the actual retained-arena map wrapper with coalesced descriptors."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parent.parent
source = (root / 'edk2/KotlPkg/Library/LegacyPlatformLib/Adapter.c').read_text()
wrapper = source[source.index('static EFI_STATUS runtime_map('):source.index('EFI_STATUS KotlEdkValidateRuntime(')]
harness = r'''
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "efi.h"
static struct {uint64_t ram_base,ram_size;} Info={0x100000000ULL,0x80000000};
static uint64_t RetainedBase=0x17f000000ULL;
struct extended {EFI_MEMORY_DESCRIPTOR d; uint64_t extension;};
static struct extended input[3];
static UINTN count;
static EFI_STATUS core(UINTN *bytes,EFI_MEMORY_DESCRIPTOR *map,UINTN *key,UINTN *stride,uint32_t *version) {
 UINTN capacity=*bytes;*bytes=count*sizeof(input[0]);*stride=sizeof(input[0]);*version=1;*key=42;
 if(capacity<*bytes)return EFI_BUFFER_TOO_SMALL;
 memcpy(map,input,*bytes);return EFI_SUCCESS;
}
static EFI_STATUS (*CoreMap)(UINTN*,EFI_MEMORY_DESCRIPTOR*,UINTN*,UINTN*,uint32_t*)=core;
'''
checks = r'''
int main(void) {
 struct extended output[8];UINTN bytes,key,stride;uint32_t version;
 /* One merged allocation crosses both retained-arena boundaries. */
 count=1;input[0]=(struct extended){{.Type=EfiBootServicesData,.PhysicalStart=0x17efff000ULL,
 .VirtualStart=0x27efff000ULL,.NumberOfPages=0x1002,.Attribute=8},0x123456789abcdef0ULL};
 bytes=0;assert(runtime_map(&bytes,0,&key,&stride,&version)==EFI_BUFFER_TOO_SMALL);
 assert(bytes==3*sizeof(output[0]));
 bytes=sizeof(input[0]);assert(runtime_map(&bytes,(void*)output,&key,&stride,&version)==EFI_BUFFER_TOO_SMALL);
 assert(bytes==3*sizeof(output[0]));
 bytes=sizeof(output);assert(!runtime_map(&bytes,(void*)output,&key,&stride,&version));
 assert(bytes==3*sizeof(output[0]) && key==42 && version==1);
 assert(output[0].d.Type==EfiBootServicesData && output[0].d.NumberOfPages==1);
 assert(output[1].d.Type==EfiReservedMemoryType && output[1].d.PhysicalStart==RetainedBase && output[1].d.NumberOfPages==0x1000);
 assert(output[2].d.Type==EfiBootServicesData && output[2].d.PhysicalStart==0x180000000ULL && output[2].d.NumberOfPages==1);
 for(unsigned i=0;i<3;i++) {
  assert(output[i].extension==input[0].extension && output[i].d.Attribute==8);
  assert(output[i].d.VirtualStart==output[i].d.PhysicalStart+0x100000000ULL);
 }
 /* Runtime attributes and adjacent unrelated descriptors survive expansion. */
 count=3;input[2]=input[0];input[2].d.PhysicalStart=0x180002000ULL;input[2].d.NumberOfPages=1;
 input[1]=input[0];input[1].d.Attribute|=1ULL<<63;input[1].d.Type=EfiRuntimeServicesCode;
 input[0].d.PhysicalStart=0x100000000ULL;input[0].d.NumberOfPages=1;
 bytes=sizeof(output);assert(!runtime_map(&bytes,(void*)output,&key,&stride,&version));
 assert(bytes==5*sizeof(output[0]));
 for(unsigned i=1;i<4;i++)assert(output[i].d.Type==EfiRuntimeServicesCode && output[i].d.Attribute==(8ULL|(1ULL<<63)));
 assert(output[0].d.PhysicalStart==0x100000000ULL && output[4].d.PhysicalStart==0x180002000ULL);
 puts("PASS: retained-arena descriptor splitting, capacity, runtime attributes and extensions");
}
'''
with tempfile.TemporaryDirectory(prefix='kotl-map-') as temp:
    c = Path(temp) / 'test.c'
    exe = Path(temp) / 'test'
    c.write_text(harness + wrapper + checks)
    subprocess.run(['cc', '-std=c11', '-Wall', '-Wextra', '-Werror', '-I', str(root / 'include'), str(c), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
