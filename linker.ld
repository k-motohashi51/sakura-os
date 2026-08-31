ENTRY(_kernel_main)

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

SECTIONS
{
    .text :
    {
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
 
    .bss (NOLOAD) :
    {
        *(B)
        *(B_1)
        *(B_2)
        *(.bss)
        *(.bss.*)
        *(COMMON)
    } > RAM
}
