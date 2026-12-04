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
# Apps only use the host through sticky_api_t, so no ESP-IDF install is needed:
# just the Xtensa GCC that PlatformIO already downloads for the OS build.
# Flags mirror elf_loader's project_elf() (esp-iot-solution, elf_loader 2.1.0).

SDK_DIR   ?= $(dir $(lastword $(MAKEFILE_LIST)))..
TOOLCHAIN ?= $(HOME)/.platformio/packages/toolchain-xtensa-esp-elf/bin
CC        := $(TOOLCHAIN)/xtensa-esp32s3-elf-gcc
STRIP     := $(TOOLCHAIN)/xtensa-esp32s3-elf-strip
BUILD     ?= build

CFLAGS  += -Os -mlongcalls -fPIC -fdata-sections -ffunction-sections \
           -fvisibility=hidden -Wall -Wextra -I$(SDK_DIR)/include
LDFLAGS += -nostartfiles -nostdlib -shared -e sticky_app_entry \
           -Wl,--gc-sections -Wl,--strip-discarded -Wl,-T,$(SDK_DIR)/mk/app.ld
STRIPFLAGS := --strip-unneeded --remove-section=.comment --remove-section=.dynamic \
              --remove-section=.xt.lit --remove-section=.xt.prop --remove-section=.xtensa.info

OBJS := $(patsubst %.c,$(BUILD)/%.o,$(SRCS))
ELF  := $(BUILD)/$(APP).app.elf

all: $(ELF)

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(ELF): $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) $(OBJS) $(LDLIBS) -o $@
	$(STRIP) $(STRIPFLAGS) $@

clean:
	rm -rf $(BUILD)

.PHONY: all clean
