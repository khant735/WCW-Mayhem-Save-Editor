"""Inspect Mayhem USA raw DuckStation RAM dumps; no writes to the game.
Use a clean verified GAME.OVR as the byte-level reference.
Usage: python tools/inspect_camera_regression_ram.py --game GAME.OVR before.bin after.bin
"""
import argparse
import hashlib
import importlib
import json
import struct
from pathlib import Path
from prepare_recomp import BASE, EXPECTED

RANGES=((0x800B3308,4),(0x800B3424,4),(0x800B5610,224),(0x800B5B60,8))
VERSIONS=("build_camera_hud_ppf","build_camera_select_ppf",*(f"build_camera_select_v{v}_ppf" for v in range(3,8)))
CURRENT=0x800994C8
GUARD=0x93458276

def physical(a):
    if 0x80000000<=a<0x80800000:return a-0x80000000
    if 0xa0000000<=a<0xa0800000:return a-0xa0000000
    raise ValueError(f"not a RAM address: {a:08x}")

def read(d,a,n):
    p=physical(a)
    if p+n>len(d):raise ValueError(f"RAM outside capture: {a:08x}")
    return d[p:p+n]

def u32(d,a):return struct.unpack("<I",read(d,a,4))[0]
def u16(d,a):return struct.unpack("<H",read(d,a,2))[0]
def hx(a):return f"0x{a:08X}"

def tasks(d):
    p=u32(d,CURRENT); seen=set(); output=[]
    error=None
    while p not in seen:
        if len(seen)>=128:
            error="task list exceeds diagnostic limit";break
        if p&3:
            error=f"unaligned task pointer {hx(p)}";break
        seen.add(p)
        try:
            base,top,sp,pc=(u32(d,p+i) for i in (0x44,0x5c,0x38,0x3c))
            guard=u32(d,base)
            count=u16(d,p+0x60)
            output.append(dict(id=count,address=hx(p),pc=hx(pc),sp=hx(sp),stack_base=hx(base),stack_top=hx(top),guard=hx(guard),guard_ok=guard==GUARD,sp_in_bounds=base<=sp<=top))
            p=u32(d,p+0x54)
        except ValueError as e:
            error=str(e);break
    if p in seen and seen and p!=u32(d,CURRENT) and error is None:
        error="task list closed at a different pointer"
    return output,error

def speech_stream(d):
    """Read the stream watched by native task 51, without assuming a stall."""
    ptr=u32(d,0x80097A20)
    result={"pointer":hx(ptr)}
    if not ptr:return result
    try:
        state=read(d,ptr,120)
        source=u32(d,ptr+0x24)
        result.update(callback=hx(u32(d,ptr+0x0c)),
            source_descriptor=hx(source),queue_counters=list(state[0x34:0x38]),
            buffer_states=[state[0x44+0x10*i] for i in range(4)])
        if source:
            filename=read(d,source+12,64).split(b"\0",1)[0]
            if filename and all(32<=c<127 for c in filename):
                result["source_name"]=filename.decode("ascii")
    except ValueError as e:result["error"]=str(e)
    return result

def analyze(d,original):
    if len(d) not in (2*1024*1024,8*1024*1024):
        raise ValueError("expected exact 2 MiB or 8 MiB raw RAM dump, not a save state")
    versions={"retail":original}
    for i,module in enumerate(VERSIONS,1):
        versions[f"v{i}"]=importlib.import_module(module).patch_overlay(original)
    actual=[read(d,a,n) for a,n in RANGES]
    # V2–V5 have a writable state byte at the end of the last code word;
    # exclude it only for those versions, never for retail/V1/V7.
    def match(name,data):
        for (a,n),ram in zip(RANGES,actual):
            expected=data[a-BASE:a-BASE+n]
            if name in ("v2","v3","v4","v5") and a==0x800B5610:
                allowed=(0,1,2,3) if name=="v2" else (0,1,4,5,6,7)
                if ram[-4] not in allowed:return False
                ram=ram[:-4]+ram[-3:]; expected=expected[:-4]+expected[-3:]
            if ram!=expected:return False
        return True
    identified=[name for name,data in versions.items() if match(name,data)]
    task_list,task_error=tasks(d)
    hud=[t for t in task_list if t["id"]==5]
    stack_state=None
    if "v7" in identified and len(hud)==1:
        addr=int(hud[0]["sp"],16)+872
        # Only use SP+872 when saved at the known HUD loop yield point.
        if hud[0]["pc"]==hx(0x800B5CD8) and addr<int(hud[0]["stack_top"],16):
            stack_state={"address":hx(addr),"raw":read(d,addr,1)[0]}
    return dict(bytes=len(d),sha256=hashlib.sha256(d).hexdigest(),possible_patch=identified,
        overlay_start_matches_game=read(d,BASE,32)==original[:32],
        patch_words={hx(a):read(d,a,min(n,8)).hex() for a,n in RANGES},
        controller_port1=hx(u32(d,0x8009E988)),preset=read(d,0x80099DF2,1)[0],
        camera_pointer=hx(u32(d,0x800883C8)),font_count=u32(d,0x800A1520),
        font_capacity=u32(d,0x800A1324),hud_stack_state=stack_state,
        speech_stream=speech_stream(d),tasks=task_list,task_error=task_error)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game",type=Path,required=True)
    parser.add_argument("dumps",nargs="+",type=Path)
    args=parser.parse_args()
    original=args.game.read_bytes()
    if hashlib.sha256(original).hexdigest()!=EXPECTED["GAME.OVR"]:
        raise ValueError("original GAME.OVR does not match verified USA retail")
    results={str(p):analyze(p.read_bytes(),original) for p in args.dumps}
    print(json.dumps(results,indent=2))

if __name__=="__main__":main()
