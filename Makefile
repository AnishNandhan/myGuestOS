all: guest.img

boot.o: boot.S
	$(CC) $(ASMFLAGS) -c boot.S

main.o: main.c
	$(CC) $(CFLAGS) $(INCLUDES) -c main.c

guest.img: boot.o main.o
	$(CC) $(LDFLAGS) -o guest.elf boot.o main.o
	$(OBJCOPY) -O binary guest.elf guest.img

PHONY: clean
clean:
	rm -f *.o *.elf *.img
