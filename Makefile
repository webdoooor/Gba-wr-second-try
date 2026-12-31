TARGET      := MechArena3DS
BUILD       := build
SOURCES     := .
INCLUDES    :=

ARCH        := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS      := -g -Wall -O2 -mword-relocations -ffunction-sections $(ARCH)
CXXFLAGS    := $(CFLAGS)
LDFLAGS     := -specs=3dsx.specs -g $(ARCH) -Wl,-Map,$(CURDIR)/$(TARGET).map
LIBS        := -lctru
LIBDIRS     :=

DEVKITPRO   ?= /opt/devkitpro
DEVKITARM   ?= $(DEVKITPRO)/devkitARM
TOOLCHAIN   := $(DEVKITARM)/bin/arm-none-eabi-

CC          := $(TOOLCHAIN)gcc
LD          := $(TOOLCHAIN)gcc
OBJCOPY     := $(TOOLCHAIN)objcopy
3DSXTOOL    := $(DEVKITPRO)/tools/bin/3dsxtool
SMDHTOOL    := $(DEVKITPRO)/tools/bin/smdhtool

CFILES      := $(foreach dir,$(SOURCES),$(wildcard $(dir)/*.c))
OFILES      := $(patsubst %.c,$(BUILD)/%.o,$(notdir $(CFILES)))
INCFLAGS    := $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir))
LIBPATHS    := $(foreach dir,$(LIBDIRS),-L$(CURDIR)/$(dir))

.PHONY: all clean

all: $(TARGET).3dsx $(TARGET).elf

$(BUILD):
	@mkdir -p $(BUILD)

$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) $(CFLAGS) $(INCFLAGS) -MMD -MP -c $< -o $@

$(TARGET).elf: $(OFILES)
	$(CC) $(LDFLAGS) $(LIBPATHS) $^ $(LIBS) -o $@

$(TARGET).3dsx: $(TARGET).elf
	$(3DSXTOOL) $< $@

clean:
	@rm -rf $(BUILD) $(TARGET).3dsx $(TARGET).elf $(TARGET).map

-include $(BUILD)/*.d
