.RECIPEPREFIX := >

CC := arm-none-eabi-gcc
OBJCOPY := arm-none-eabi-objcopy
GBAFIX := gbafix

CFLAGS := -mthumb-interwork -mthumb -O2 -Wall -Wextra -Werror -ffreestanding -fno-builtin
LDFLAGS := -specs=gba.specs

all: game.gba

game.elf: main.c

«$(CC) $(CFLAGS) $(LDFLAGS) main.c -o game.elf»

game.gba: game.elf

«$(OBJCOPY) -O binary game.elf game.gba
$(GBAFIX) game.gba»

clean:

«rm -f game.elf game.gba»
