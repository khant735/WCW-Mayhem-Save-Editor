"""Read-only FE selector and wrap verification using the original overlays/executables."""
import argparse
import struct
from pathlib import Path

def words(data, base, start, count):
    return struct.unpack_from('<'+'I'*count, data, start-base)

def counter(data, base, start, old):
    # Exact bounded instruction path after the animation completion check.
    # Model actor+0x48 and MIPS branch delay slot, no other actor state.
    w=words(data,base,start,9)
    assert w[:5]==(0x94820048,0,0x24420001,0xa4820048,0x3042ffff)
    r=(old+1)&0xffff
    if w[5]==0x10400002:
        assert w[6:8]==(0,0xa4800048)
        return r if r==0 else 0
    assert w[5:]==(0x2c420002,0x14400002,0,0xa4800048)
    return r if r<2 else 0

def check(overlay, exe, prototype):
    base=0x800b4260 if prototype else 0x800b08e0
    init,wrap,gate,selector,duration=(0x800cc594,0x800ccb0c,0x800ccae0,0x80047118,0x80057ad8) if prototype else (0x800cd434,0x800cda2c,0x800cda00,0x80043d58,0x80054ad8)
    initial=words(overlay,base,init,3)
    if prototype:
        assert initial==(0x24020001,0x0c011ec4,0xa4820048)
    else:
        assert initial==(0x8c45d510,0x0c0111d4,0xa4800048)
    w=words(overlay,base,gate,10)
    assert w[0]==0x94440048 and w[1]==0x0c000000|(duration>>2&0x3ffffff)
    assert w[5]==0x8c830040 and w[7:9]==(0x00031b03,0x0062182b)
    assert w[9]>>26==5 # skip wrap when cursor>>12 < duration
    entry=words(exe[2048:],0x80010000,duration,12)
    assert entry[2:]==(0x00042080,0x00822021,0x8c820000,0,0x94430002,0,0x00431021,0x90420004,0x03e00008,0)
    # Selector call after wrap; actor+0x40 zeroed on the delay-independent path.
    selector_call=0x800ccb50 if prototype else 0x800cda6c
    assert words(overlay,base,selector_call,1)==(0x0c000000|(selector>>2&0x3ffffff),)
    assert words(overlay,base,selector_call-16,1)==(0xac800040,)
    state=1 if prototype else 0
    cycle=[]
    for _ in range(8):
        cycle.append(state)
        state=counter(overlay,base,wrap,state)
    assert cycle==([1,0]*4 if prototype else [0]*8)
    # Exercise every halfword input (the runtime valid IDs are 0 and 1).
    for old in range(65536):
        assert counter(overlay,base,wrap,old)==((old+1)&0xffff if prototype and ((old+1)&0xffff)<2 else 0)
    print(('July' if prototype else 'Retail'), 'initial and completed clip IDs:', cycle, '| 65536 counter inputs verified')

if __name__=='__main__':
    cli=argparse.ArgumentParser()
    for field in ('retail_overlay','retail_exe','prototype_overlay','prototype_exe'):
        cli.add_argument(field,type=Path)
    a=cli.parse_args()
    check(a.retail_overlay.read_bytes(),a.retail_exe.read_bytes(),False)
    check(a.prototype_overlay.read_bytes(),a.prototype_exe.read_bytes(),True)
