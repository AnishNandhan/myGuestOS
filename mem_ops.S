// TODO: Introduce u8, u16 and u32 read/write as well
.global write_u32_to_mem
.global read_u32_from_mem
.global write_u64_to_mem
.global read_u64_from_mem

write_u32_to_mem:
    str w0, [x1]
    ret

read_u32_from_mem:
    ldr w1, [x0]
    mov w0, w1
    ret

write_u64_to_mem:
    str x0, [x1]
    ret

read_u64_from_mem:
    ldr x1, [x0]
    mov x0, x1
    ret
    