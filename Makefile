
TARGET      := MechArena3DS
BUILD       := build

DEVKITPRO   ?= /opt/devkitpro
DEVKITARM   ?= $(DEVKITPRO)/devkitARM
CTRULIB     := $(DEVKITPRO)/libctru

TOOLCHAIN   := $(DEVKITARM)/bin/arm-none-eabi-

CC          := $(TOOLCHAIN)gcc
CXX         := $(TOOLCHAIN)g++
AS          := $(TOOLCHAIN)as
OBJCOPY     := $(TOOLCHAIN)objcopy

PICASSO     := $(DEVKITPRO)/tools/bin/picasso
3DSXTOOL    := $(DEVKITPRO)/tools/bin/3dsxtool

CFLAGS      := -g -Wall -O2 -mword-relocations \
               -ffunction-sections -march=armv6k \
               -mtune=mpcore -mfloat-abi=hard \
               -mtp=soft -D__3DS__ \
               -I$(CTRULIB)/include

LDFLAGS     := -specs=3dsx.specs -g \
               -march=armv6k -mtune=mpcore \
               -mfloat-abi=hard -mtp=soft \
               -L$(CTRULIB)/lib \
               -Wl,-Map,$(TARGET).map

LIBS        := -Wl,--start-group -lcitro3d -lctru -lm -Wl,--end-group

OFILES      := $(BUILD)/main.o \
               $(BUILD)/game.o \
               $(BUILD)/graphics.o \
               $(BUILD)/ui.o \
               $(BUILD)/effects.o \
               $(BUILD)/vshader_shbin.o

.PHONY: all clean

all: $(TARGET).3dsx

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/main.o: main.c game.h graphics.h | $(BUILD)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/game.o: game.c game.h | $(BUILD)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/graphics.o: graphics.c graphics.h | $(BUILD)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/ui.o: ui.c game.h | $(BUILD)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/effects.o: effects.c | $(BUILD)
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
	$(CC) $(LDFLAGS) $(OFILES) $(LIBS) -o $@

$(TARGET).3dsx: $(TARGET).elf
	$(3DSXTOOL) $< $@

clean:
	rm -rf $(BUILD) $(TARGET).elf $(TARGET).3dsx $(TARGET).map

-include $(OFILES:.o=.d)
