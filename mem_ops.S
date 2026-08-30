// TODO: Introduce u8, u16 and u32 read/write as well
.global write_u32_to_mem
.global read_u32_from_mem
.global write_u64_to_mem
.global read_u64_from_mem
.global write_zero_mem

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

write_zero_mem:
    strb wzr, [x0]
    add x0, x0, #1
    subs x1, x1, #1
    bne write_zero_mem
    ret
    