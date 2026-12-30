#!/usr/bin/env python3
"""Replay original MIPS singles/pair selector instructions using supplied PCH rows.

python tools/verify_music_factions.py /path/retail /path/prototype > music-factions.json
No game files or music bytes are exported; not an emulator or gameplay test.
"""
import argparse
import json
from pathlib import Path
import struct
from audit_asf_music import PROFILES, BASE, sha, word, get_entry, cstring, FALLBACK, FACTIONS

# Pair routine, live PCH slot base, arena selector address, jump table, PCH-ID
# mapping table (first searchable entry). Exact executables hash-gated below.
LAYOUT = {
    'retail': (0x80030474,0x8009c48c,0x8009c47b,0x80011828,0x8008ba3c),
    'prototype': (0x800340f4,0x8009fe9c,0x8009fe8b,0x80012a08,0x8008fe5c),
}

def sign(v,bits):
    v &= (1<<bits)-1
    return (v^(1<<(bits-1)))-(1<<(bits-1))

def pack(mem,addr,n,v):
    for i in range(n): mem[addr+i]=(v>>(8*i))&255

def replay(ex,pc,mem):
    """Bounded subset of MIPS integer ops, including branch delay slots."""
    r=[0]*32; r[4]=1; r[5]=2; r[29]=0x100000; r[31]=0x12345678
    pending=None
    def load(a,n): return sum(mem.get(a+i,0)<<(8*i) for i in range(n))
    for _ in range(4096):
        if pc==0x12345678: return sign(r[2],32)
        w=word(ex,pc-BASE)
        op=w>>26; rs=w>>21&31; rt=w>>16&31; rd=w>>11&31; sh=w>>6&31; fn=w&63
        a,b=r[rs],r[rt]; imm=sign(w,16); target=None
        if op==0:
            if fn==0:r[rd]=b<<sh
            elif fn==3:r[rd]=sign(b,32)>>sh
            elif fn==33:r[rd]=a+b
            elif fn==35:r[rd]=a-b
            elif fn==8:target=a
            elif fn==42:r[rd]=int(sign(a,32)<sign(b,32))
            else:raise ValueError(f'Unknown special instruction {pc:08x} {w:08x}')
        elif op in (2,3):
            if op==3:r[31]=pc+8
            target=(pc&0xf0000000)|((w&0x3ffffff)<<2)
        elif op==1 and rt in (0,1):
            if (sign(a,32)>=0)==bool(rt):target=pc+4+imm*4
        elif op in (4,5):
            if (a==b)==(op==4):target=pc+4+imm*4
        elif op in (6,7):
            if (sign(a,32)<=0 if op==6 else sign(a,32)>0):target=pc+4+imm*4
        elif op==9:r[rt]=a+imm
        elif op==10:r[rt]=int(sign(a,32)<imm)
        elif op==11:r[rt]=int(a<(imm&0xffffffff))
        elif op==12:r[rt]=a&(w&65535)
        elif op==15:r[rt]=(w&65535)<<16
        elif op in (32,33,35,36,37):
            a=(a+imm)&0xffffffff
            r[rt]=sign(load(a,1),8) if op==32 else sign(load(a,2),16) if op==33 else load(a,4 if op==35 else 1 if op==36 else 2)
        elif op in (40,41,43):pack(mem,(a+imm)&0xffffffff,{40:1,41:2,43:4}[op],b)
        else:raise ValueError(f'Unknown instruction {pc:08x} {w:08x}')
        r=[v&0xffffffff for v in r];r[0]=0
        pc,pending=(pc+4 if pending is None else pending),target
    raise ValueError('selector instruction bound exceeded')

def audit(path,rev):
    filename,digest,toff,_,selector,*_=PROFILES[rev]
    ex=(path/filename).read_bytes()
    if sha(ex)!=digest:raise ValueError('unrecognized executable')
    pair,rb,arena,jump,table=LAYOUT[rev]
    native={}
    for n in range(1,29):
        key,idx,_=struct.unpack_from('<hhI',ex,toff+8*n);native[key]=idx
    pch=get_entry((path/'DATA.BIG').read_bytes(),'wrestler.pch')
    assert pch[:4]==b'KCHR' and struct.unpack_from('<II',pch,4)==(56,508)
    start=12+56*508+4
    rows=[pch[12+i*508:12+(i+1)*508] for i in range(56)]
    records=[{'row':i,'code':r[504:506].decode('ascii'),'name':cstring(pch,start+word(r,0)),
              'faction':r[31],'key':struct.unpack_from('<h',r,498)[0],'priority_byte':r[28]} for i,r in enumerate(rows)]
    seed={}
    for addr,size in [(table,29*8),(jump,24)]:
        seed.update({addr+i:v for i,v in enumerate(ex[addr-BASE:addr-BASE+size])})
    def run(a,f,ar,b=None,g=None):
        m=seed.copy();m[arena]=ar
        for slot,row,fac in ((1,a,f),(2,b,g)):
            if row is None:continue
            base=rb+slot*508
            rec=records[row]
            # Only the fields actually read by the selector paths.
            pack(m,base+498,2,rec['key']);m[base+28]=rec['priority_byte'];m[base+31]=fac
            # Force standard roster branch, rather than a CAW fixture.
            pack(m,rb+2*slot-8,2,0)
        return replay(ex,selector if b is None else pair,m)
    def solo_formula(a,f,ar):
        result=native.get(records[a]['key'],FALLBACK[f])
        return 25 if result==24 and ar==1 else result
    def pair_formula(a,f,b,g,ar):
        if f==g:return FALLBACK[f]
        # Mixed-faction team selects the player furthest from neutral 8;
        # first player wins a tie. Field semantics beyond music priority unverified.
        pick=a if abs(records[a]['priority_byte']-8)>=abs(records[b]['priority_byte']-8) else b
        return solo_formula(pick,f if pick==a else g,ar)
    arenas=(0,1,16)
    # Every possible byte of the arena selector, including unknown values.
    for ar in range(256):
        assert run(0,0,ar)==(25 if ar==1 else 24)
    for a in range(56):
        r=records[a]
        r['solo_by_arena']={}
        for ar in arenas:
            result=[run(a,f,ar) for f in range(6)]
            assert result==[solo_formula(a,f,ar) for f in range(6)],(rev,a,ar,result,[solo_formula(a,f,ar) for f in range(6)])
            r['solo_by_arena'][str(ar)]=result
            # Same-faction team path tested with every row and all six affiliations.
            for f in range(6):
                assert run(a,f,ar,(a+1)%56,f)==FALLBACK[f]
    matrices={}
    for ar in arenas:
        mat=[]
        for a in range(56):
            f=records[a]['faction'];row=[]
            for b in range(56):
                g=records[b]['faction'];v=run(a,f,ar,b,g)
                assert v==pair_formula(a,f,b,g,ar),(rev,a,b,ar,v)
                row.append(v)
            mat.append(row)
        matrices[str(ar)]=mat
    for i,r in enumerate(records):
        r['default_team_indices_by_arena']={str(ar):sorted(set(matrices[str(ar)][i])|{row[i] for row in matrices[str(ar)]}) for ar in arenas}
    return {'revision':rev,'executable_sha256':digest,'faction_order':FACTIONS,
            'arena_byte_cases':256,'solo_cases':56*6*3,'same_faction_team_cases':56*6*3,
            'default_ordered_team_cases':56*56*3,'roster':records,'ordered_team_index_matrices_by_arena':matrices}

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('retail',type=Path);p.add_argument('prototype',type=Path)
    a=p.parse_args();r=audit(a.retail,'retail');j=audit(a.prototype,'prototype')
    assert r['ordered_team_index_matrices_by_arena']==j['ordered_team_index_matrices_by_arena']
    assert [{k:v for k,v in x.items() if k!='name'} for x in r['roster']]==[{k:v for k,v in x.items() if k!='name'} for x in j['roster']]
    # One compact, human-readable roster and both verified revision hashes;
    # the same matrices apply to both revisions.
    r['matching_prototype_executable_sha256']=j['executable_sha256'];r['revision']='retail and July prototype';print(json.dumps(r,separators=(',',':')))
if __name__=='__main__':main()
