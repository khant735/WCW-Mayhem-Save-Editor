"""Position-independent PS1 MIPS-I leaf routine for DBGC overrides.

Prototype only: no PPF, no fixed RAM address, no game hooks installed.
a0: unsigned preset ID, a1: aligned 156-byte decoded record,
a2: aligned, validated 2048-byte payload pointer (or zero = disabled).
Only caller-saved temporaries and a1 can change. No game state is accessed.
Full checksum/header validation must occur once before publishing a2.
"""
import struct
from camera_override_note import COUNT, MASK_OFFSET, VALUES_OFFSET, CHANNEL_STRIDE

def program():
    # Register numbers: zero=0, a0..2=4..6, t0..4=8..12, ra=31.
    words, labels, fixups = [], {}, []

    def i(op, rt, rs, n):
        words.append((op << 26) | (rs << 21) | (rt << 16) | (n & 0xffff))

    def r(fn, rd, rs, rt, sh=0):
        words.append((rs << 21) | (rt << 16) | (rd << 11) | (sh << 6) | fn)

    def br(op, rs, rt, target):
        fixups.append((len(words), target))
        i(op, rt, rs, 0)

    def label(name):
        labels[name] = len(words)

    def nop():
        words.append(0)

    i(11, 8, 4, COUNT)             # sltiu t0,a0,76
    br(4, 8, 0, "return")
    nop()
    br(4, 6, 0, "return")
    r(33, 9, 6, 4)                 # addu t1,a2,a0 (delay slot)
    i(36, 10, 9, MASK_OFFSET)        # lbu t2,mask(t1)
    r(0, 11, 0, 4, 1)              # sll t3,a0,1 (load delay)
    br(4, 10, 0, "return")
    r(33, 11, 11, 4)               # 3*preset
    r(0, 11, 0, 11, 3)             # 24*preset
    r(33, 11, 11, 6)
    i(9, 11, 11, VALUES_OFFSET)
    i(9, 12, 0, 6)
    label("loop")
    i(12, 8, 10, 1)
    br(4, 8, 0, "skip")
    r(2, 10, 0, 10, 1)             # move to next mask bit
    i(35, 9, 11, 0)
    nop()                          # R3000 load delay before store
    i(43, 9, 5, 0)
    label("skip")
    i(9, 5, 5, CHANNEL_STRIDE)
    i(9, 11, 11, 4)
    i(9, 12, 12, -1)
    br(5, 12, 0, "loop")
    nop()
    label("return")
    r(8, 0, 31, 0)
    nop()
    for index, target in fixups:
        rel = labels[target] - (index+1)
        assert -32768 <= rel <= 32767
        words[index] |= rel & 0xffff
    return struct.pack("<" + "I"*len(words), *words)


def wrapper(address, active_pointer_slot):
    """Build scratch-test wrapper + leaf, not a disc patch.

    Reproduces the stock 0x80016B8C index and unpack call, then calls the
    post-decode leaf. The caller must supply proven resident code placement
    and a validated, atomically published payload pointer slot before any
    real installation. No addresses are selected by this builder.
    """
    if any(type(x) is not int or x & 3 or not 0x80000000 <= x < 0x80200000
           for x in (address, active_pointer_slot)):
        raise ValueError("expected aligned cached PS1 RAM addresses")

    def i(op, rt, rs, n):
        return (op << 26) | (rs << 21) | (rt << 16) | (n & 0xffff)

    def r(fn, rd, rs, rt, sh=0):
        return (rs << 21) | (rt << 16) | (rd << 11) | (sh << 6) | fn

    def jal(target):
        return (3 << 26) | ((target >> 2) & 0x03ffffff)

    words = [
        i(9,29,29,-32), i(43,31,29,28),
        i(43,4,29,16), i(43,5,29,20),
        i(15,2,0,0x8009), i(9,2,2,0x91DC),
        r(0,4,0,4,1), r(33,4,4,2), i(37,2,4,0),
        i(15,4,0,0x8009), i(9,4,4,0x85C0),
        i(9,6,0,156), jal(0x80016B00), r(33,4,2,4),
        i(35,4,29,16), i(35,5,29,20),
        i(15,6,0,(active_pointer_slot+0x8000)>>16),
        i(35,6,6,active_pointer_slot), 0, 0,
        i(35,31,29,28), 0, r(8,0,31,0), i(9,29,29,32),
    ]
    # The called leaf does not alter v0; preserve the original unpack return.
    words[18]=jal(address+4*len(words))
    return struct.pack("<"+"I"*len(words), *words) + program()
