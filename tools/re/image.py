"""Load the stock STM32 image (flash + RAM code) and give a disassembler with literal-pool resolution."""
import struct
from pathlib import Path

import capstone
from capstone import arm

ROOT = Path(__file__).resolve().parents[2]
HEX = ROOT / "build" / "stock" / "delorean_crc 0.15.13.hex"


def load_hex(path=HEX):
    regions, base = {}, 0
    for line in open(path):
        b = bytes.fromhex(line.strip()[1:])
        n, a, t, d = b[0], (b[1] << 8) | b[2], b[3], b[4 : 4 + b[0]]
        if t == 4:
            base = struct.unpack(">H", d)[0] << 16
        elif t == 0:
            regions[base + a] = d
    segs, start, buf = [], None, bytearray()
    for a in sorted(regions):
        if start is not None and a != start + len(buf):
            segs.append((start, bytes(buf)))
            start, buf = None, bytearray()
        if start is None:
            start = a
        buf += regions[a]
    segs.append((start, bytes(buf)))
    return segs


class Image:
    def __init__(self):
        self.segs = load_hex()
        self.cs = capstone.Cs(capstone.CS_ARCH_ARM, capstone.CS_MODE_THUMB | capstone.CS_MODE_MCLASS)
        self.cs.detail = True

    def seg(self, addr):
        for s, d in self.segs:
            if s <= addr < s + len(d):
                return s, d
        return None, None

    def read(self, addr, n):
        s, d = self.seg(addr)
        return d[addr - s : addr - s + n] if d else None

    def u32(self, addr):
        b = self.read(addr, 4)
        return struct.unpack("<I", b)[0] if b and len(b) == 4 else None

    def cstr(self, addr, maxlen=200):
        b = self.read(addr, maxlen)
        if not b:
            return None
        e = b.find(b"\0")
        s = b[: e if e >= 0 else maxlen]
        return s.decode() if s and all(32 <= c < 127 or c in (9, 10, 13) for c in s) else None

    def disasm(self, addr, n=64):
        s, d = self.seg(addr)
        return list(self.cs.disasm(d[addr - s :][: n * 4], addr))[:n] if d else []

    def lit(self, ins):
        """Value loaded by `ldr rX, [pc, #imm]`, else None."""
        if ins.id != arm.ARM_INS_LDR or len(ins.operands) < 2:
            return None
        m = ins.operands[1]
        if m.type == arm.ARM_OP_MEM and m.mem.base == arm.ARM_REG_PC:
            return self.u32(((ins.address + 4) & ~3) + m.mem.disp)
        return None

    def sweep(self, start, end):
        """Linear sweep that skips undecodable halfwords."""
        s, d = self.seg(start)
        off = start - s
        while s + off < end:
            got = False
            for ins in self.cs.disasm(d[off : end - s], s + off):
                got = True
                yield ins
                off = ins.address + ins.size - s
            if not got or s + off < end:
                off += 2


if __name__ == "__main__":
    out = ROOT / "build" / "re"
    out.mkdir(parents=True, exist_ok=True)
    (_, flash), (_, ram) = load_hex()
    (out / "flash.bin").write_bytes(flash)
    (out / "ram.bin").write_bytes(ram)
