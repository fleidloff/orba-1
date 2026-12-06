# Experiment PRD 0014: A web page with the manual and an installer for our firmwares

- Status: idea
- Owner: Frederik
- Builds on: the ST ROM bootloader (USB DFU, `0483:df11`), `enter_dfu` in `firmware/shared/board.c`, the daily images
  `build/fw/orba.bin` (handpan) and `build/fw2/looper.bin` (looper), [docs/manual.md](../../../docs/manual.md), the WAVs
  of the host render tools
- Would touch (first guess): a new `web/` folder (one HTML page), the USB descriptors in `firmware/handpan/uac.c` and its
  copy in `firmware/looper` (DFU detach), `README.md`, `docs/manual.md`, `docs/development.md`

## Problem

To switch between the handpan and the looper, Frederik needs the Mac and `dfu-util`. Players of the public release
would need the same tools. The phone cannot flash the Orba today ([hardware.md](../../hardware/hardware.md), USB device):
Android has no DFU tool of its own. The manual is a Markdown file, with no way to hear the scales and the sounds.

## Goal

1. One web page installs each firmware we build (the handpan, the looper, later ones) on the Orba over USB-C, from
   Chrome on an Android phone or on a computer.
2. The same page is the manual: the pads, the menus, the scales and the sounds, with a short audio sample of each
   scale and instrument.
3. It works offline after the first visit (a web app on the home screen).

## Feasibility

- Chrome (Android and desktop) supports WebUSB. A page can send DFU requests to the ROM bootloader: set address,
  erase, write, leave. About 50 KB per image, a few seconds.
- Each switch is a full reflash: two images of about 51 KB do not fit together in the guaranteed 64 KB.
- The settings survive a switch: the handpan keeps them in sector 4, the looper in sector 5
  ([ADR 0011](../adrs/0011-settings-in-flash-sector-4.md), looper ADR 0002). The page writes sectors 0–3 only.
- Today the player must enter DFU by hand (Vol+ at power-on). One tap needs a DFU runtime interface in both
  firmwares: the page sends DFU_DETACH, the firmware calls `enter_dfu`.
- First try: does Frederik's phone give Chrome access to `0483:df11`? Flash `orba.bin` from a bare test page.

## Options considered

- **WebUSB web page:** one HTML file, Android and all desktops, no app store. Needs Chrome and HTTPS hosting (GitHub
  Pages once the repo is public).
- **Android APK:** fully offline, firmware in the app. Android only, needs Android Studio and a way to install it.

## Risks

- A wrong address or alt can damage the setup: the page must never write alt 1 (option bytes), the W25Q40, or
  sectors 4 and up. A hard check in the code, not a convention.
- A failed write leaves the Orba in DFU. It is never bricked (the bootloader is in ROM), but the page must explain
  how to try again. On battery only, the Orba in DFU turns off when the cable goes.
- Android asks for USB permission again after the switch to DFU (a new USB ID).
- Artiphon's stock firmware must not be on the page (hard rule). A way back to stock stays the Mac and
  `build/device/stock_flash64.bin`.

## Open questions

1. Web page or APK?
2. Which images: only the daily ones (`orba`, `looper`), or test images too, hidden?
3. Where does the page get the images: built into the page, or from GitHub releases?
4. Does the looper get its own manual on the page?
5. DFU detach in both firmwares, or Vol+ only at first?
