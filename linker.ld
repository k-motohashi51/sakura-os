ENTRY(_start)

MEMORY
{
    RAM (rwx) :
        ORIGIN = 0x00000000,
        LENGTH = 0x00020000

    FLASH (rx) :
        ORIGIN = 0xFFF00000,
        LENGTH = 0x000FFF80

    FIXED_VECTORS (rx) :
        ORIGIN = 0xFFFFFF80,
        LENGTH = 0x00000080
}

__stack_top = ABSOLUTE(ORIGIN(RAM) + LENGTH(RAM));

SECTIONS
{
    .text :
    {
        *(.text.start)
        *(P)
        *(.text)
        *(.text.*)
    } > FLASH

    .rodata :
    {
        *(C)
        *(.rodata)
        *(.rodata.*)
    } > FLASH

    .data :
    {
        *(D)
        *(D_1)
        *(D_2)
        *(.data)
        *(.data.*)
    } > RAM AT> FLASH

    __data_load_start = LOADADDR(.data);
    __data_start = ADDR(.data);
    __data_end = __data_start + SIZEOF(.data);
 
    .bss (NOLOAD) :
    {
        *(B)
        *(B_1)
        *(B_2)
        *(.bss)
        *(.bss.*)
        *(COMMON)
    } > RAM

    __bss_start = ADDR(.bss);
    __bss_end = __bss_start + SIZEOF(.bss);

    .reset_vector 0xFFFFFFFC (READONLY) :
    {
        __reset_vector = .;
        LONG(_start)
    } > FIXED_VECTORS

}
