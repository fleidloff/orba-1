/* STM32F730R8. Flash: sectors 0-3 (64 KB); the handpan's settings are in sector 4 (0x08010000, ADR 0011), the looper's
 * patterns in sector 5 (0x08020000, looper ADR 0002). Data, bss and stack in
 * DTCM (no wait states; the D-cache stays off). DMA buffers (.sram) in SRAM1. 0x20020000 up: the test log, then the
 * status block in the top 256 bytes; both survive the jump into the ROM. */
MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 64K
    DTCM  (rwx) : ORIGIN = 0x20000000, LENGTH = 64K
    SRAM  (rw)  : ORIGIN = 0x20010000, LENGTH = 64K
}

ENTRY(reset_handler)
_estack = ORIGIN(DTCM) + LENGTH(DTCM);

SECTIONS
{
    .text : {
        KEEP(*(.vectors))
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    } > FLASH

    _sidata = LOADADDR(.data);
    .data : {
        _sdata = .;
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > DTCM AT > FLASH

    .bss (NOLOAD) : {
        _sbss = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > DTCM

    .sram (NOLOAD) : {
        *(.sram*)
    } > SRAM

    /DISCARD/ : { *(.ARM.exidx*) *(.comment) }
}
