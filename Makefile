PREFIX = /opt/devkitpro/devkitARM/bin/arm-none-eabi-
GBAFIX = /opt/devkitpro/tools/bin/gbafix

CC = $(PREFIX)gcc
OBJCOPY = $(PREFIX)objcopy
CFLAGS = -mthumb-interwork -mthumb -O2 -Wall -Wextra -Werror -ffreestanding -fno-builtin -specs=gba.specs
LDFLAGS = -specs=gba.specs

.PHONY: all clean
all: game.gba

game.elf: main.c
	$(CC) $(CFLAGS) $(LDFLAGS) main.c -o game.elf

game.gba: game.elf
	$(OBJCOPY) -O binary game.elf game.gba
	$(GBAFIX) game.gba

clean:
	rm -f game.elf game.gba
