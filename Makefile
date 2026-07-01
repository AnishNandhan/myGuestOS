CFLAGS += -ffreestanding -nostdlib -nostdinc
# LDFLAGS += -nostdlib -nostartfiles

all: guest.img

boot.o: boot.S
	$(CC) $(CFLAGS) -c boot.S

main.o: main.c
	$(CC) $(CFLAGS) -c main.c

guest.img: boot.o main.o
	$(LD) -T linker-script.ld -o guest.elf boot.o main.o
	$(OBJCOPY) -O binary guest.elf guest.img

PHONY: clean
clean:
	rm -f *.o *.elf *.img
