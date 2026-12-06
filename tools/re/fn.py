"""Print decompiled stock functions from build/re/decomp_a.c: `fn.py <address or regex> [max] [chars]`."""
import re
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parents[2] / "build" / "re" / "decomp_a.c"
DECL = re.compile(r"^  (int|uint|code|char|byte|float|bool|ushort|short|undefined\d?) \*?\w+( \[\d+\])?;$")


def main():
    pat = sys.argv[1]
    if re.fullmatch(r"(0x)?[0-9a-fA-F]{8}", pat):
        pat = "^" + pat[-8:].lower()
    limit = int(sys.argv[2]) if len(sys.argv) > 2 else 3
    chars = int(sys.argv[3]) if len(sys.argv) > 3 else 4000
    funcs = re.split(r"(?m)^// ==== ", SRC.read_text())
    hits = [f for f in funcs if re.search(pat, f, re.M)]
    for f in hits[:limit]:
        body = "\n".join(l for l in f[:chars].splitlines() if l.strip() and not DECL.match(l))
        print("// ==== " + body + "\n")
    print(f"// {len(hits)} match(es)")


if __name__ == "__main__":
    main()
