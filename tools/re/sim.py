"""Straight-line register tracker: recovers constant arguments of calls in the stock image.

Naive by design: it ignores branches and resets at each `push {.., lr}`. Good enough for
HAL init code, which is straight-line. Upgrade path: a real CFG (Ghidra) for anything else.
"""
from capstone import arm

from image import Image

SP = "sp"
OPS = {"add": lambda a, b: a + b, "sub": lambda a, b: a - b, "orr": lambda a, b: a | b,
       "and": lambda a, b: a & b, "bic": lambda a, b: a & ~b, "lsl": lambda a, b: a << b,
       "lsr": lambda a, b: a >> b, "eor": lambda a, b: a ^ b}


class Sim:
    def __init__(self, im: Image):
        self.im = im

    def reset(self):
        self.r = {arm.ARM_REG_SP: (SP, 0)}
        self.mem = {}

    def val(self, op):
        if op.type == arm.ARM_OP_IMM:
            return op.imm
        if op.type == arm.ARM_OP_REG:
            return self.r.get(op.reg)
        return None

    def addr(self, op):
        m = op.mem
        b = self.r.get(m.base) if m.base != arm.ARM_REG_PC else None
        if m.index:
            return None
        if isinstance(b, tuple):
            return (b[0], b[1] + m.disp)
        if isinstance(b, int):
            return b + m.disp
        return None

    def run(self, start, end, on_call):
        self.reset()
        for ins in self.im.sweep(start, end):
            self.step(ins, on_call)

    def step(self, ins, on_call):
        ops, mn, R = ins.operands, ins.mnemonic.split(".")[0], self.r
        if mn in ("push", "stmdb") and "lr" in ins.op_str:
            self.reset()
            return
        lit = self.im.lit(ins)
        if lit is not None:
            R[ops[0].reg] = lit
            return
        try:
            if mn in ("mov", "movs", "movw") and len(ops) == 2:
                R[ops[0].reg] = self.val(ops[1])
            elif mn == "movt":
                lo = R.get(ops[0].reg)
                R[ops[0].reg] = ((ops[1].imm << 16) | (lo & 0xFFFF)) if isinstance(lo, int) else None
            elif mn in ("mvn", "mvns"):
                v = self.val(ops[1])
                R[ops[0].reg] = (~v) & 0xFFFFFFFF if isinstance(v, int) else None
            elif mn in ("add", "adds", "sub", "subs", "orr", "orrs", "and", "ands", "bic", "bics", "lsl", "lsls", "lsr", "lsrs", "eor"):
                a, b = (self.val(ops[1]), self.val(ops[2])) if len(ops) == 3 else (R.get(ops[0].reg), self.val(ops[1]))
                d = ops[0].reg
                if mn.startswith("add") and isinstance(a, tuple) and isinstance(b, int):
                    R[d] = (a[0], a[1] + b)
                elif mn.startswith("sub") and isinstance(a, tuple) and isinstance(b, int):
                    R[d] = (a[0], a[1] - b)
                elif isinstance(a, int) and isinstance(b, int):
                    f = OPS[mn[:3]](a, b)
                    R[d] = f & 0xFFFFFFFF
                else:
                    R[d] = None
            elif mn in ("str", "strh", "strb"):
                a = self.addr(ops[1])
                if a is not None:
                    self.mem[a] = R.get(ops[0].reg)
            elif mn == "strd":
                a = self.addr(ops[2])
                if a is not None:
                    self.mem[a] = R.get(ops[0].reg)
                    self.mem[(a[0], a[1] + 4) if isinstance(a, tuple) else a + 4] = R.get(ops[1].reg)
            elif mn in ("stm", "stmia"):
                b = R.get(ops[0].reg)
                for k, o in enumerate(ops[1:]):
                    if isinstance(b, tuple):
                        self.mem[(b[0], b[1] + 4 * k)] = R.get(o.reg)
                    elif isinstance(b, int):
                        self.mem[b + 4 * k] = R.get(o.reg)
                if ins.writeback and b is not None:
                    R[ops[0].reg] = (b[0], b[1] + 4 * (len(ops) - 1)) if isinstance(b, tuple) else b + 4 * (len(ops) - 1)
            elif mn in ("ldr", "ldrh", "ldrb") and ops[1].type == arm.ARM_OP_MEM:
                a = self.addr(ops[1])
                R[ops[0].reg] = self.mem.get(a) if a is not None else None
            elif mn in ("blx", "bl"):
                t = ops[0].imm | 1 if mn == "bl" else R.get(ops[0].reg)
                if isinstance(t, int):
                    on_call(ins.address, t, self)
                for reg in (arm.ARM_REG_R0, arm.ARM_REG_R1, arm.ARM_REG_R2, arm.ARM_REG_R3, arm.ARM_REG_R12):
                    R[reg] = None
            elif ops and ops[0].type == arm.ARM_OP_REG and mn not in ("cmp", "cmn", "tst", "teq", "b", "bx", "cbz", "cbnz", "it", "ite", "itt", "itet", "ittt"):
                R[ops[0].reg] = None
        except (KeyError, TypeError, IndexError, ValueError):
            if ops and ops[0].type == arm.ARM_OP_REG:
                R[ops[0].reg] = None

    def arg(self, n):
        return self.r.get(arm.ARM_REG_R0 + n)

    def struct(self, ptr, words):
        if isinstance(ptr, tuple):
            return [self.mem.get((ptr[0], ptr[1] + 4 * k)) for k in range(words)]
        if isinstance(ptr, int):
            return [self.mem.get(ptr + 4 * k) for k in range(words)]
        return [None] * words
