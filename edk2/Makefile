ROOT := ..
OUT := $(ROOT)/build/edk2-flash
CROSS ?= $(abspath $(ROOT)/toolchain/bin/alpha-linux-gnu-)
CC = $(CROSS)gcc
LD = $(CROSS)ld
CFLAGS = -std=gnu11 -O2 -g -Wall -Wextra -Werror -ffreestanding -fno-delete-null-pointer-checks -fno-builtin -fno-stack-protector -fno-pic -fno-pie -fno-asynchronous-unwind-tables -mno-fp-regs -mcpu=ev67 -mlarge-data -G0 -DKOTL_NATIVE -I$(ROOT)/include -I$(ROOT)/firmware -I$(ROOT)/firmware/kotl
all: $(OUT)/kotl-edk2-flash.bin
$(OUT):
	mkdir -p $@
$(OUT)/stage1.o: $(ROOT)/firmware/kotl/stage1.S | $(OUT)
	$(CC) $(CFLAGS) -c $< -o $@
$(OUT)/stage1-c.o: $(ROOT)/firmware/kotl/stage1.c $(ROOT)/firmware/kotl/kotl.h | $(OUT)
	$(CC) $(CFLAGS) -c $< -o $@
$(OUT)/fdt.o: $(ROOT)/firmware/kotl/fdt.c $(ROOT)/firmware/kotl/kotl.h | $(OUT)
	$(CC) $(CFLAGS) -c $< -o $@
$(OUT)/blob.S: $(ROOT)/build/edk2/sec.bin | $(OUT)
	python3 -c 'from pathlib import Path; Path("$@").write_text(".section .rodata\n.balign 8\n.global native_firmware_start,native_firmware_end\nnative_firmware_start:\n.incbin \"$(abspath $<)\"\nnative_firmware_end:\n.section .note.GNU-stack,\"\",@progbits\n")'
$(OUT)/blob.o: $(OUT)/blob.S
	$(CC) $(CFLAGS) -c $< -o $@
$(OUT)/stage1.elf: $(OUT)/stage1.o $(OUT)/stage1-c.o $(OUT)/fdt.o $(OUT)/blob.o $(ROOT)/firmware/kotl/stage1.ld
	$(LD) -T $(ROOT)/firmware/kotl/stage1.ld -o $@ $(filter %.o,$^)
$(OUT)/kotl-edk2-flash.bin: $(OUT)/stage1.elf
	$(CROSS)objcopy -O binary -j .text -j .rodata -j .data -j .got $< $@
