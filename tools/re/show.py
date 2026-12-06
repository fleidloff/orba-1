"""Print a function with resolved literals: `show.py 0xADDR [count]`."""
import sys

from image import Image

im = Image()


def show(addr, n=80):
    for i in im.disasm(addr, n):
        v = im.lit(i)
        note = ""
        if v is not None:
            s = im.cstr(v) if im.seg(v)[0] is not None else None
            note = f"  ; {v:#x}" + (f' "{s[:60]}"' if s and len(s) > 2 else "")
        print(f"{i.address:#x}  {i.mnemonic:8} {i.op_str}{note}")
        if i.mnemonic in ("pop", "pop.w") and "pc" in i.op_str or (i.mnemonic == "bx" and i.op_str == "lr"):
            break


if __name__ == "__main__":
    show(int(sys.argv[1], 16), int(sys.argv[2]) if len(sys.argv) > 2 else 80)
