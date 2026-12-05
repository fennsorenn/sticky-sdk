# app.mk - build a seed native app (loadable ELF) for the reTerminal Sticky.
#
# Usage in an app's Makefile:
#
#   APP     := mtg
#   SRCS    := src/main.c
#   SDK_DIR ?= ../sdk
#   include $(SDK_DIR)/mk/app.mk
#
# Output: build/$(APP).app.elf
#
# Install on the device (OS must use the 32 MB layout with the apps partition):
#   make install SLOT=0 PORT=/dev/ttyACM0
# Each app needs its own SLOT (0-15). Writing a slot reboots the device.
#
# Apps only use the host through sticky_api_t, so no ESP-IDF install is needed:
# just the Xtensa GCC that PlatformIO already downloads for the OS build.
# Flags mirror elf_loader's project_elf() (esp-iot-solution, elf_loader 2.1.0).

SDK_DIR   ?= $(dir $(lastword $(MAKEFILE_LIST)))..
TOOLCHAIN ?= $(HOME)/.platformio/packages/toolchain-xtensa-esp-elf/bin
CC        := $(TOOLCHAIN)/xtensa-esp32s3-elf-gcc
STRIP     := $(TOOLCHAIN)/xtensa-esp32s3-elf-strip
BUILD     ?= build

# -ffreestanding/-fno-tree-loop-distribute-patterns: apps have no libc, so GCC
# must not turn loops into strlen/memset/memcpy calls.
CFLAGS  += -Os -mlongcalls -fPIC -fdata-sections -ffunction-sections \
           -ffreestanding -fno-builtin -fno-tree-loop-distribute-patterns \
           -fvisibility=hidden -Wall -Wextra -I$(SDK_DIR)/include \
           -MMD -MP # .d files: objects rebuild when an included header changes
LDFLAGS += -nostartfiles -nostdlib -shared -e sticky_app_entry \
           -Wl,--gc-sections -Wl,--strip-discarded -Wl,-T,$(SDK_DIR)/mk/app.ld
STRIPFLAGS := --strip-unneeded --remove-section=.comment --remove-section=.dynamic \
              --remove-section=.xt.lit --remove-section=.xt.prop --remove-section=.xtensa.info

# UI language, fixed at build time (decision D8): make LANG=de|en
APP_LANG ?= de
ifeq ($(APP_LANG),de)
CFLAGS += -DAPP_LANG_DE
endif

OBJS := $(patsubst %.c,$(BUILD)/%.o,$(SRCS))
# SDK_UI := 1 links the sticky_ui helpers (include/sticky_ui.h).
ifeq ($(SDK_UI),1)
OBJS += $(BUILD)/sdk/sticky_ui.o
endif
ELF  := $(BUILD)/$(APP).app.elf

$(BUILD)/sdk/%.o: $(SDK_DIR)/src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

SLOT    ?= 0
PORT    ?= /dev/ttyACM0
PYTHON  ?= $(HOME)/.platformio/penv/bin/python
ESPTOOL ?= $(PYTHON) -m esptool
SAPP    := $(BUILD)/$(APP).slot$(SLOT).sapp
SLOT_ADDR = $(shell printf '0x%x' $$((0x1000000 + $(SLOT) * 0x100000)))

all: $(ELF)

$(SAPP): $(ELF)
	$(PYTHON) $(SDK_DIR)/tools/pack_app.py $< $@ --slot $(SLOT)

install: $(SAPP)
	$(ESPTOOL) --port $(PORT) write-flash $(SLOT_ADDR) $(SAPP)

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(ELF): $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) $(OBJS) $(LDLIBS) -o $@
	$(STRIP) $(STRIPFLAGS) $@

# Fails if the app needs any symbol from outside (apps may only use sticky_api_t).
NM := $(TOOLCHAIN)/xtensa-esp32s3-elf-nm
check-symbols: $(OBJS)
	@$(CC) -r -nostdlib $(OBJS) -o $(BUILD)/combined.o
	@undef=$$($(NM) -u $(BUILD)/combined.o); \
	if [ -n "$$undef" ]; then echo "$(APP): needs symbols the host does not provide:"; echo "$$undef"; exit 1; \
	else echo "$(APP): no external symbols"; fi

-include $(OBJS:.o=.d)

clean:
	rm -rf $(BUILD)

.PHONY: all clean install check-symbols
