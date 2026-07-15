ENTRY(_start)

SECTIONS {
    . = 0x00000000;

    __os_start = .;
    .text.boot : {
        *(.text.boot)
    }
    .text : {
        *(.text)
    }
    .rodata : {
        *(.rodata)
    }
    .data : {
        *(.data)
    }
    .bss : {
        *(.bss)
    }
    __os_end = .;
    . = ALIGN(4096);
    __page_table_level2 = .;

    

    /DISCARD/ : { 
        *(.comment) 
        *(.gnu*) 
        *(.note*) 
        *(.eh_frame*) 
    }
}