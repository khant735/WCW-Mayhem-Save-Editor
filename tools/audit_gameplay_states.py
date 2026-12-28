"""Read-only state dispatch and local call-site audit. Requires verified GAME overlays.
Usage: python audit_gameplay_states.py prototype/GAME.OVR retail/GAME.OVR > states.csv
Local CFG exploration is conservative; dynamic and subsidiary calls are not resolved.
"""
import argparse, csv, hashlib, re, struct, sys
from collections import deque
from pathlib import Path
from dataclasses import dataclass
@dataclass(frozen=True)
class Rev:
    name:str; sha:str; base:int; table:int; start:int; fallback:int; join:int; setter:int; motion:int
P=Rev("prototype","997d30dbe5aa2184a1d9f625ced31339073111d5a1c29917206827f8f0c534c4",0x800b4260,0x800b447c,0x800c8c30,0x800cd120,0x800cd12c,0x800bbd38,0x800c53ec)
R=Rev("retail","9be8928a8d7dbcd1eaf3dc8c068792fd9c410fba6be49c831fbb5ae804c803a7",0x800b08e0,0x800b0b38,0x800c654c,0x800cb090,0x800cb09c,0x800b8a14,0x800c2a10)
def read(p,r):
    data=p.read_bytes()
    if hashlib.sha256(data).hexdigest()!=r.sha:raise ValueError(f"Wrong revision: {p}")
    return data
def signed(x):return x-65536 if x&32768 else x
def ins(d,r,pc):return struct.unpack_from("<I",d,pc-r.base)[0]
def step(w,regs):
    op=w>>26; rs=w>>21&31;rt=w>>16&31;rd=w>>11&31;fn=w&63;sa=w>>6&31;imm=w&65535
    a,b=regs[rs],regs[rt]; dest=None;val=None
    if op==0:
        if fn in (0,2,3):
            dest=rd
            if isinstance(b,int):val=(b<<sa if fn==0 else b>>sa) & 0xffffffff if fn!=3 else ((b-2**32 if b&2**31 else b)>>sa)&0xffffffff
        elif fn in (32,33,34,35,36,37,38,39,42,43):
            dest=rd
            if fn in (32,33,37) and b==0:val=a
            elif fn in (32,33,37) and a==0:val=b
            elif isinstance(a,int) and isinstance(b,int):
                if fn in (32,33):val=(a+b)&0xffffffff
                elif fn in (34,35):val=(a-b)&0xffffffff
                elif fn==36:val=a&b
                elif fn==37:val=a|b
                elif fn==38:val=a^b
            # other arithmetic results deliberately unknown
        elif fn in (16,18):dest=rd
        elif fn in (4,6,7):dest=rd
    elif op in (8,9,10,11,12,13,14,15):
        dest=rt
        if op==15:val=imm<<16
        elif isinstance(a,int):
            if op in (8,9):val=(a+signed(imm))&0xffffffff
            elif op==12:val=a&imm
            elif op==13:val=a|imm
            elif op==14:val=a^imm
        elif op in (8,9) and imm==0:val=a
    elif op in (32,33,34,35,36,37,38):
        dest=rt
        if op==35 and a=="self":val={0x17c:"target",0x180:"partner",0x18c:"linked"}.get(imm)
    elif op in (16,17,18,19) and rs in (0,2):dest=rt
    if dest:regs[dest]=val
    regs[0]=0
def walk(d,r,entry):
    regs=[None]*32;regs[0]=0;regs[16]="self"
    todo=deque([(entry,tuple(regs))]);seen={};calls={};indirect=set()
    while todo:
        pc,reg=todo.popleft()
        if pc==r.join:continue
        if not r.start<=pc<r.join or pc%4:indirect.add(pc);continue
        if pc in seen:
            merged=tuple(x if x==y else None for x,y in zip(seen[pc],reg))
            if merged==seen[pc]:continue
            reg=merged
        seen[pc]=reg;v=list(reg);w=ins(d,r,pc);op=w>>26;fn=w&63
        if op in (2,3) or op in (1,4,5,6,7) or (op==0 and fn in (8,9)):
            # Include the branch/call delay slot in the local abstract scan.
            # This is not a cycle-accurate register/CPU simulation.
            step(ins(d,r,pc+4),v)
            if op in (2,3):
                target=((pc+4)&0xf0000000)|((w&0x3ffffff)<<2)
                if target in (r.setter,r.motion):
                    role=v[4] if isinstance(v[4],str) else "?"
                    arg=v[5] if isinstance(v[5],int) and v[5]<=0xffff else None
                    calls.setdefault((pc,"state" if target==r.setter else "motion"),set()).add((role,arg))
                if op==3:
                    for k in list(range(1,16))+[24,25,31]:v[k]=None
                    todo.append((pc+8,tuple(v)))
                elif r.start<=target<=r.join:todo.append((target,tuple(v)))
                else:indirect.add(pc)
            elif op==0:indirect.add(pc)
            elif op==1 and (w>>16&31) not in (0,1):indirect.add(pc)
            else:
                todo.append((pc+4+signed(w&65535)*4,tuple(v)))
                todo.append((pc+8,tuple(v)))
        else:
            step(w,v);todo.append((pc+4,tuple(v)))
    def fmt(kind):
        out=[]
        for (pc,k),vals in sorted(calls.items()):
            if k==kind:
                out.append(f"{pc:08X}="+"/".join(sorted(f"{role}:{arg:02X}" if arg is not None else f"{role}:?" for role,arg in vals)))
        return ";".join(out)
    return fmt("state"),fmt("motion"),len(seen),";".join(f"{x:08X}" for x in sorted(indirect))
def table(d,r):
    t=struct.unpack_from("<94I",d,r.table-r.base)
    if not all(r.start<=x<=r.join and x%4==0 for x in t):raise ValueError("Bad dispatch pointer")
    return t
def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument("prototype",type=Path);ap.add_argument("retail",type=Path);ap.add_argument("--move-labels",type=Path);a=ap.parse_args()
    labels={}
    if a.move_labels:
        for i,label in re.findall(r'\{\s*(\d+),\s*"([^"]+)"',a.move_labels.read_text()): labels.setdefault(int(i),set()).add(label)
    ds=[read(a.prototype,P),read(a.retail,R)];ts=[table(d,r) for d,r in zip(ds,(P,R))]
    w=csv.writer(sys.stdout,lineterminator="\n")
    w.writerow(["state_hex","state_decimal"]+[f"{r.name}_{k}" for r in (P,R) for k in ("handler","dispatch_kind","local_setter_calls","local_motion_calls","visited_instructions","unresolved_transfer_sites")]+["retail_requested_motion_label_candidates"])
    for i in range(94):
        row=[f"{i:02X}",i]
        for d,r,t in zip(ds,(P,R),ts):
            e=t[i];kind="default" if e==r.fallback else "common-tail" if e==r.join else "dedicated-or-shared"
            row.extend([f"{e:08X}",kind,*walk(d,r,e)])
        ids={int(x,16) for x in re.findall(r":([0-9A-F]+)(?=[;/]|$)",row[11])}
        row.append(";".join(f"{i}:{label}" for i in sorted(ids) for label in sorted(labels.get(i,()))))
        w.writerow(row)
if __name__=="__main__":main()
