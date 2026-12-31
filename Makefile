
TARGET      := MechArena3DS
BUILD       := build

DEVKITPRO   ?= /opt/devkitpro
DEVKITARM   ?= $(DEVKITPRO)/devkitARM
CTRULIB     := $(DEVKITPRO)/libctru

CC          := $(DEVKITARM)/bin/arm-none-eabi-gcc
3DSXTOOL    := $(DEVKITPRO)/tools/bin/3dsxtool
PICASSO     := $(DEVKITPRO)/tools/bin/picasso

ARCH        := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft

CFLAGS      := -g -Wall -O2
CFLAGS      += -mword-relocations -ffunction-sections
CFLAGS      += $(ARCH) -D__3DS__
CFLAGS      += -I$(CTRULIB)/include

LDFLAGS     := -specs=3dsx.specs -g $(ARCH)
LDFLAGS     += -L$(CTRULIB)/lib
LDFLAGS     += -Wl,-Map,$(TARGET).map

LIBS        := -lctru -lcitro3d -lm

OFILES      := $(BUILD)/main.o $(BUILD)/graphics.o

.PHONY: all clean

all: $(TARGET).3dsx $(BUILD)/vshader.shbin

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/main.o: main.c | $(BUILD)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/graphics.o: graphics.c graphics.h | $(BUILD)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/vshader.shbin: vshader.v.pica | $(BUILD)
	$(PICASSO) -o $@ $<

$(TARGET).elf: $(OFILES)
	$(CC) $(LDFLAGS) $^ $(LIBS) -o $@

$(TARGET).3dsx: $(TARGET).elf
	$(3DSXTOOL) $< $@

clean:
	rm -rf $(BUILD) $(TARGET).elf $(TARGET).3dsx $(TARGET).map

-include $(BUILD)/*.d
