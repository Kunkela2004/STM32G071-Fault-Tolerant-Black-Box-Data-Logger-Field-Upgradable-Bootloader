/* 
Một linker script tối giản trả lời 2 câu hỏi:
Chip có những vùng nhớ nào? Dùng lệnh MEMORY.
Section nào đặt vào vùng nào? Dùng lệnh SECTIONS.
*/

MEMORY
{
    FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 128K
    RAM (rwx) : ORIGIN = 0x20000000, LENGTH = 36K
}

_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
    .isr_vector : {KEEP(*(.isr_vector))} > FLASH
    .text : {*(.text) *(.text*). = ALIGN(4);} > FLASH
    .rodata :
    {
        . = ALIGN(4);
        *(.rodata) *(.rodata*)
        . = ALIGN(4);
    } > FLASH
    .data : 
    {
        _sdata = .;
        *(.data) *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > FLASH
    .bss :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss) *(.bss*)
        . = ALIGN(4);
        _ebss = .;
    } > RAM
    _sidata = LOADADDR(.data); /*tính toán và trả về địa chỉ thật LLM trong flash*/
}
