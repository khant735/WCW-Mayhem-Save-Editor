"""Read-only PMO native decoder verification against both supplied executables.
No assets are emitted. Execute the actual six-instruction scalar arithmetic
in each decoder, including signed shifts and low-halfword stores.
"""
import sys
from pathlib import Path
from verify_prototype_pmc import read_exe, at, signed

def decode(exe, start, value):
    regs = [0] * 32
    regs[2] = value
    for pc in range(start, start + 24, 4):
        w = at(exe, pc)
        op, rs, rt, rd, sh, fn = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31, (w >> 6) & 31, w & 63
        if op == 9:
            regs[rt] = (regs[rs] + signed(w & 65535, 16)) & 0xffffffff
        elif op == 0 and fn == 33:
            regs[rd] = (regs[rs] + regs[rt]) & 0xffffffff
        elif op == 0 and fn == 3:
            regs[rd] = (signed(regs[rt], 32) >> sh) & 0xffffffff
        elif op == 41 and rt == 2:
            return signed(regs[rt] & 65535, 16)
        else:
            raise AssertionError(hex(w))
    raise AssertionError("no store")

def main():
    for label, path, start in zip(("retail", "prototype"), sys.argv[1:], (0x80054a24, 0x80057a24)):
        exe = read_exe(Path(path))
        for x in range(65536):
            assert decode(exe, start, x) == (((x-32768) >> 3)+1) >> 1, (label, x)
        print(label, "65536 native scalar PMO decoder inputs: exact match")
if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("usage: verify_pmo_native.py SLUS_009.63 PSX.EXE")
    main()
