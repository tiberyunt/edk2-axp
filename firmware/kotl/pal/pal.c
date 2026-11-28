/* QEMU Emulation PALcode.

   Copyright (C) 2011 Richard Henderson

   This file is part of QEMU PALcode.

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 2 of the License or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the text
   of the GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program; see the file COPYING.  If not see
   <http://www.gnu.org/licenses/>.  */
/* Modified 2026-11-28 for Kotl EV9 F-level firmware and retained UEFI handoff. */

/* OSF/1 ABI adapted from QEMU PALcode (GPL-2.0-or-later).
 * The EV9 hardware owns translation; no emulator-private Alpha IPRs are used. */
#include "pal.h"
void *memcpy(void *dest,const void *src,unsigned long size)
{
    unsigned char *d=dest;const unsigned char *s=src;
    while(size--)*d++=*s++;
    return dest;
}
static const uint64_t *info(void) { return (const uint64_t *)PR_READ(0x10e); }
static PAL_STATE *state(void)
{
    const uint64_t *p=info();
    return (PAL_STATE *)(p[6]+PR_READ(0)*p[7]);
}
static uint64_t third(uint64_t value)
{
    uint64_t high;
    __asm__("umulh %1,%2,%0":"=r"(high):"r"(value),"r"(0xaaaaaaaaaaaaaaabULL));
    return high>>1;
}
static void putc(char c) { pal_ksi(4,(unsigned char)c,info()); }
static void message(const char *p) { while(*p)putc(*p++); }
static void hexadecimal(uint64_t value)
{
    for(int bit=60;bit>=0;bit-=4)putc("0123456789abcdef"[(value>>bit)&15]);
}
static void fatal(void) __attribute__((noreturn));
static void fatal(void)
{
    message("Kotl PAL: unsupported or fatal exception cause=");hexadecimal(PR_READ(0x102));
    message(" pc=");hexadecimal(PR_READ(0x101));
    message(" value=");hexadecimal(PR_READ(0x103));message("\r\n");
    pal_ksi(3,0,info());
    for(;;){}
}
void pal_nested_fault(void) { message("Kotl PAL: nested F fault\r\n");fatal(); }
/* PAL may touch OS-owned RAM, never retained firmware or its own private data.
 * The public bootstrap PCBs occupy a reserved, kernel-accessible RAM window. */
static int physical(uint64_t pa,uint64_t bytes)
{
    if(!bytes || pa+bytes<pa)return 0;
    if(pa>=0x100400000ULL && pa+bytes<=0x100600000ULL)return 1;
    const uint64_t *map=(void *)info()[11];
    for(unsigned i=0;i<map[0];i++) {
        const uint64_t *m=map+1+4*i;
        if(!m[2] && pa>=m[0] && bytes<=m[1] && pa-m[0]<=m[1]-bytes)return 1;
    }
    return 0;
}
static uint64_t load_phys(uint64_t pa)
{
    if((pa&7) || !physical(pa,8))fatal();
    return *(volatile uint64_t *)pa;
}
/* Walk the current root to access an OSF frame without risking a recursive
 * fault or accidentally using F's untranslated address space for a K pointer. */
static uint64_t translate(uint64_t va,int write)
{
    uint64_t root=(va>>63)?PR_READ(0xb):PR_READ(0xa);
    unsigned legacy=(root&4)!=0,granule=legacy?13:(root&3)==1?12:(root&3)==2?13:14;
    unsigned bits=legacy||granule==13?10:granule==12?9:11;
    unsigned levels=legacy||granule==14?3:4,sign=legacy?42:47;
    if((int64_t)va>>sign!=(int64_t)va>>63)fatal();
    uint64_t table=root&~4095ULL;
    for(int l=levels-1;l>=0;l--) {
        unsigned shift=granule+l*bits,width=l==(int)levels-1?(legacy?9:47-shift):bits;
        uint64_t slot=table+((va>>shift)&((1ULL<<width)-1))*8;
        /* Only the private K root and shared KSEG tables are PAL-owned. */
        if((slot&7) || (!physical(slot,8) &&
           !(slot>=info()[6] && slot+8<=info()[6]+0x800000)))fatal();
        uint64_t e=*(volatile uint64_t *)slot;
        if(!(e&1))fatal();
        if(legacy) {
            table=(e>>32)<<13;
            if(!(e&0x100) || (e&0x80))fatal();
            if(l)continue;
            if(write?(!(e&0x1000)||(e&4)):(e&2))fatal();
        } else {
            table=e&0xffffffff000ULL;
            if(!(e&14)){if(!l)fatal();continue;}
            if((e&16) || !(e&(write?4:2)) || (table&((1ULL<<shift)-1)))fatal();
        }
        uint64_t pa=table|(va&((1ULL<<shift)-1));
        if(!physical(pa,8))fatal();
        return pa;
    }
    fatal();
}
static uint64_t load_virtual(uint64_t va) { if(va&7)fatal();return load_phys(translate(va,0)); }
static void store_virtual(uint64_t va,uint64_t v)
{
    if(va&7)fatal();
    *(volatile uint64_t *)translate(va,1)=v;
}
static void interrupts(uint64_t *r)
{
    PAL_STATE *s=state();
    /* EV9 has class masks rather than the OSF IPL register. */
    uint64_t mask=(s->ipl<6?1:0)|(s->ipl<5?2:0)|(s->ipl<4?4:0)|(s->ipl<6?8:0);
    PR_WRITE(8,mask);
    if(((r[32]>>8)&3)==0)r[32]=0;
    else r[32]=0x100|(s->ipl<7);
}
/* KSEG uses ordinary legacy PTEs. Allocate tables on demand from a bounded
 * F-only pool; never re-use an OS-owned page for PAL metadata. */
typedef struct { uint64_t lock,next; } POOL;
static uint64_t *kroot(void) { return (void *)((uint64_t)state()+0x4000); }
static void shadow(void)
{
    PAL_STATE *s=state();
    uint64_t root=PR_READ(0xb);
    if(!(root&4))return;
    uint64_t *dst=kroot();
    if(!s->os_root)s->os_root=root&~7ULL;
    for(unsigned i=256;i<512;i++)dst[i]=load_phys(s->os_root+i*8);
    PR_WRITE(0xb,(uint64_t)dst|6);
}
static uint64_t table_alloc(POOL *pool)
{
    uint64_t next=pool->next?pool->next:info()[6]+0x104000;
    if(next+8192>info()[6]+0x800000)fatal();
    pool->next=next+8192;
    for(unsigned i=0;i<1024;i++)((uint64_t *)next)[i]=0;
    return next;
}
static int kseg_refill(uint64_t va,uint64_t saved)
{
    if(((saved>>8)&3)!=1 || !(PR_READ(0xb)&4) ||
       (va>>41)!=0x7ffffeULL)return 0;
    uint64_t pa=va&((1ULL<<41)-1);
    /* KSEG is kernel-only. PMAs still restrict access to retained firmware. */
    if(!physical(pa&~8191ULL,8192) &&
       !(pa>=0x02000000 && pa<0x60000000) &&
       !(pa>=0x80000000 && pa<0x100000000ULL) &&
       !(pa>=0x10000000000ULL && pa<0x20000000000ULL))return 0;
    POOL *pool=(void *)(info()[6]+0x100000);
    while(__sync_lock_test_and_set(&pool->lock,1)){}
    uint64_t *top=(void *)(info()[6]+0x102000),*mid,*leaf;
    unsigned a=(va>>33)&255,b=(va>>23)&1023,c=(va>>13)&1023;
    if(!top[a])top[a]=(table_alloc(pool)>>13)<<32|0x101;
    mid=(void *)((top[a]>>32)<<13);
    if(!mid[b])mid[b]=(table_alloc(pool)>>13)<<32|0x101;
    leaf=(void *)((mid[b]>>32)<<13);
    leaf[c]=(pa>>13)<<32|0x1111;
    kroot()[a]=top[a];
    __sync_lock_release(&pool->lock);
    PR_WRITE(0x18,va);
    return 1;
}
static uint64_t mm_reason(uint64_t va,int access,uint64_t saved)
{
    uint64_t root=va>>63?PR_READ(0xb):PR_READ(0xa);
    if(!(root&4))return 0;
    uint64_t table=root&~4095ULL;
    for(int l=2;l>=0;l--) {
        unsigned width=l==2?9:10;
        uint64_t slot=table+((va>>(13+10*l))&((1ULL<<width)-1))*8;
        if(!physical(slot,8) && !(slot>=info()[6] && slot+8<=info()[6]+0x800000))return 1;
        uint64_t e=*(volatile uint64_t *)slot;
        if(!(e&1))return 0;
        unsigned user=((saved>>8)&3)==0;
        unsigned bit=l||!user?8:9;
        if(!(e&(1ULL<<bit)))return 1;
        table=(e>>32)<<13;
        if(l)continue;
        if(access==1 && !(e&(1ULL<<(user?13:12))))return 1;
        if(access<0 && (e&8))return 3;
        if(access==0 && (e&2))return 2;
        if(access==1 && (e&4))return 4;
        return 1;
    }
    return 0;
}
static void enter_os(uint64_t *r,unsigned which,uint64_t a0,uint64_t a1,uint64_t a2,int advance)
{
    PAL_STATE *s=state();
    if(which>=6 || !s->entry[which])fatal();
    uint64_t user=((r[32]>>8)&3)==0;
    uint64_t sp=user?s->ksp:r[30],ps=user?8:s->ipl;
    if(user)s->usp=r[30];
    if(sp<48 || (sp&15))fatal();
    sp-=48;
    store_virtual(sp,ps);store_virtual(sp+8,r[31]+(advance?4:0));
    store_virtual(sp+16,r[29]);
    for(unsigned i=0;i<3;i++)store_virtual(sp+24+i*8,r[16+i]);
    r[30]=sp;r[31]=s->entry[which];r[29]=s->kgp;
    r[16]=a0;r[17]=a1;r[18]=a2;r[32]=0x100;
    if(which==0)s->ipl=a0==0?6:a0==1?5:a0==2?7:a0==4?6:4;
    interrupts(r);
}
static void return_os(uint64_t *r,int syscall)
{
    PAL_STATE *s=state();uint64_t sp=r[30];
    uint64_t ps=syscall?8:load_virtual(sp)&15;
    r[31]=load_virtual(sp+8)&~3ULL;r[29]=load_virtual(sp+16);
    if(!syscall)for(unsigned i=0;i<3;i++)r[16+i]=load_virtual(sp+24+i*8);
    sp+=48;
    s->ipl=(ps&8)?0:ps&7;
    if(ps&8){s->ksp=sp;r[30]=s->usp;r[32]=0;}
    else {r[30]=sp;r[32]=0x100;}
    interrupts(r);
}
static void context(uint64_t *r,uint64_t pcbb,int save)
{
    PAL_STATE *s=state();
    if((pcbb&63) || !physical(pcbb,64))fatal();
    uint64_t *pcb=(void *)pcbb,old=s->pcbb,cc=pal_rpcc();
    if(save) {
        if(!physical(old,64))fatal();
        uint64_t *prev=(void *)old;
        prev[0]=r[30];prev[1]=s->usp;prev[4]=PR_READ(0xd);
        prev[5]=(prev[5]&~1ULL)|((PR_READ(1)>>3)&1);
        *(uint32_t *)(prev+3)=(uint32_t)cc+(uint32_t)(cc>>32);
    }
    uint64_t root=pcb[2]<<13;
    if(pcb[2]>(0xfffffffffffULL>>13) || !physical(root,8192) || (pcb[0]&15))fatal();
    PR_WRITE(0xc,(pcb[3]>>32)&65535);
    s->pcbb=pcbb;s->usp=pcb[1];s->ksp=pcb[0];r[30]=pcb[0];
    PR_WRITE(0xd,pcb[4]);PR_WRITE(1,(PR_READ(1)&~24ULL)|((pcb[5]&1)?8:0));
    pal_ksi(18,(uint32_t)pcb[3]-(uint32_t)pal_rpcc(),info());
    PR_WRITE(0xa,root|6);PR_WRITE(0xb,(root+4096)|6);
    s->os_root=root+4096;shadow();PR_WRITE(0x1a,0);
    r[0]=old;
}
extern void pal_start_kernel(const KOTL_OS_HANDOFF *) __attribute__((noreturn));
void pal_reset_c(const uint64_t *p,uint64_t hart,uint64_t reason)
{
    if(p!=info() || p[0]!=(0x100ULL<<32|0x10000) || p[7]!=65536)fatal();
    if(hart || reason)for(;;){} /* HWRPB secondary restart is a separate platform ABI. */
    const KOTL_OS_HANDOFF *h=(void *)p[16];
    if(!h || h->magic!=KOTL_HANDOFF_MAGIC || h->size!=sizeof(*h))fatal();
    PAL_STATE *s=state();s->ksp=h->stack;
    s->pcbb=0x100400000ULL+hart*64;
    uint64_t *pcb=(void *)s->pcbb;
    for(unsigned i=0;i<8;i++)pcb[i]=0;
    pcb[0]=h->stack;pcb[2]=(h->root_u&~8191ULL)>>13;
    message("Kotl PAL: UNIX / OSF-1 personality entering kernel\r\n");
    KOTL_OS_HANDOFF start=*h;
    PR_WRITE(0xa,h->root_u);PR_WRITE(0xb,h->root_k);
    shadow();
    start.root_k=PR_READ(0xb);
    pal_start_kernel(&start);
}
void pal_dispatch(uint64_t *r)
{
    uint64_t cause=r[33],call=r[34],saved=r[32];
    PAL_STATE *s=state();
    if(((saved>>8)&3)==3)fatal();
    if(cause!=11) {
        if(cause>=2 && cause<=7) {
            if((cause==3 || cause==5 || cause==7) && kseg_refill(call,saved))return;
            /* EV9 distinguishes page faults from physical-access faults.
             * Legacy FOR/FOW/FOE are resolved from the leaf PTE below. */
            int access=cause==2||cause==3?-1:cause>=6?1:0;
            uint64_t mm=(cause==2||cause==4||cause==6)?1:mm_reason(call,access,saved);
            enter_os(r,2,call,mm,(uint64_t)(int64_t)access,0);return;
        }
        if(cause>>63) {
            unsigned irq=cause&63;
            if(irq==0)*(volatile uint64_t *)(info()[9]+0x1000+PR_READ(0)*8)=0;
            if(irq==1)*(volatile uint64_t *)(info()[9]+0x100+PR_READ(0)*8)=UINT64_MAX;
            if(irq==5)s->mces|=1;
            enter_os(r,0,irq==0?0:irq==1?1:irq==2?3:irq==3?4:2,0,0,0);return;
        }
        if(cause==9){enter_os(r,1,call,0,0,1);return;}
        if(cause==8) {
            uint64_t instruction=load_phys(translate(r[31]&~7ULL,0));
            instruction=(instruction>>((r[31]&4)*8))&0xffffffff;
            enter_os(r,4,call,instruction>>26,(instruction>>21)&31,1);return;
        }
        enter_os(r,3,cause==1?3:4,0,0,1);return;
    }
    /* Privileged calls from U are illegal even if a future emulator lets
     * one reach this vector. Unprivileged calls retain the caller's mode. */
    if(call<0x40 && ((saved>>8)&3)!=1) { enter_os(r,3,4,0,0,1);return; }
    switch(call) {
    case 0: pal_ksi(2,0,info());for(;;){}
    case 0x09:
        switch(r[16]) {
        case 3:r[0]=pal_ksi(17,0,info()).value;break;
        case 7: { uint64_t t=pal_ksi(6,0,info()).value;uint64_t q=third(t);r[0]=q*125+third((t-q*3)*125);break; }
        case 0x100:r[0]=pal_ksi(4,r[17],info()).value;break;
        case 0x102:pal_ksi(3,0,info());for(;;){}
        case 0x140:
            r[0]=(r[17]<=0x90 && !(r[17]&7))?*(volatile uint64_t *)(info()[18]+r[17]):(uint64_t)-3;
            break;
        case 0x141: {
            uint64_t off=r[17],v=r[18];int valid=0;
            switch(off) {
            case 0:valid=v<=1;break;
            case 8:valid=!(v&0x3fff) && physical(v,0x200000);break;
            case 0x10:case 0x18:case 0x50:valid=v==0;break;
            case 0x30:case 0x60:valid=!(v&31) && physical(v,4096);break;
            case 0x38:case 0x68:valid=!v || (v>=2 && v<=128 && !(v&(v-1)));break;
            case 0x48:case 0x78:valid=1;break;
            }
            if(valid){*(volatile uint64_t *)(info()[18]+off)=v;__asm__ volatile("mb":::"memory");r[0]=0;}
            else r[0]=(uint64_t)-3;
            break;
        }
        case 0x131:
            if(r[17]<=1){*(volatile uint64_t *)(info()[17]+0x2020)=r[17];r[0]=0;}
            else r[0]=(uint64_t)-3;
            break;
        case 0x130:r[0]=*(volatile uint64_t *)(info()[17]+0x2018);break;
        case 0x110:r[0]=pal_ksi(6,0,info()).value;break;
        case 0x111:*(volatile uint64_t *)(info()[9]+0x100+PR_READ(0)*8)=r[17];r[0]=0;break;
        case 0x120:r[0]=*(volatile uint32_t *)(info()[8]+0x10000+PR_READ(0)*0x1000);break;
        case 0x121:
            if(r[17]<16){*(volatile uint64_t *)(info()[8]+0x10200+PR_READ(0)*0x1000+r[17]*8)=r[18];r[0]=0;}
            else r[0]=(uint64_t)-3;
            break;
        case 0x122:
            r[0]=r[17]<16?*(volatile uint64_t *)(info()[8]+0x10200+PR_READ(0)*0x1000+r[17]*8):(uint64_t)-3;
            break;
        case 0x101:{PAL_KSI_RESULT v=pal_ksi(5,0,info());r[0]=v.error?(uint64_t)-1:v.value;break;}
        default:r[0]=(uint64_t)-2;break;
        }break;
    case 0x0a: /* OSF SWPPAL variant is 2; the KPAL personality ID is 1. */
        if(r[16]!=2){r[0]=1;break;}
        context(r,r[18],0);s->vpt=r[19];r[31]=r[17];r[26]=r[17];r[27]=r[20];
        r[0]=0;interrupts(r);return;
    case 0x0d:
        if(r[16]<16) {
            const uint64_t *ids=(void *)info()[3];
            for(unsigned i=0;i<info()[2];i++)if(ids[i]==r[16])
                *(volatile uint64_t *)(info()[9]+0x1000+r[16]*8)=1;
        }break;
    case 0x10:r[0]=s->mces;break;
    case 0x11:s->mces=(s->mces&~(r[16]&7)&~24ULL)|(r[16]&24);break;
    case 0x2b:
        PR_WRITE(1,(PR_READ(1)&~24ULL)|((r[16]&1)?8:0));
        if(physical(s->pcbb,64)) {
            uint64_t *pcb=(void *)s->pcbb;pcb[5]=(pcb[5]&~1ULL)|(r[16]&1);
        }break;
    case 0x2d:s->vpt=r[16];break;
    case 0x30:context(r,r[16],1);break;
    case 0x31:s->sysval=r[16];break;
    case 0x32:r[0]=s->sysval;break;
    case 0x33:
        shadow();if((int64_t)r[16]<0)PR_WRITE(0x1a,0);else PR_WRITE(0x18,r[17]);break;
    case 0x34:if(r[17]<6)s->entry[r[17]]=r[16]&~3ULL;break;
    case 0x35:r[0]=s->ipl;s->ipl=r[16]&7;interrupts(r);break;
    case 0x36:r[0]=s->ipl|(((saved>>8)&3)==0?8:0);break;
    case 0x37:s->kgp=r[16];break;
    case 0x38:s->usp=r[16];break;
    case 0x3a:r[0]=s->usp;break;
    case 0x3c:r[0]=PR_READ(0);break;
    case 0x3d:return_os(r,1);return;
    case 0x3e:r[0]=0;break; /* WTINT: legal spurious wakeup. */
    case 0x3f:return_os(r,0);return;
    case 0x80:case 0x81:case 0xaa:enter_os(r,3,call==0x80?0:call==0x81?1:2,0,0,1);return;
    case 0x83:enter_os(r,5,r[16],r[17],r[18],1);return;
    default:enter_os(r,3,4,0,0,1);return;
    }
    r[31]+=4;
}
