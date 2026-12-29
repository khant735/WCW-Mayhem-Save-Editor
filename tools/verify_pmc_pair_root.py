"""Read-only bounded native sampled-root mirror audit.
Usage: python tools/verify_pmc_pair_root.py retail-exe july-exe
This tests the integer block, not the subsequent world/GTE placement.
"""
import sys
from pathlib import Path
from verify_prototype_pmc import read_exe
from verify_pmc_gameplay_context import execute, pack
from verify_pmc_holds import get

def verify(path, july):
    exe = read_exe(Path(path))
    start = 0x800482f8 if july else 0x80044f38
    actor, root = 0x1000, 0x2000
    count = 0
    for flags in range(256):
        for x in (-32768, -300, -1, 0, 1, 300, 32767):
            m = {actor + 0x51: flags}
            for i, v in enumerate((x, -271, 419)):
                pack(m, root + 2*i, 2, v)
            _, m, _ = execute(exe, 0x80010000, start, start+0x24,
                              {19: actor, 16: root}, m)
            assert get(m, root, 2) == ((-x if flags & 1 else x) & 65535)
            assert get(m, root+2, 2) == (-271 & 65535)
            assert get(m, root+4, 2) == 419
            count += 1
    print(('July' if july else 'Retail'), count, 'native sampled-root mirror cases passed')

if __name__ == '__main__':
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    verify(sys.argv[1], False)
    verify(sys.argv[2], True)
