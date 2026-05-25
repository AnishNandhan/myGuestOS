void print_to_uart(char* str) {
    char* ptr = str;
    while(*ptr) {
        ptr++;
    }
}

void main() {
    print_to_uart("Hello world");
}