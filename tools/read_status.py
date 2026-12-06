#!/usr/bin/env python3
"""Read the status block of our image (0x2003FF00) and its test log (0x20020000) over DFU and print them.
The log goes to build/device/log_<image>.csv. The Orba must be in DFU mode."""
import csv
import struct
import subprocess
import sys
import time
from pathlib import Path

DEVICE = Path(__file__).resolve().parent.parent / "build" / "device"
# struct status in firmware/shared/board.h
FIELDS = ["magic", "image", "end", "fault_pc", "boots", "ms", "i2c_ok", "i2c_err", "audio_blocks", "audio_err",
          "isr_max_cycles", "hw", "hp_seen", "buttons_seen", "pads_seen", "cap_frames", "cap_err", "restarts", "crash"]
DEBUG = 45
MAGIC = 0x4F524241
ENDS = {1: "timeout", 2: "button", 3: "fault", 4: "clock", 5: "hang", 6: "crashes"}
LOG_ADDR, LOG_MAX = 0x20020000, 0x2003FF00 - 0x20020000
PINS = ["PC2", "PC3", "PB9", "PA9", "PB4", "PB8", "PD2", "PB15"]
FLAGS = ["usb", "charging", "charger_on", "low_off", "volminus_off", "charger_held_off"]
# struct rec of each probe image (firmware/handpan/probe_*.c): struct format, column names, columns to expand into bits
LOGS = {
    21: ("<HHHBB", ["mv", "pb0", "pb1", "pins", "flags"], {"pins": PINS, "flags": FLAGS}),
    23: ("<HB25B", ["ms", "step"] + [f"s{i}" for i in range(25)], {}),
    24: ("<HBBhhh", ["ms", "step", "tap_src", "ax", "ay", "az"], {}),
    30: ("<I9H4B2H2x", ["ms", "first", "second", "peak", "inner", "o_prev", "o_next", "center", "contact_ms",
                         "latency_us", "pad", "flags", "gesture", "stroke", "area", "centre"],
         {"flags": ["damped", "dropped", "tak"]}),  # PRD 0018: gesture, stroke, area, centre with a hand drum
}
# PRD 0025 probe_usb: kind 0 each second (a packets, b frames, c fill in 1/256 frames), kind 1 a setup request (a, b
# its 8 bytes, c the answer in bytes or -1 for a stall), kind 2 a change of the USB power lines (a CC mV, b pins);
# each record ends with the CC line (PB1, mV) and the pins
LOGS[28] = ("<11IiIII", ["ms", "kind", "a", "b", "c", "feedback", "underruns", "overruns", "out_lost", "in_lost",
                         "fb_sent", "volume", "flags", "cc_mv", "pins"],
            {"flags": ["configured", "open", "playing", "headphones", "vbus"],
             "pins": ["pa9", "pc2", "pc3", "pd2", "pb9", "source"]})
LOGS.update({i: LOGS[30] for i in (40, 41, 42)})  # the daily image and its crash tests are play.c (PRD 0004)
# Looper PRD 0001, the looper (firmware/looper/loop.c): kind 1 a strike, 2 "A" down, 3 "A" up (hold in ms), 4 the
# tilt every 250 ms, 5 a switch of patterns (looper PRD 0003, pad = the new pattern 0..7), 6 a cancelled "A" (looper
# PRD 0012: pad = the pad struck after it, or 8 for a pad struck before it; hold = the gap in ms); away and right are the sine
# of the tilt x 1000, octave + 1, state: 0 empty, 1 first take, 2 play, 3 overdub, 4 stop; length in 16ths;
# 9 a held note every 20 ms for 4 s (looper PRD 0014 M1): hold = ms since the touch began, away = the inner sensor,
# right = the outer one toward the next pad, length = the outer one toward the previous pad, dir = the center signal,
# octave = the press step (looper PRD 0014)
LOGS[60] = ("<I4B2h4B2H", ["ms", "kind", "pad", "inst", "state", "away", "right", "dir", "octave", "vel", "pitch",
                            "hold", "length"], {})
LOGS[61] = LOGS[60]


def upload(addr, size, name, piece=256, tries=8):
    """In pieces, each with retries: the DFU ROM's USB link fails now and then ("Failed to parse memory layout",
    LIBUSB_ERROR_IO), more often on large uploads; 1 KB failed 3 times in a row at 0x20025410, 256 bytes came through
    (a 47 KB log)."""
    data = bytearray()
    out = DEVICE / "piece.bin"
    for off in range(0, size, piece):
        n = min(piece, size - off)
        for _ in range(tries):
            out.unlink(missing_ok=True)
            r = subprocess.run(["dfu-util", "-a", "0", "-s", f"{addr + off:#x}:{n}:force", "-U", str(out)],
                               capture_output=True, text=True)
            if not r.returncode and out.exists() and out.stat().st_size == n:
                data += out.read_bytes()
                break
            time.sleep(0.5)  # after an error, quick retries failed too
        else:
            sys.exit(f"upload failed at {addr + off:#x}: {r.stderr.strip() or 'dfu-util failed'}")
        if size > 4 * piece:
            print(f"\r{name}: {len(data) * 100 // size} %", end="", file=sys.stderr, flush=True)
    if size > 4 * piece:
        print(file=sys.stderr)
    out.unlink(missing_ok=True)
    (DEVICE / name).write_bytes(data)
    return bytes(data)


def read_log(current):
    magic, image, rec_size, count = struct.unpack("<4I", upload(LOG_ADDR, 16, "log_head.bin"))
    if magic != MAGIC or image != current or image not in LOGS or not 0 < count * rec_size <= LOG_MAX:
        return
    fmt, names, bits = LOGS[image]
    if struct.calcsize(fmt) != rec_size:
        sys.exit(f"log record size {rec_size} does not match {fmt}: change LOGS")
    data = upload(LOG_ADDR + 16, count * rec_size, f"log_{image}.bin")
    header = [b for n in names for b in bits.get(n, [n])]
    path = DEVICE / f"log_{image}.csv"
    with open(path, "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(header)
        for rec in struct.iter_unpack(fmt, data):
            row = []
            for n, v in zip(names, rec):
                row += [v >> i & 1 for i in range(len(bits[n]))] if n in bits else [v]
            w.writerow(row)
    print(f"log: {count} records -> {path.relative_to(DEVICE.parent.parent)}")


def main():
    DEVICE.mkdir(parents=True, exist_ok=True)
    words = struct.unpack_from(f"<{len(FIELDS) + DEBUG}I", upload(0x2003FF00, 256, "status.bin"))
    values = dict(zip(FIELDS, words))
    if values["magic"] != MAGIC:
        sys.exit("no status block (power was off since the image ran)")
    for k, v in values.items():
        note = f"  {ENDS.get(v, '?')}" if k in ("end", "crash") and v else ""
        print(f"{k:14} {v:#010x} {v:>10}{note}")
    for i, v in enumerate(words[len(FIELDS):]):
        if v:
            print(f"debug[{i}]{'':5} {v:#010x} {v:>10}")
    read_log(values["image"])


if __name__ == "__main__":
    main()
