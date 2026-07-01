void print_to_uart(char* str) {
    __asm__ ("mov x0, #'a'\n\t"
             "ldr x1, =0x200000\n\t"
             "str x0, [x1]\n\t");
}

void main() {
    print_to_uart("Hello world");
}