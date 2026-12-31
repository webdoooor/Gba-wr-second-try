
TARGET      := MechArena3DS
BUILD       := build

DEVKITPRO   ?= /opt/devkitpro
DEVKITARM   ?= $(DEVKITPRO)/devkitARM
CTRULIB     := $(DEVKITPRO)/libctru

TOOLCHAIN   := $(DEVKITARM)/bin/arm-none-eabi-

CC          := $(TOOLCHAIN)gcc
OBJCOPY     := $(TOOLCHAIN)objcopy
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

LIBS        := -Wl,--start-group
LIBS        += -lcitro3d -lctru -lm
LIBS        += -Wl,--end-group

OFILES      := $(BUILD)/main.o \
               $(BUILD)/game.o \
               $(BUILD)/graphics.o \
               $(BUILD)/vshader_shbin.o

.PHONY: all clean

all: $(TARGET).3dsx

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/main.o: main.c graphics.h game.h | $(BUILD)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/game.o: game.c game.h | $(BUILD)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/graphics.o: graphics.c graphics.h | $(BUILD)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/vshader.shbin: vshader.v.pica | $(BUILD)
	$(PICASSO) -o $@ $<

$(BUILD)/vshader_shbin.o: $(BUILD)/vshader.shbin
	cd $(BUILD) && $(OBJCOPY) \
		-I binary \
		-O elf32-littlearm \
		-B arm \
		--rename-section .data=.rodata,alloc,load,readonly,data,contents \
		vshader.shbin vshader_shbin.o

$(TARGET).elf: $(OFILES)
	$(CC) $(LDFLAGS) $^ $(LIBS) -o $@

$(TARGET).3dsx: $(TARGET).elf
	$(3DSXTOOL) $< $@

clean:
	rm -rf $(BUILD) $(TARGET).elf $(TARGET).3dsx $(TARGET).map

-include $(BUILD)/*.d
