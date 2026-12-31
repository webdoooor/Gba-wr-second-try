TARGET := MechArena3DS
BUILD := build
SOURCES := .
INCLUDES :=

ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft

CFLAGS := -g -Wall -O2 -mword-relocations \
          -ffunction-sections \
          $(ARCH)

CFLAGS += $(INCLUDE)

CXXFLAGS := $(CFLAGS)

LDFLAGS := -specs=3dsx.specs -g $(ARCH) \
           -Wl,-Map,$(TARGET).map

LIBS := -lctru

LIBDIRS :=

ifneq ($(BUILD),$(notdir $(CURDIR)))

export OUTPUT := $(CURDIR)/$(TARGET)
export TOPDIR := $(CURDIR)

export VPATH := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir))

export CFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))

export INCLUDE := $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir))

export LIBPATHS := $(foreach dir,$(LIBDIRS),-L$(dir))

.PHONY: all

all:
	@mkdir -p $(BUILD)
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(DEVKITPRO)/devkitARM/3ds_rules

else

DEPENDS := $(OFILES:.o=.d)

endif
