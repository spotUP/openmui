# muiscreen.library for AmigaOS 3 (OpenMUI's own, MUI 3.8's function table)
ROOT := $(abspath ../../..)
BUILD ?= $(ROOT)/build/muimaster
CC := m68k-amigaos-gcc
OUT := $(BUILD)/Libs/muiscreen.library
CFLAGS := -Os -m68000 -noixemul -fno-builtin -ffreestanding -Wall -Wno-pointer-sign \
  -I$(ROOT)/workbench/libs/muimaster/include -I$(BUILD)/SDK/include
all: $(OUT)
$(OUT): start.s muiscreen.c GNUmakefile
	@mkdir -p $(@D) $(BUILD)/muiscreen
	$(CC) $(CFLAGS) -c start.s -o $(BUILD)/muiscreen/start.o
	$(CC) $(CFLAGS) -c muiscreen.c -o $(BUILD)/muiscreen/muiscreen.o
	$(CC) -m68000 -noixemul -nostartfiles -nostdlib -Wl,-Map,$(BUILD)/muiscreen/map.txt \
	  -o $@ $(BUILD)/muiscreen/start.o $(BUILD)/muiscreen/muiscreen.o -lgcc
	@! grep -q 'libnix\|libamiga\|libstubs' $(BUILD)/muiscreen/map.txt || \
	  { echo 'muiscreen.library: C library linked in' >&2; rm -f $@; exit 1; }
.PHONY: all
