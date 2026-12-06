# 0003: Bring-up and safety rules

- Status: proposed
- Related: [hardware.md, Development loop](../../hardware/hardware.md#development-loop),
  [reverse-engineering.md, Mistakes](../../hardware/reverse-engineering.md#mistakes-and-corrections)

## Context

There is no debugger yet. Only an option-byte write can lock the STM32 for good (RDP level 2). M3 showed:

- Vol+ held at power-on pulls BOOT0 low and starts the ROM DFU bootloader, whatever is in flash.
- An image that touched only "its" pins left the LED driver dark. The stock pin levels worked.
- A reset boots flash again. Only a jump into the ROM returns to DFU without a power cycle.

## Decision

1. We never write option bytes and never send the stock serial commands `?` or `w`.
2. Every image starts with the stock `MX_GPIO_Init` levels. The only change: SPI chip selects stay high.
3. Every image ends, faults or exits on a button with `enter_dfu` (USB reset, NVIC cleared, VTOR and MSP from the
   ROM, interrupts unmasked).
4. Every image keeps a status block at 0x2003FF00 (top 256 bytes of RAM). `tools/read_status.py` reads it over
   DFU.
5. Every timeout counts real time.
6. At the end of a session the stock firmware goes back (`build/device/stock_flash64.bin`), unless Frederik says
   otherwise.

## Options considered

- **These rules (chosen):** no step can lock the chip, and every test leaves numbers we can read.
- **Option bytes set to always boot DFU:** no Vol+ needed, but it is an option-byte write.
- **SWD with a Tag-Connect cable:** a real debugger. Possible later; it needs the cable and confirmation that P3 is
  SWD.

## Consequences

- Each test needs Frederik to hold Vol+ at power-on, and to watch or feel what the image does.
- The release firmware can use the same `enter_dfu` jump, for example on a button combination, so updates need no
  option bytes either.
