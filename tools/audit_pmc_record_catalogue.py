#!/usr/bin/env python3
"""Record-level motion catalogue and bounded subsidiary-request trace.

Requires sibling audit_gameplay_states.py, audit_state_pmc_banks.py and
audit_legacy_pmc_and_dynamic_states.py. Nothing writes to the source binaries.
"""
import argparse, csv, struct
from collections import defaultdict, Counter, deque
from pathlib import Path
import audit_gameplay_states as st
import audit_state_pmc_banks as pm
import audit_legacy_pmc_and_dynamic_states as old

# Verified function entry and next prologue. No guessed call graph expansion.
HELPERS=((0x800C6604,0x800C6FC0,0x800C3C94,0x800C4770),
(0x800C7570,0x800C7904,0x800C4D70,0x800C5104),
(0x800BFEE8,0x800C0608,0x800BCFCC,0x800BD700),
(0x800C6248,0x800C6444,0x800C38EC,0x800C3AE8),
(0x800C64EC,0x800C6594,0x800C3B90,0x800C3C38),
(0x800BF5D4,0x800BFAB8,0x800BC648,0x800BCB64),
(0x800C61E8,0x800C6248,0x800C388C,0x800C38EC),
(0x800D499C,0x800D4E60,0x800D2A58,0x800D2F1C),
(0x800D4E60,0x800D5454,0x800D2F1C,0x800D3510),
(0x800C566C,0x800C56E8,0x800C2CA8,0x800C2D24))
def target(pc,w):return ((pc+4)&0xf0000000)|((w&0x3ffffff)<<2)
def trace(d,r,start,end,entry,dispatch=False):
    """Separate local abstract paths; fork conditional branches conservatively.
    At most 24 distinct register tuples per PC, then stop that path; no stack
    restoration/load-delay simulation and no recursive unknown calls.
    """
    v=[None]*32;v[0]=0
    v[16 if dispatch else 4]="self"
    todo=deque([(entry,tuple(v))]);seen=defaultdict(set);calls=set();exits=set();capped=set()
    while todo:
        pc,reg=todo.popleft()
        if not start<=pc<end or pc%4:exits.add(pc);continue
        if reg in seen[pc]:continue
        if len(seen[pc])>=24:capped.add(pc);continue
        seen[pc].add(reg);v=list(reg);w=st.ins(d,r,pc);op=w>>26;fn=w&63
        if op in (2,3,1,4,5,6,7) or (op==0 and fn in (8,9)):
            st.step(st.ins(d,r,pc+4),v)
            if op==3:
                a=target(pc,w);role=v[4] if isinstance(v[4],str) else "?"
                mid=v[5] if isinstance(v[5],int) and 0<=v[5]<65536 else None
                calls.add((pc,a,role,mid))
                for k in list(range(1,16))+[24,25,31]:v[k]=None
                nexts=[pc+8]
            elif op==2:nexts=[target(pc,w)]
            elif op==0:
                # The state-00 entrance/sequence helper has one verified
                # 12-entry switch on the wrestler halfword +0xC0.
                jump_pc,table_pc=(0x800C6898,0x800B444C) if r.name=="prototype" else (0x800C3F40,0x800B0B08)
                if pc==jump_pc and w==0x00400008:
                    assert st.ins(d,r,pc-32)&0xffff==12
                    nexts=struct.unpack_from("<12I",d,table_pc-r.base)
                    assert all(start<=q<end and q%4==0 for q in nexts)
                else:
                    if w!=0x03e00008:exits.add(pc)
                    continue
            else:nexts=[pc+8,pc+4+st.signed(w&65535)*4]
        else:
            st.step(w,v);nexts=[pc+4]
        todo.extend((n,tuple(v)) for n in nexts)
    return calls,capped,exits

def dispatch_links(d,r,helper_entries):
    # Structural branch reachability independent of register-value path cap.
    out=defaultdict(set)
    for state,entry in enumerate(st.table(d,r)):
        todo=deque([entry]);seen=set()
        while todo:
            pc=todo.popleft()
            if pc in seen or not r.start<=pc<r.join:continue
            seen.add(pc);w=st.ins(d,r,pc);op=w>>26;fn=w&63
            if op==3:
                dest=target(pc,w)
                if dest in helper_entries:out[dest].add((state,pc))
                todo.append(pc+8)
            elif op==2:todo.append(target(pc,w))
            elif op in (1,4,5,6,7):todo.extend([pc+8,pc+4+st.signed(w&65535)*4])
            elif op==0 and fn in (8,9):continue
            else:todo.append(pc+4)
    return out

def state_candidates(d,r,i,lookup):
    bounds=[x[i*2:i*2+2] for x in HELPERS];entries={a for a,b in bounds}
    links=dispatch_links(d,r,entries);rows=[];diagnostics=[]
    for entry,end in bounds:
        assert st.ins(d,r,entry)>>16==0x27bd and st.ins(d,r,end)>>16==0x27bd
        cs,cap,exits=trace(d,r,entry,end,entry)
        diagnostics.append((r.name,f"{entry:08X}",f"{end:08X}",len(links[entry]),len(cap),len(exits)))
        for state,caller in sorted(links[entry]):
            for pc,dest,role,mid in sorted(cs,key=lambda t:(t[0],t[1],t[2],-1 if t[3] is None else t[3])):
                if dest!=r.motion or mid is None or mid not in lookup:continue
                rows.append((r.name,f"{state:02X}",f"{caller:08X}",f"{entry:08X}",f"{pc:08X}",role,mid,"helper-literal",lookup[mid]))
    # Common locomotion fallback helper. Concrete returns visible in C55C8/
    # C2BEC; two weapon choices from nested leaf and one apron return.
    common=0x800C566C if i==0 else 0x800C2CA8
    pc=0x800C55C8 if i==0 else 0x800C2BEC
    leaf=0x800D67B4 if i==0 else 0x800D498C
    # Confirm return producer's known immediate values and leaf return candidates.
    end=common
    producer_words={st.ins(d,r,p) for p in range(pc,end,4)}
    expected=(0x32,0x33,0x34,0x17)
    assert all(any(w&0xffff==v and w>>26==9 for w in producer_words) for v in expected)
    leaf_ids=old.helper_returns(d,r,leaf,leaf+0x30)
    assert leaf_ids==({146,154} if i==0 else {152,160})
    pcall=0x800C56D0 if i==0 else 0x800C2D0C
    assert st.ins(d,r,pcall)==0x0c000000|((r.motion>>2)&0x3ffffff)
    for state,caller in sorted(links[common]):
        for mid in sorted(set(expected)|leaf_ids):
            if mid in lookup:rows.append((r.name,f"{state:02X}",f"{caller:08X}",f"{common:08X}",f"{pcall:08X}","self",mid,"fallback-return-candidate",lookup[mid]))
    # Explicit target-entry states rather than dispatch-origin states:
    # pin-split target enters 3F immediately before motion 63/64.
    pin_set,pin_call,pin_helper=(0x800C0160,0x800C0188,0x800BFEE8) if i==0 else (0x800BD258,0x800BD280,0x800BCFCC)
    assert st.ins(d,r,pin_set)==0x0c000000|((r.setter>>2)&0x3ffffff)
    assert st.ins(d,r,pin_set+4)==0x2405003f
    assert st.ins(d,r,pin_call)==0x0c000000|((r.motion>>2)&0x3ffffff)
    for mid in (63,64):
        rows.append((r.name,"3F",f"{pin_set:08X}",f"{pin_helper:08X}",f"{pin_call:08X}","target",mid,"explicit-target-entry-before-request",lookup[mid]))
    # Lift partner's state 39 is set immediately after its motion request.
    lift_call,lift_set=(0x800CB59C,0x800CB5AC) if i==0 else (0x800C92C4,0x800C92D0)
    assert st.ins(d,r,lift_set)==0x0c000000|((r.setter>>2)&0x3ffffff)
    assert st.ins(d,r,lift_set-4 if i==0 else lift_set+4)==0x24050039
    for mid in ((101,103) if i==0 else (107,109)):
        rows.append((r.name,"39",f"{lift_set:08X}","",f"{lift_call:08X}","target",mid,"explicit-target-entry-after-request",lookup[mid]))
    return rows,diagnostics

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    for k in ("prototype_data","retail_data","prototype_exe","retail_exe","prototype_overlay","retail_overlay","out"):ap.add_argument(k,type=Path)
    a=ap.parse_args();a.out.mkdir(exist_ok=True,parents=True)
    audit=a.out/"base";follow=a.out/"followup";audit.mkdir(exist_ok=True);follow.mkdir(exist_ok=True)
    # Use the prior scripts' deterministic output supplied via their command-line invocations.
    import subprocess,sys
    state=a.out/"state.csv"
    with state.open("w") as f:subprocess.run([sys.executable,st.__file__,str(a.prototype_overlay),str(a.retail_overlay)],check=True,stdout=f)
    args=[str(x) for x in (a.prototype_data,a.retail_data,a.prototype_exe,a.retail_exe)]
    subprocess.run([sys.executable,pm.__file__,*args,str(state),str(audit)],check=True,stdout=subprocess.DEVNULL)
    subprocess.run([sys.executable,old.__file__,*args,str(a.prototype_overlay),str(a.retail_overlay),str(follow)],check=True,stdout=subprocess.DEVNULL)
    def rows(p):return list(csv.DictReader(p.open()))
    base=rows(audit/"all_record_metadata.csv");direct=rows(audit/"state_motion_join.csv");dynamic=rows(follow/"dynamic_state_candidates.csv")
    helpers=[];diag=[];slots=[];slot_summ=[];catalog=[];state_summary=[]
    for i,(dp,ep,op,r) in enumerate(zip((a.prototype_data,a.retail_data),(a.prototype_exe,a.retail_exe),(a.prototype_overlay,a.retail_overlay),(st.P,st.R))):
        archive=pm.big(pm.read(dp,pm.DATA_HASH[i]));exe=pm.read(ep,pm.EXE_HASH[i]);d=st.read(op,r);meta,roster=pm.pch(archive["wrestler.pch"],exe,i)
        names=old.names(archive["wrestler.pch"]);b=archive["wrestler.pch"]
        rec=[x for x in base if x["revision"]==r.name];active=[x for x in rec if pm.active(x["scope"])]
        idx=defaultdict(list)
        for x in active:idx[int(x["raw_id"])].append(x)
        lookup={mid:";".join(sorted({x["label"] for x in values})) for mid,values in idx.items()}
        h,dd=state_candidates(d,r,i,lookup);helpers+=h;diag+=dd
        by_mid=defaultdict(set);by_dyn=defaultdict(set);by_h=defaultdict(set);by_slot=defaultdict(set);by_role=defaultdict(set)
        for x in direct:
            if x["revision"]==r.name:by_mid[int(x["requested_id_decimal"])].add(x["state_hex"])
        for x in dynamic:
            if x["revision"]==r.name and x["requested_motion_id_decimal"]:by_dyn[int(x["requested_motion_id_decimal"])].add(x["state_hex"])
        for row in h:by_h[row[6]].add(row[1])
        for j,(code,assigned) in enumerate(roster):
            raw=b[12+j*508:12+(j+1)*508];own=code+"_pw.pmc"
            # Native move selector indexes 0x28 + 22*row + 2*column;
            # 14 rows, columns 0..9 moves and column 10 the taunt pool.
            fields=[(f"grid:{rr}:{col}",40+22*rr+2*col) for rr in range(14) for col in range(11)]
            fields.extend([("taunt1",0x1e8),("taunt2",0x1ea),("finisher",0x1ec)])
            for field,offset in fields:
                mid=pm.s16(raw,offset)
                assert mid==-1 or 0<=mid<len(meta),(r.name,code,field,mid)
                if mid<0:continue
                vals=idx.get(mid,[])
                ownrows=[x for x in vals if x["bank"]==own]
                shared=[x for x in vals if x["scope"]=="shared/weapon/reversal"]
                resolution="own" if ownrows else "shared" if shared else "other-active-only" if vals else "no-active-row"
                actual=ownrows or shared # do not assign a different wrestler's animation merely by matching ID
                slots.append((r.name,j,code,names[code][1],field,f"{offset:03X}",mid,meta[mid][0],meta[mid][1],resolution,";".join(f"{x['bank']}:{x['row_ordinal']}:{x['label']}" for x in actual)))
                for x in actual:
                    key=(x["bank"],x["row_ordinal"]);by_slot[key].add(f"{code}:{field}")
                    if field in ("taunt1","taunt2","finisher") or field.startswith("grid:") and field.endswith(":10"):by_role[key].add("taunt-pool" if field.startswith("grid:") else field)
        # The taunt selector's 14 first-column halfwords are read by native
        # 22*index+0x3C arithmetic. In state zero it can also read equipped
        # taunts +0x1E8/+0x1EA. Verify these load anchors in each revision.
        ts=(0x800C5F94,0x800C61E8) if i==0 else (0x800C362C,0x800C388C)
        tw=[st.ins(d,r,pc) for pc in range(*ts,4)]
        assert any(w>>26==37 and w&65535==0x3c for w in tw)
        assert all(any(w>>26==33 and w&65535==off for w in tw) for off in (0x1e8,0x1ea))
        taunt_states={s for s,_ in dispatch_links(d,r,{ts[1]})[ts[1]]}
        root=HELPERS[0][i*2:i*2+2]
        cc,_,_=trace(d,r,*root,root[0])
        if any(dest==ts[1] for _,dest,_,_ in cc):taunt_states.add(0)
        assert taunt_states=={0,0x42,0x57},taunt_states
        # Explicit native grapple/attack selector: state 0F set before
        # equipped finisher or regular grid request. Failed branches may
        # instead set 0E or call another selector. This is conditional.
        ss,finload,fincall,gridload,gridcall=((0x800BF6B0,0x800BF710,0x800BF770,0x800BF7D8,0x800BFA1C) if i==0 else (0x800BC724,0x800BC77C,0x800BC7D0,0x800BC838,0x800BCA7C))
        assert st.ins(d,r,ss)==0x0c000000|((r.setter>>2)&0x3ffffff)
        assert st.ins(d,r,ss+4)==0x2405000f
        assert st.ins(d,r,finload)==0x849001ec and st.ins(d,r,gridload)==0x94720028
        assert all(st.ins(d,r,p)==0x0c000000|((r.motion>>2)&0x3ffffff) for p in (fincall,gridcall))
        # Native response descriptor lookup tests +0x19 and conditionally
        # sets state 10 before requesting the selected response motion.
        resp_check,resp_set,resp_call=((0x800BDC7C,0x800BDCE8,0x800BDD18) if i==0 else (0x800BAB00,0x800BAB7C,0x800BABA4))
        assert st.ins(d,r,resp_check)==0x92420019 and st.ins(d,r,resp_set-8)==0x24050010
        assert st.ins(d,r,resp_set)==0x0c000000|((r.setter>>2)&0x3ffffff) and st.ins(d,r,resp_call)==0x0c000000|((r.motion>>2)&0x3ffffff)
        # The selector actually loads all five response metadata fields.
        response_select=0x800C56E8 if i==0 else 0x800C2D24
        words=[st.ins(d,r,p) for p in range(response_select,response_select+0x208,4)]
        assert all(any(w>>26 in (33,37) and w&65535==off for w in words) for off in (14,16,18,20,26))
        incoming=defaultdict(set)
        for source in idx:
            for mid in meta[source][2]:
                if mid>=0:incoming[mid].add(source)
        selector_known=set()
        for x in rec:
            key=(x["bank"],x["row_ordinal"]);scope=x["scope"];act=pm.active(scope);mid=int(x["raw_id"]) if x["raw_id"] else None
            code=x["bank"][:2];owner=names[code][1] if scope=="wrestler" else ("Stevie Ray (old SR code)" if x["bank"]=="sr_pw.pmc" else "Lizmark Jr. similarity candidate" if x["bank"]=="lm_pw.pmc" else "Hollywood Hogan similarity candidate" if x["bank"]=="ba_pw.pmc" else "")
            # ID matches are contextual, not assignments for inactive banks.
            states1=sorted(by_mid[mid]) if act else [];states2=sorted(by_dyn[mid]) if act else [];states3=sorted(by_h[mid]) if act else []
            role_kinds=by_role[key]
            selector=sorted(f"{s:02X}" for s in taunt_states) if "taunt-pool" in role_kinds else ["00"] if role_kinds&{"taunt1","taunt2"} else []
            selector_known.update(selector)
            move_route="0F" if act and ("finisher" in role_kinds or any(":grid:" in f and not f.endswith(":10") for f in by_slot[key])) else ""
            response_route="10" if act and x["response_role"]=="1" and mid in incoming else ""
            selector_known.update(v for v in (move_route,response_route) if v)
            catalog.append((r.name,x["bank"],scope,owner,x["row_ordinal"],x["offset"],x["label"],x["raw_id"],x["action_class"],x["response_role"],x["response_ids"],";".join(sorted(by_role[key])),";".join(sorted(by_slot[key])),";".join(states1),";".join(states2),";".join(states3),";".join(selector),move_route,response_route,";".join(map(str,sorted(incoming[mid]))) if act else "","native-ID candidate" if act and (states1 or states2 or states3 or selector or move_route or response_route) else "unmapped active" if act else "separate namespace"))
        ds={s for v in by_mid.values() for s in v};dy={s for v in by_dyn.values() for s in v};hp={s for v in by_h.values() for s in v}
        for s in range(94):
            sh=f"{s:02X}";state_summary.append((r.name,sh,int(sh in ds),int(sh in dy),int(sh in hp),int(sh in selector_known)))
        print(r.name,"direct/dynamic",len(ds|dy),"including subsidiary candidates",len(ds|dy|hp|selector_known),"new helper/selector states",sorted((hp|selector_known)-(ds|dy)))
    pm.output(a.out/"subsidiary_requests.csv",["revision","dispatch_state_hex","call_to_helper_pc","helper_entry","motion_request_pc","abstract_receiver","motion_id","evidence","active_label_candidates"],helpers)
    pm.output(a.out/"helper_trace_diagnostics.csv",["revision","helper_entry","next_prologue","dispatch_call_sites","capped_pc_count","out_of_range_transfer_count"],diag)
    pm.output(a.out/"roster_motion_slots.csv",["revision","roster_index","code","name","field","row_offset_hex","motion_id","action_class","response_role","resolution","resolved_bank_rows"],slots)
    pm.output(a.out/"state_coverage.csv",["revision","state_hex","direct_literal","previous_dynamic","subsidiary_candidate","moveset_or_taunt_or_response_selector_candidate"],state_summary)
    header=["revision","bank","scope","owner_or_candidate","row_ordinal","offset","native_label","raw_motion_id","action_class","raw_response_role","response_ids","verified_roster_slot_kind","roster_slot_provenance","direct_state_candidates","dynamic_state_candidates","subsidiary_dispatch_candidates","taunt_selector_state_candidates","moveset_entry_state_candidate","response_entry_state_candidate","incoming_response_source_ids","state_link_status"]
    # Partition by revision and scope, and into <=750 record blocks for transport.
    for rev in ("prototype","retail"):
        selected=[x for x in catalog if x[0]==rev]
        assert len(selected)==(5550 if rev=="prototype" else 5556)
        for k in range(0,len(selected),750):pm.output(a.out/f"records-{rev}-{1+k//750:02}.csv",header,selected[k:k+750])
    print("record counts",Counter(x[-1] for x in catalog),"slots",Counter((x[0],x[-2]) for x in slots));print("all record rows",len(catalog))
if __name__=="__main__":main()
