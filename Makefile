
TARGET      := MechArena3DS
BUILD       := build

DEVKITPRO   ?= /opt/devkitpro
DEVKITARM   ?= $(DEVKITPRO)/devkitARM
CTRULIB     := $(DEVKITPRO)/libctru

TOOLCHAIN   := $(DEVKITARM)/bin/arm-none-eabi-

CC          := $(TOOLCHAIN)gcc
3DSXTOOL    := $(DEVKITPRO)/tools/bin/3dsxtool

ARCH        := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft

CFLAGS      := -g -Wall -O2 -mword-relocations
CFLAGS      += -ffunction-sections $(ARCH)
CFLAGS      += -D__3DS__
CFLAGS      += -I$(CTRULIB)/include

LDFLAGS     := -specs=3dsx.specs -g $(ARCH)
LDFLAGS     += -L$(CTRULIB)/lib

LIBS        := -lctru -lm

CFILES      := main.c
OFILES      := $(BUILD)/main.o

.PHONY: all clean

all: $(TARGET).3dsx

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/main.o: main.c | $(BUILD)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(TARGET).elf: $(OFILES)
	$(CC) $(LDFLAGS) $^ $(LIBS) -o $@

$(TARGET).3dsx: $(TARGET).elf
	$(3DSXTOOL) $< $@

clean:
	rm -rf $(BUILD) $(TARGET).elf $(TARGET).3dsx

-include $(BUILD)/*.d
