CFLAGS += -ffreestanding -nostdlib -nostdinc
# LDFLAGS += -nostdlib -nostartfiles

all: guest.img

boot.o: boot.S
	$(CC) $(CFLAGS) -c boot.S

exceptions.o: exceptions.S
	$(CC) $(CFLAGS) -c exceptions.S

mem_ops.o: mem_ops.S
	$(CC) $(CFLAGS) -c mem_ops.S

virtio_blk.o: virtio/virtio_blk.c
	$(CC) $(CFLAGS) -c virtio/virtio_blk.c

main.o: main.c
	$(CC) $(CFLAGS) -c main.c

guest.img: boot.o main.o virtio_blk.o exceptions.o mem_ops.o
	$(LD) -T linker-script.ld -o guest.elf boot.o main.o virtio_blk.o exceptions.o mem_ops.o
	$(OBJCOPY) -O binary guest.elf guest.img

PHONY: clean
clean:
	rm -f *.o *.elf *.img
