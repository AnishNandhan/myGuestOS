// These apply to ARM64 (not portable)
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
typedef unsigned long uint64_t;
typedef uint16_t le16;
typedef uint32_t le32;
typedef uint64_t le64;

extern volatile int virtio_device_done;

void print_char_to_uart(char c);
void print_str_to_uart(char *str);
void write_u32_to_mem(uint32_t val, uint64_t addr);
uint32_t read_u32_from_mem(uint64_t addr);
void write_u64_to_mem(uint64_t val, uint64_t addr);
uint64_t read_u64_from_mem(uint64_t addr);
void write_zero_mem(uint64_t addr, uint32_t size);