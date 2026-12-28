#!/usr/bin/env python3
"""Read-only audit of both exact DATA.BIG/EXE pairs against the state catalogue.
Outputs metadata and candidate associations only, never animation bytes.
"""
import argparse, csv, hashlib, re, struct
from pathlib import Path
from collections import Counter,defaultdict
DATA_HASH=("96178b512f7b06249a76aa79552d5c69ded7b297cff5c3545afeddb533a86c6a","9bc84905477c232adce31721d3e8e173b54048aae73b32861976d847bc693816")
EXE_HASH=("e9e68ac2f9e9f71c43526ea2744555849bb5f2ae1a622e36305f1080a1cefd8a","967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a")
LEGACY={"ba_pw.pmc","lm_pw.pmc","sr_pw.pmc"}
ALT={"anim01.pmc","animfe.pmc"}
GLOBAL={"base_pw.pmc","wpn_pw.pmc","rev1_pw.pmc","rev2_pw.pmc","rev3_pw.pmc"}
def check(ok,msg):
    if not ok: raise ValueError(msg)
def u16(b,p):return struct.unpack_from("<H",b,p)[0]
def s16(b,p):return struct.unpack_from("<h",b,p)[0]
def u32(b,p):return struct.unpack_from("<I",b,p)[0]
def sha(b):return hashlib.sha256(b).hexdigest()
def read(p,h):
    b=p.read_bytes();check(sha(b)==h,f"Wrong revision: {p}");return b
def big(b):
    check(b[:4]==b"BIGF","BIGF signature")
    n=int.from_bytes(b[8:12],"big");p=16;a={}
    for i in range(n):
        check(p+8<=len(b),"BIGF directory")
        off,size=struct.unpack_from(">II",b,p);q=b.index(0,p+8)
        name=b[p+8:q].decode("ascii").lower()
        check(name not in a and off+size<=len(b),f"Invalid entry {name}")
        a[name]=b[off:off+size];p=q+1
    return a
def pch(b,exe,rev):
    check(b[:4]==b"KCHR" and u32(b,4)==56 and u32(b,8)==508,"PCH header")
    pos=12+56*508;pos+=4+u32(b,pos);n=u32(b,pos);pos+=4
    check(n==(564 if rev==0 else 570) and pos+n*28<=len(b),"PCH metadata bounds")
    meta=[]
    for i in range(n):
        r=b[pos+i*28:pos+(i+1)*28]
        meta.append((r[9],r[25],tuple(s16(r,j) for j in (14,16,18,20,26))))
    base=0x80010000
    table=(0x80093114,0x8008ed14)[rev]
    roster=[]
    for i in range(56):
        row=b[12+508*i:12+508*(i+1)]
        code=row[504:506].decode("ascii").lower()
        ptr=u32(exe,2048+table-base+i*4)
        check(code==exe[2048+ptr-base:2048+ptr-base+2].decode("ascii").lower(),"Roster selector mismatch")
        roster.append((code,tuple(s16(row,j) for j in (0x1e8,0x1ea,0x1ec))))
    return meta,roster
def scope(bank,roster):
    if bank in LEGACY:return "legacy"
    if bank in ALT:return "alternate"
    if bank=="fluff.pmc":return "frontend"
    if bank in GLOBAL:return "shared/weapon/reversal"
    if bank in {code+"_pw.pmc" for code,_ in roster}:return "wrestler"
    raise ValueError(f"Unclassified bank {bank}")
def records(b):
    check(len(b)>=4 and b[2] in (0,1),"PMC layout")
    n=u16(b,0);stride=4 if b[2] else 12
    check(0<n and 4+n*stride<=len(b),"PMC directory")
    offsets=[u32(b,4+i*stride) for i in range(n)]
    starts=sorted(set(offsets));check(starts[0]>=4+n*stride and starts[-1]+4<=len(b),"PMC offsets")
    ends=dict(zip(starts,starts[1:]+[len(b)]))
    for i,o in enumerate(offsets):
        r=b[o:ends[o]];f=u16(r,2)
        label=b[8+i*stride:16+i*stride].split(b"\0")[0].decode("ascii","replace") if stride==12 else ""
        numbered=f+6<=len(r) and u16(r,f+2)==len(r)
        # Compact ID-less alternate layout is kept separate. Do not infer IDs.
        check(numbered or b[2]==1,"Named layout missing valid numbered footer")
        yield (i+1,o,label,u16(r,f) if numbered else None,r,f if numbered else None)
def active(s):return s in ("wrestler","shared/weapon/reversal")
def mapped(i):return i+6 if i>=68 else i
def output(path,header,rows):
    with path.open("w",newline="",encoding="utf8") as f:
        w=csv.writer(f,lineterminator="\n");w.writerow(header);w.writerows(rows)
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    for name in ("prototype_data","retail_data","prototype_exe","retail_exe","state_csv","out"):ap.add_argument(name,type=Path)
    a=ap.parse_args();a.out.mkdir(parents=True,exist_ok=True)
    states=list(csv.DictReader(a.state_csv.open()))
    check([int(x["state_decimal"]) for x in states]==list(range(94)),"Expected all 94 states")
    banks=[];metas=[];rosters=[];indexes=[];bank_rows=[];record_rows=[];state_rows=[];roster_rows=[];summary=[]
    for rev,(dp,ep) in enumerate(zip((a.prototype_data,a.retail_data),(a.prototype_exe,a.retail_exe))):
        name=("prototype","retail")[rev]
        archive=big(read(dp,DATA_HASH[rev]));exe=read(ep,EXE_HASH[rev]);meta,roster=pch(archive["wrestler.pch"],exe,rev)
        metas.append(meta);rosters.append(roster);bs={};idx=defaultdict(list)
        for bank,b in sorted(archive.items()):
            if not bank.endswith(".pmc"):continue
            sc=scope(bank,roster);rs=list(records(b));bs[bank]=(sc,rs,b)
            for ordinal,off,label,k,r,f in rs:
                if active(sc):
                    check(k is not None and k<len(meta),f"Active bank ID out of range {bank}:{ordinal}")
                    idx[k].append((bank,ordinal,label))
                elif sc=="legacy":check(k is not None and k<574,"Legacy bounds")
            bank_rows.append((name,bank,sc,len(b),len(rs),len({x[1] for x in rs}),sum(x[3] is not None for x in rs),len({x[3] for x in rs if x[3] is not None}),sum(x[3] is not None and x[3]>=len(meta) for x in rs),sha(b)))
        check(len(bs)==67,"Expected 67 banks");check(sum(len(v[1]) for v in bs.values())==(5550 if rev==0 else 5556),"Unexpected record total")
        banks.append(bs);indexes.append(idx)
        assoc=defaultdict(set);matched_states=set();requested_states=set();missing=[]
        for row in states:
            state=row["state_hex"]
            for cell in row[name+"_local_motion_calls"].split(";"):
                if not cell:continue
                pc,args=cell.split("=")
                for arg in args.split("/"):
                    role,v=arg.split(":")
                    if v=="?":continue
                    k=int(v,16);requested_states.add(state);assoc[k].add(state)
                    entries=idx.get(k,[])
                    if entries:matched_states.add(state)
                    else:missing.append((state,k))
                    m=meta[k] if k<len(meta) else ("","",())
                    labels=sorted({label for _,_,label in entries})
                    # Preserve aliases, duplicate numeric IDs and bank/row provenance.
                    provenance=";".join(f"{bank}:{ordinal}:{label}" for bank,ordinal,label in entries)
                    state_rows.append((name,state,pc,role,k,m[0],m[1],";".join(map(str,m[2])),len(entries),";".join(labels),provenance))
        for bank,(sc,rs,b) in bs.items():
            for ordinal,off,label,k,r,f in rs:
                m=meta[k] if active(sc) else ("","",())
                record_rows.append((name,bank,sc,ordinal,off,label,k if k is not None else "",m[0],m[1],";".join(map(str,m[2])),";".join(sorted(assoc[k])) if active(sc) else ""))
        for i,(code,slots) in enumerate(roster):
            bank=code+"_pw.pmc";check(bank in bs,f"Missing wrestler bank {bank}")
            own={x[3] for x in bs[bank][1]};global_ids={k for k,entries in idx.items() if any(n in GLOBAL for n,_,_ in entries)}
            flags=["own" if k in own else "shared" if k in global_ids else "negative" if k<0 else "unresolved" for k in slots]
            roster_rows.append((name,i,code,bank,len(bs[bank][1]),*slots,*flags))
        summary.append((name,len(bs),sum(len(v[1]) for v in bs.values()),sum(len(v[1]) for v in bs.values() if active(v[0])),len(idx),len(requested_states),len(matched_states),sorted(set(missing)),Counter(flags for row in roster_rows if row[0]==name for flags in row[-3:])))
    check([x[0] for x in rosters[0]]==[x[0] for x in rosters[1]],"Roster order differs")
    cross=[]
    for bank,(sc,rs,b) in banks[0].items():
        sc2,rr,b2=banks[1][bank];check(sc==sc2,"Bank scope mismatch")
        def keys(rows,is_prototype):
            out=[]
            for _,_,label,k,r,f in rows:
                if active(sc) and k is not None:
                    key=mapped(k) if is_prototype else k
                    payload=r[:f]+r[f+2:]
                else:key=k;payload=r
                out.append((label,key,sha(payload)))
            return Counter(out)
        l=keys(rs,True);r=keys(rr,False)
        common=sum((l&r).values());cross.append((bank,sc,len(rs),len(rr),int(b==b2),common,len(rs)-common,len(rr)-common))
    slot_rows=[]
    for i,m in enumerate(metas[1]):
        j=i if i<68 else i-6 if i>=74 else None
        p=metas[0][j] if j is not None else None
        # Response IDs are compared after translating nonnegative values in range.
        presp=tuple(mapped(x) if 0<=x<564 else x for x in p[2]) if p else None
        e0=indexes[0].get(j,[]) if j is not None else [];e1=indexes[1].get(i,[])
        slot_rows.append((j if j is not None else "",i,p[0] if p else "",m[0],p[1] if p else "",m[1],";".join(map(str,p[2])) if p else "",";".join(map(str,m[2])),int(p[0:2]==m[0:2] and presp==m[2]) if p else "",len(e0),len(e1),";".join(sorted({x[2] for x in e0})),";".join(sorted({x[2] for x in e1}))))
    output(a.out/"banks.csv",["revision","bank","scope","bytes","rows","unique_offsets","numbered_rows","unique_numbered_ids","raw_ids_outside_native_range","sha256"],bank_rows)
    output(a.out/"bank_crosswalk.csv",["bank","scope","prototype_rows","retail_rows","byte_identical_bank","exact_record_matches_after_active_id_normalization","prototype_unmatched","retail_unmatched"],cross)
    output(a.out/"state_motion_join.csv",["revision","state_hex","call_pc","receiver","requested_id_decimal","action_class","response_role_raw","response_ids_raw","active_record_occurrences","active_labels","bank_row_label_provenance"],state_rows)
    output(a.out/"roster_assignments.csv",["revision","roster_index","code","bank","bank_rows","taunt1_id","taunt2_id","finisher_id","taunt1_resolution","taunt2_resolution","finisher_resolution"],roster_rows)
    output(a.out/"motion_slots.csv",["prototype_id","retail_id","prototype_class","retail_class","prototype_response_role","retail_response_role","prototype_response_ids","retail_response_ids","metadata_fields_match_after_crosswalk","prototype_active_records","retail_active_records","prototype_active_labels","retail_active_labels"],slot_rows)
    output(a.out/"all_record_metadata.csv",["revision","bank","scope","row_ordinal","offset","label","raw_id","action_class","response_role","response_ids","direct_request_state_candidates"],record_rows)
    for row in summary:print(row)
    print("crosswalk exact records",sum(x[5] for x in cross),"unmatched",sum(x[6] for x in cross),sum(x[7] for x in cross))
    print("metadata fields match",sum(x[8]==1 for x in slot_rows),"differ",sum(x[8]==0 for x in slot_rows))
    print("state 49:",*[x[:10] for x in state_rows if x[1]=="49"],sep="\n")
if __name__=="__main__":main()
