# 0005: Charger off unless the stock rule runs

- Status: accepted (Frederik, for the handpan firmware of PRD 0003)
- Related: [PRD 0002](../prds/0002-learn-the-rest-of-the-hardware.md) (L1, M1),
  [hardware.md, Power and charger](../../hardware/hardware.md#power-and-charger-stock-01513-decoded)

## Context

- The stock firmware drives PD2 low to charge and high to stop (`0x08000220`, called from the charge rule
  `0x20022230`).
- Our `board_init` copied the stock `MX_GPIO_Init` levels, which leave PD2 low. So every test image so far ran with
  the charger enabled, and the Orba stayed so in DFU after it.
- The hard rule in CLAUDE.md: until the charger is understood, keep it off.
- The charger IC is unknown. Whether it has a power path (USB powers the board, not the battery) is unknown.

## Decision

`board_init` drives PD2 high (charger off). Only `power_task` turns it on, with the stock rule: external power,
battery below 3.92 V, at most every 5 minutes; off at 4.12 V or without external power.

## Options considered

- **Charger off by default, stock rule in `power_task` (chosen):** follows the hard rule; a charge happens only
  under the conditions that Artiphon shipped.
- **Leave PD2 low (the old behavior):** the charger IC terminates on its own, but we would rely on a part we have
  not identified.
- **Float PD2 (input):** the reset state, but its effect is unknown.

## Consequences

- An image without `power_task` never charges. A daily-use firmware must call it about once a second.
- After one of our images the Orba waits in DFU with the charger off. The M2 log fits "USB powers the board only
  through the charger", so the battery likely drains slowly while it waits, even on USB. Accepted: our images wait
  in DFU only for minutes, and every session ends with stock restored. If an image ever has to wait in DFU for
  long, `enter_dfu` should release PD2 (input, the reset state).
