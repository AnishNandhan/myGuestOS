ENTRY(_start)

SECTIONS {
    . = 0x00;
    .text.boot : {
        *(.text.boot)
    }
    .text : {
        *(.text)
    }

    . = ALIGN(4096);
    _page_table_level1 = .;

    . = ALIGN(4096);
    _page_table_level2 = .;

    

    /DISCARD/ : { 
        *(.comment) 
        *(.gnu*) 
        *(.note*) 
        *(.eh_frame*) 
    }
}