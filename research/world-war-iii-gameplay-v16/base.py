from pathlib import Path
import struct
E=Path('SLUS_009.63').read_bytes()[0x800:]
def word(a):return struct.unpack_from('<I',E,a-0x80010000)[0]
def orig(a):return word(a&~3)>>(16 if a&2 else 0)&65535
