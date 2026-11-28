ROOT := ..
SOURCE := $(ROOT)/third_party/grub-2.12
MODE ?= native
OUT := $(ROOT)/build/grub-$(MODE)
CROSS ?= $(abspath $(ROOT)/toolchain/bin/alpha-linux-gnu-)
CC = $(CROSS)gcc
LD = $(CROSS)ld
CFLAGS = -std=gnu11 -Os -g -ffreestanding -fno-builtin -fno-stack-protector -fno-pic -fno-pie -fno-asynchronous-unwind-tables -ffunction-sections -fdata-sections -mno-fp-regs -mcpu=ev67 -mlarge-data -G0 -fshort-wchar -DGRUB_KERNEL -Iinclude -I$(OUT) -I$(SOURCE)/include -I$(SOURCE)/grub-core/lib/posix_wrap -I$(ROOT)/include -I$(ROOT)/firmware
ifeq ($(MODE),native)
CFLAGS += -DKOTL_NATIVE
LINK := $(ROOT)/firmware/kotl/apps.ld
BASE := 0x101000000
else
LINK := $(ROOT)/apps/link.ld
BASE := 0xfffffc0001000000
endif
CORE = buffer command corecmd device disk env err file fs list main misc parser partition rescue_parser rescue_reader term verifiers mm time compiler-rt
SOURCES = $(addprefix kern/,$(addsuffix .c,$(CORE))) kern/efi/efi.c term/efi/console.c kern/generic/millisleep.c lib/division.c
NORMAL = main cmdline dyncmd auth autofs color completion menu menu_entry menu_text misc crypto term context charset
SCRIPT = main script execute function lexer argv
SOURCES += $(addprefix normal/,$(addsuffix .c,$(NORMAL))) $(addprefix script/,$(addsuffix .c,$(SCRIPT))) commands/menuentry.c unidata.c lib/getline.c lib/crypto.c lib/envblk.c lib/datetime.c lib/dummy/datetime.c fs/fat.c fs/fshelp.c commands/ls.c commands/cat.c commands/echo.c commands/sleep.c commands/test.c commands/extcmd.c commands/boot.c commands/terminal.c io/bufio.c lib/arg.c
OBJECTS = $(addprefix $(OUT)/,$(SOURCES:.c=.o)) $(OUT)/entry.o $(OUT)/port.o $(OUT)/static.o $(OUT)/division.o $(OUT)/setjmp.o $(OUT)/disk.o $(OUT)/selftest.o $(OUT)/linux.o $(OUT)/trampoline.o $(OUT)/grub_script.tab.o $(OUT)/grub_script.yy.o
.PHONY: all
all: $(OUT)/GRUBAXP64.EFI
$(OUT):
	mkdir -p $@
$(OUT)/%.o: $(SOURCE)/grub-core/%.c include/config.h Makefile | $(OUT)
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@
$(OUT)/port.o: port/efi.c include/config.h Makefile | $(OUT)
	$(CC) $(CFLAGS) -c $< -o $@
$(OUT)/static.o: port/static.c include/config.h Makefile | $(OUT)
	$(CC) $(CFLAGS) -c $< -o $@
$(OUT)/%.o: port/%.S Makefile | $(OUT)
	$(CC) $(CFLAGS) -c $< -o $@
$(OUT)/entry.o: $(ROOT)/apps/entry.S $(ROOT)/firmware/kotl/ksi-call.S Makefile | $(OUT)
	$(CC) $(CFLAGS) -c $< -o $@
$(OUT)/grub.elf: $(OBJECTS) $(LINK)
	$(LD) --emit-relocs --gc-sections -T $(LINK) -o $@ $(OUT)/entry.o $(filter-out $(OUT)/entry.o,$(OBJECTS))
$(OUT)/GRUBAXP64.EFI: $(OUT)/grub.elf $(ROOT)/scripts/elf-to-pe.py
	python3 $(ROOT)/scripts/elf-to-pe.py $< $@ --base $(BASE) --relocatable

$(OUT)/grub_script.tab.h: $(SOURCE)/grub-core/script/parser.y | $(OUT)
	cd $(OUT) && bison -d -p grub_script_yy -b grub_script $(abspath $<)
$(OUT)/grub_script.tab.c: $(OUT)/grub_script.tab.h
$(OUT)/grub_script.yy.h: $(SOURCE)/grub-core/script/yylex.l $(OUT)/grub_script.tab.h
	flex -o $(OUT)/grub_script.yy.c --header-file=$@ $<
$(OUT)/grub_script.yy.c: $(OUT)/grub_script.yy.h
$(OUT)/script/lexer.o: $(OUT)/grub_script.tab.h $(OUT)/grub_script.yy.h
$(OUT)/grub_script.%.o: $(OUT)/grub_script.%.c
	$(CC) $(CFLAGS) -c $< -o $@
$(OUT)/disk.o: port/disk.c include/config.h Makefile | $(OUT)
	$(CC) $(CFLAGS) -c $< -o $@

$(OUT)/selftest.o: port/selftest.c include/config.h Makefile | $(OUT)
	$(CC) $(CFLAGS) -c $< -o $@

$(OUT)/linux.o: port/linux.c include/config.h Makefile | $(OUT)
	$(CC) $(CFLAGS) -c $< -o $@

$(OUT)/linux.o: include/kotl-linux-boot.h
