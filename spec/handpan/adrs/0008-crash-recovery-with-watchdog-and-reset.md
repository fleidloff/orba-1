# 0008: Crash recovery with the watchdog and a reset

- Status: proposed
- Related: [PRD 0004](../prds/0004-daily-use-power-and-lifecycle.md) F11

## Context

Every fault and unexpected interrupt goes to `irq_default`, which jumps into the ROM DFU. That is right for test
images: the status block is read afterwards. In daily use the Orba then stays silent, and the charger is off in DFU.
A hang (a loop that never ends) is not caught at all.

- The option bytes have USER 0xFF: the IWDG is in software mode. Our firmware starts it, and only a reset stops it.
- A system reset boots flash again (BOOT0 is high), not DFU. RAM survives a reset, so the status block does too.
- RCC_CSR tells why the chip reset: IWDGRSTF (bit 29) for the watchdog, SFTRSTF (bit 28) for a software reset.
- A settings erase stalls the CPU for 0.22 s (measured, PRD 0002 M5). The LSI of the IWDG runs at 17 to 47 kHz.
- After a reset PB15 (the power latch) floats until the firmware drives it.

## Decision

The daily build (`DAILY`) starts the IWDG at the end of its init: LSI / 64, 1000 counts, 2 s (1.4 s at the least).
The main loop feeds it every pass, and the turn-off feeds it before the settings save. `irq_default` stores the
fault PC, sets `end` to `END_FAULT`, mutes the amplifier and resets (SYSRESETREQ). `board_init` drives PB15 high
first, reads RCC_CSR, clears it, and counts a crash restart in the status block (`restarts`, `crash`, `fault_pc`);
any other start sets `restarts` to 0, and 60 s of running set it to 0 too. With `restarts` at 3 the image blinks
magenta for 5 s and stays off. Test builds keep the jump into DFU and never start the IWDG.

## Options considered

- **IWDG 2 s, reset on fault (chosen):** catches hangs and faults, needs no new hardware, keeps the analysis data.
- **IWDG about 1 s (the PRD proposal):** at the fastest LSI 1 s becomes 0.7 s, too close to the 0.22 s erase plus
  a slow main-loop pass.
- **WWDG:** has an early-warning interrupt that could store the PC of a hang, but its window is milliseconds at our
  clock; the main loop has no fixed rate.
- **Restart limit "3 within one minute of wall time":** the image has no clock that survives a reset. "Each before
  60 s of running" is close and needs no clock.

## Consequences

- A hang stops the sound for up to 2 s (the DMA repeats its last buffer), then the image starts again.
- A hang has no fault address; only `crash` = hang is kept.
- A crash test build must enter DFU before it starts the IWDG, or the ROM is reset after 2 s. `orba_fault` and
  `orba_hang` do so after the third crash.
- A crash while Vol+ is held starts the ROM DFU (BOOT0 low), with the charger off. Not handled.
- `struct status` has two more fields; `debug` has 45 entries (was 47). `tools/read_status.py` follows.
