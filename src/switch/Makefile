# Nintendo Switch homebrew (.nro) - built with devkitPro (devkitA64 + libnx + switch-sdl2).
# Used by CI (container devkitpro/devkita64):  make -f src/switch/Makefile BUILD_NO=<n>
DEVKITPRO ?= /opt/devkitpro
PREFIX    := $(DEVKITPRO)/devkitA64/bin/aarch64-none-elf-
CC        := $(PREFIX)gcc
PORTLIBS  := $(DEVKITPRO)/portlibs/switch
LIBNX     := $(DEVKITPRO)/libnx
PKGCONF   := $(PORTLIBS)/bin/aarch64-none-elf-pkg-config
BUILD_NO  ?= 0

ARCH    := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE
CFLAGS  := -std=gnu11 -O2 -ffunction-sections $(ARCH) -D__SWITCH__ -DPQ_BUILD=$(BUILD_NO) -I$(LIBNX)/include -I$(PORTLIBS)/include \
           $(shell $(PKGCONF) --cflags sdl2) -Wno-unused-parameter -Wno-unused-function -Wno-unused-variable
LDFLAGS := -specs=$(LIBNX)/switch.specs $(ARCH) -L$(LIBNX)/lib -L$(PORTLIBS)/lib
LIBS    := $(shell $(PKGCONF) --libs sdl2) -lEGL -lGLESv2 -lglapi -ldrm_nouveau -lnx -lm

OUT := switch-build
OBJ := $(OUT)/main.o $(OUT)/net_sock.o

all: PixelQuest.nro

$(OUT)/%.o: src/%.c
	@mkdir -p $(OUT)
	$(CC) $(CFLAGS) -c $< -o $@

$(OUT)/PixelQuest.elf: $(OBJ)
	$(CC) $(LDFLAGS) $(OBJ) $(LIBS) -o $@

$(OUT)/app.nacp:
	@mkdir -p $(OUT)
	$(DEVKITPRO)/tools/bin/nacptool --create "Pixel Quest" "ikbenyfer" "1.1.$(BUILD_NO)" $@

PixelQuest.nro: $(OUT)/PixelQuest.elf $(OUT)/app.nacp
	$(DEVKITPRO)/tools/bin/elf2nro $< $@ --icon=$(OUT)/icon.jpg --nacp=$(OUT)/app.nacp

clean:
	rm -rf $(OUT) PixelQuest.nro
