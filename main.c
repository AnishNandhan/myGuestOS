//#include "virtio_queue.h"
#include "std.h"

#define PAGE_SIZE 0x1000

#define MMIO_START 0xc00000
#define MMIO_SIZE 0x400000

#define UART_16550_START MMIO_START + 0x000000

// 16550 UART Register Map
#define RBR_16550 0x0   // Receiver Buffer Register
#define THR_16550 0x0   // Transmitter Holding Register
#define IER_16550 0x1   // Interrupt Enable Register
#define IIR_16550 0x2   // Interrupt Identification Register
#define FCR_16550 0x2   // FIFO Control Register
#define LCR_16550 0x3   // Line Control Register
#define MCR_16550 0x4   // MODEM Control Register
#define LSR_16550 0x5   // Line Status Register
#define MSR_16550 0x6   // MODEM Status Register
#define SCR_16550 0x7   // Scratch Register
#define DLL_16550 0x0   // Divisor Latch (LS)
#define DLM_16550 0x1   // Divisor Latch (LM)

#define VIRTIO_BLK_BASE 0xc01000

void c_irq_handler() {
    uint32_t int_id = read_gicc_iar();
    print_str_to_uart("Recevied interrupt.\n");
    switch (int_id) {
        case 16:
            print_str_to_uart("Interrupt ID 16.\n");
            handle_device_interrupt((void *)VIRTIO_BLK_BASE);
            break;
        default:
            print_str_to_uart("Unknown interrupt id.\n");
    }
    write_gicc_eoir(int_id);
}

void print_char_to_uart(char c) {
    unsigned int write_addr = UART_16550_START + THR_16550;
    __asm__ volatile ("mov x1, %0\n\t"
                    "str %1, [x1]\n\t"
                    :
                    : "r" (write_addr), "r" (c)
                    : "x1", "memory");

}

void print_str_to_uart(char *str) {
    for (char *p = str; *p != '\0'; p++) {
        print_char_to_uart(*p);
    }
}

// void write_u32_to_mem(uint32_t val, uint64_t addr) {
//     __asm__ volatile ("str %w0, [%1]\n\t"
//                       "ret\n\t"
//                        :
//                        : "r" (val), "r" (addr)
//                        : "x0", "x1", "memory");
// }

// uint32_t read_u32_from_mem(uint64_t addr) {
//     __asm__ volatile("ldr w0, [%0]\n\t"
//                      "ret\n\t"
//                       :
//                       : "r" (addr)
//                       : "w0");
// }

void main() {
    print_str_to_uart("Hello world\n");
    int rc = init_virtio_blk_mmio_device((void*)VIRTIO_BLK_BASE);
    if (rc != 0) {
        print_str_to_uart("Error initializing virtio mmio blk device\n");
    }
    uint8_t buffer[512];
    rc = read_sector((void*)VIRTIO_BLK_BASE, 1, &buffer);

    while (1) {}
}