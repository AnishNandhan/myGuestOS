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

void print_char_to_uart(char c) {
    unsigned int write_addr = UART_16550_START + THR_16550;
    __asm__ volatile ("mov x1, %0\n\t"
                    "str %1, [x1]\n\t"
                    :
                    : "r" (write_addr), "r" (c)
                    : "x1", "memory");

}

void print_str_to_uart(char* str) {
    for (char *p = str; *p != '\0'; p++) {
        print_char_to_uart(*p);
    }
}

void main() {
    print_str_to_uart("Hello world\n");
}