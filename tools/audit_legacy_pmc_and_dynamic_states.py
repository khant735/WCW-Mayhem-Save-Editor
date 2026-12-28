#!/usr/bin/env python3
"""Read-only follow-up to the verified state/PMC archive audit.

Run beside audit_gameplay_states.py and audit_state_pmc_banks.py.
Outputs candidate metadata only, not game content.
"""
import argparse, csv, re
from collections import Counter, deque
from pathlib import Path
import audit_gameplay_states as st
import audit_state_pmc_banks as pm

def names(b):
    assert b[:4]==b"KCHR" and pm.u32(b,8)==508
    count=pm.u32(b,4);start=12+count*508;end=start+4+pm.u32(b,start)
    out={}
    for i in range(count):
        row=b[12+i*508:12+(i+1)*508];code=row[504:506].decode().lower()
        off=start+4+pm.u32(row,0);assert start+4<=off<end
        out[code]=(i,b[off:b.index(0,off,end)].decode("ascii"))
    return out

def helper_returns(d,r,entry,end):
    """Conservative local abstract walk of leaf helper; unknown loads fork branches.
    Includes delay slots. Unknown v0 retained; this is not runtime reachability.
    """
    regs=[None]*32;regs[0]=0;todo=deque([(entry,tuple(regs))]);seen=set();out=set()
    while todo:
        pc,reg=todo.popleft()
        if (pc,reg) in seen:continue
        seen.add((pc,reg));assert entry<=pc<end and len(seen)<10000
        w=st.ins(d,r,pc);op=w>>26;v=list(reg)
        if op in (2,4,5,6,7,1) or (op==0 and w&63==8):
            st.step(st.ins(d,r,pc+4),v)
            if op==0:
                assert w==0x03e00008
                out.add(v[2]);continue
            if op==2:nexts=[((pc+4)&0xf0000000)|((w&0x3ffffff)<<2)]
            else:nexts=[pc+8,pc+4+4*st.signed(w&65535)]
        else:
            assert op!=3
            st.step(w,v);nexts=[pc+4]
        todo.extend((n,tuple(v)) for n in nexts)
    return out

# Per-build leaf entry/end, call which consumes its v0, and state slots.
P=((0x800d67e4,0x800d68e4,0x800cba84,(0x15,0x16,0x17)),
   (0x800d68e4,0x800d6914,0x800cbc3c,(0x19,)),
   (0x800d6914,0x800d6944,0x800cbda4,(0x1a,)),
   (0x800d6944,0x800d6974,0x800cbe34,(0x1b,)))
R=((0x800d49bc,0x800d4abc,0x800c98e8,(0x15,0x16,0x17)),
   (0x800d4abc,0x800d4aec,0x800c9a8c,(0x19,)),
   (0x800d4aec,0x800d4b1c,0x800c9c10,(0x1a,)),
   (0x800d4b1c,0x800d4b4c,0x800c9ca0,(0x1b,)))
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    for k in ("prototype_data","retail_data","prototype_exe","retail_exe","prototype_overlay","retail_overlay","out"):ap.add_argument(k,type=Path)
    a=ap.parse_args();a.out.mkdir(exist_ok=True,parents=True)
    legacy=[];motion=[];refs=[];older=[]
    for i,(dp,ep,op,r,spec) in enumerate(zip((a.prototype_data,a.retail_data),(a.prototype_exe,a.retail_exe),(a.prototype_overlay,a.retail_overlay),(st.P,st.R),(P,R))):
        archive=pm.big(pm.read(dp,pm.DATA_HASH[i]));exe=pm.read(ep,pm.EXE_HASH[i]);d=st.read(op,r);meta,roster=pm.pch(archive["wrestler.pch"],exe,i)
        old=names(archive["tom.pch"]);new=names(archive["wrestler.pch"])
        for code,(row,name) in sorted(old.items()):
            older.append((r.name,code,row,name,new.get(code,("",""))[0],new.get(code,("",""))[1]))
        assert old["sr"]==(49,"STEVIE RAY") and new["sy"]==(52,"STEVIE RAY")
        banks={k:list(pm.records(b)) for k,b in archive.items() if k.endswith(".pmc")}
        active={k:rows for k,rows in banks.items() if pm.active(pm.scope(k,roster))}
        for k in sorted(pm.LEGACY|pm.ALT|{"fluff.pmc","tom.pch","wrestler.pch"}):
            refs.append((r.name,k,old.get(k[:2],("",""))[1] if k in pm.LEGACY else "",new.get(k[:2],("",""))[1] if k in pm.LEGACY else "", ";".join(f"{m.start():X}" for m in re.finditer(re.escape(k.encode()),exe.lower())), ";".join(f"{m.start():X}" for m in re.finditer(re.escape(k.encode()),d.lower()))))
        def keys(rows,kind):
            if kind=="label":return Counter(t[2] for t in rows if t[2])
            return Counter(pm.sha(t[4][:t[5]]+t[4][t[5]+2:]) for t in rows if t[5] is not None)
        for k in sorted(pm.LEGACY):
            for other,rows in sorted(active.items()):
                common=[sum((keys(banks[k],kind)&keys(rows,kind)).values()) for kind in ("label","payload")]
                legacy.append((r.name,k,other,len(banks[k]),len(rows),*common,new.get(other[:2],("",""))[1]))
        lookup={}
        for k,rows in active.items():
            for ordinal,_,label,mid,*_ in rows:lookup.setdefault(mid,[]).append((k,ordinal,label))
        def add(state,call,source,receiver,ids):
            for mid in sorted(ids,key=lambda x:-1 if x is None else x):
                hits=lookup.get(mid,[])
                motion.append((r.name,f"{state:02X}",f"{call:08X}",source,receiver,"" if mid is None else mid,";".join(f"{k}:{n}:{l}" for k,n,l in hits)))
        for entry,end,call,states in spec:
            assert st.ins(d,r,call)==(0x0c000000|((r.motion>>2)&0x03ffffff))
            result=helper_returns(d,r,entry,end)
            for state in states:add(state,call,f"leaf {entry:08X} all potential returns","self",result)
        # Paired lift assignments: verified immediate writes and original request call words.
        if i==0:
            anchors=((0x800cb4f8,0x24140068),(0x800cb500,0x24160067),(0x800cb50c,0x24140066),(0x800cb510,0x24160065));pcs=(0x800cb584,0x800cb59c);pairs=((0x66,0x65),(0x68,0x67))
        else:
            anchors=((0x800c91fc,0x2414006e),(0x800c9204,0x2415006d),(0x800c9210,0x2414006c),(0x800c9218,0x2415006b));pcs=(0x800c92ac,0x800c92c4);pairs=((0x6c,0x6b),(0x6e,0x6d))
        assert all(st.ins(d,r,pc)==w for pc,w in anchors)
        for target_state,pair in zip((0x3a,0x3b),pairs):
            for pc,receiver,mid in zip(pcs,("self","target"),pair):
                assert st.ins(d,r,pc)==(0x0c000000|((r.motion>>2)&0x03ffffff))
                add(0x25,pc,f"target state {target_state:02X} explicit assignment",receiver,{mid})
    pm.output(a.out/"legacy_similarity.csv",["revision","legacy_bank","active_bank","legacy_rows","active_rows","shared_label_multiset_count","exact_record_hash_matches_excluding_footer_id","active_roster_name"],legacy)
    pm.output(a.out/"legacy_references.csv",["revision","file","tom_pch_name","wrestler_pch_name","literal_main_exe_file_offsets","literal_game_ovr_file_offsets"],refs)
    pm.output(a.out/"tom_roster.csv",["revision","code","tom_row","tom_name","active_same_code_row","active_same_code_name"],older)
    pm.output(a.out/"dynamic_state_candidates.csv",["revision","state_hex","motion_call_pc","source","receiver","requested_motion_id_decimal","active_bank_row_label"],motion)
    for r in (st.P,st.R):
        print(r.name, sorted({row[1] for row in motion if row[0]==r.name}),"candidate rows",sum(row[0]==r.name for row in motion))
if __name__=="__main__":main()
