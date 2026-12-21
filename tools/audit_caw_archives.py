#!/usr/bin/env python3
"""Generate a metadata-only audit from the three original CAW archives.
No artwork or game data is written. Pass extracted BIG files in the order below.
"""
import argparse, csv, hashlib, re, struct, zlib, json
from generate_caw_selector_context import context
from collections import Counter, defaultdict
from pathlib import Path

def key(s):
    return s.rstrip(' \0').lower()

def crc(b):
    return zlib.crc32(b)&0xffffffff

def members(b):
    assert b[:4]==b'BIGF'
    count,end=struct.unpack_from('>II',b,8)
    p=16
    for _ in range(count):
        o,s=struct.unpack_from('>II',b,p)
        q=b.index(0,p+8,end)
        assert end<=o<=o+s<=len(b)
        yield b[p+8:q].decode('ascii'),o,b[o:o+s]
        p=q+1

def records(b):
    count=struct.unpack_from('<I',b,8)[0]
    assert b[:4]==b'SHPP' and struct.unpack_from('<I',b,4)[0]==len(b)
    offsets=[struct.unpack_from('<I',b,20+i*8)[0] for i in range(count)]+[len(b)]
    for i in range(count):
        o,end=offsets[i:i+2]
        assert 16+count*8<=o<end<=len(b)
        n=b[16+i*8:20+i*8].decode('ascii')
        r=b[o:end]
        mode,w,h=struct.unpack_from('<IHH',r)
        extent=mode>>8
        assert mode&255==0xc1 and len(r)==extent+528 and r[extent:extent+4]==b'\x23\0\0\0'
        yield n,o,r,w,h,extent

def decoded(record):
    # EA RefPack 0x10FB/0x11FB, same bounded commands as native decoder.
    extent=int.from_bytes(record[:4],'little')>>8
    b=record[16:extent]; assert b[:2] in (b'\x10\xfb',b'\x11\xfb')
    p=5 if b[0]&1 else 2
    size=int.from_bytes(b[p:p+3],'big');p+=3
    out=bytearray()
    while True:
        c=b[p];p+=1; length=dist=lit=0
        if c<0x80:
            d=b[p];p+=1;lit=c&3;length=((c&28)>>2)+3;dist=((c&96)<<3)+d+1
        elif c<0xc0:
            d,e=b[p:p+2];p+=2;lit=d>>6;length=(c&63)+4;dist=((d&63)<<8)+e+1
        elif c<0xe0:
            d,e,f=b[p:p+3];p+=3;lit=c&3;length=((c&12)<<6)+f+5;dist=((c&16)<<12)+(d<<8)+e+1
        elif c<0xfc:lit=((c&31)<<2)+4
        else:lit=c&3
        assert p+lit<=len(b) and len(out)+lit+length<=size
        out.extend(b[p:p+lit]);p+=lit
        if c>=0xfc:break
        assert not length or 0<dist<=len(out)
        for _ in range(length):out.append(out[-dist])
    assert len(out)==size
    w,h=struct.unpack_from('<HH',record,4)
    return (w,h,bytes(out[:((w+1)//2*2)*h]),record[extent+16:])

def part(package,n):
    k=key(n)
    if package.startswith('skin'):
        for prefix,p in [('hgu','Upper arm overlay'),('hgd','Lower arm overlay'),('amu','Upper arm'),('amd','Lower arm'),('lgf','Front leg'),('lgb','Back leg'),('bot','Boot'),('hd','Head'),('ch','Chest'),('bk','Back')]:
            if k.startswith(prefix): return p
    return {'heads.psh':'Head / hair / face accessory','chests.psh':'Chest','backs.psh':'Back','arms.psh':'Arm','legs.psh':'Leg','boots.psh':'Boot'}.get(package,'')

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('retail',type=Path);ap.add_argument('prototype_psx',type=Path);ap.add_argument('prototype_caw',type=Path)
    ap.add_argument('--header',type=Path,required=True);ap.add_argument('--csv',type=Path,required=True)
    ap.add_argument('--packages-csv',type=Path)
    ap.add_argument('--trace',type=Path,help='optional exact selector replay JSON for categories/preset references')
    ap.add_argument('--labels',type=Path,default=Path(__file__).resolve().parents[1]/'native-cpp/caw_texture_labels.hpp')
    a=ap.parse_args()
    categories,preset_refs=context(json.loads(a.trace.read_text())) if a.trace else (defaultdict(set),defaultdict(set))
    labels={(p,k):v for p,k,v in re.findall(r'\{\{"([^"]+)","([^"]+)"\},"([^"]+)"\}',a.labels.read_text())}
    skins={f'skin{i}.psh':f'BARE {i}' for i in range(1,8)}
    skins.update({'skin8.psh':'WASP','skin9.psh':'BIONIC','skin10.psh':'INVISIBLE','skin11.psh':'GRID / Wireframe'})
    archives=[]; lookups=[]; decoded_lookup={}; package_rows=[]
    for build,path in [('retail',a.retail),('prototype-psx',a.prototype_psx),('prototype-caw',a.prototype_caw)]:
        data=path.read_bytes(); archive=path.name.split('-',1)[-1]
        archive='CAW.BIG' if build=='prototype-caw' else 'CAW_PSX.BIG'
        packages=list(members(data)); lookup=defaultdict(list); rows=[]
        for p,o,b in packages:
            package_rows.append(dict(build=build,archive=archive,package=p,offset=o,size=len(b),crc32=f'{crc(b):08x}',md5=hashlib.md5(b).hexdigest(),sha256=hashlib.sha256(b).hexdigest(),nested_entries=struct.unpack_from('<I',b,8)[0] if b[:4]==b'SHPP' else 0))
            if b[:4]!=b'SHPP':continue
            for i,(n,off,r,w,h,extent) in enumerate(records(b)):
                row=dict(build=build,archive=archive,package=p,package_offset=o,index=i,key=n,record_offset=off,size=len(r),width=w,height=h,bpp=8,crc32=f'{crc(r):08x}',md5=hashlib.md5(r).hexdigest(),palette_crc32=f'{crc(r[extent+16:]):08x}',body_part=part(p,n),menu_label='',evidence='',comparison='',alternate_comparison='')
                decoded_lookup[r]=decoded(r)
                row['decoded_index_md5']=hashlib.md5(decoded_lookup[r][2]).hexdigest()
                rows.append((row,r));lookup[(p,key(n))].append(r)
        archives.append((data,packages,rows));lookups.append(lookup)
    def compare(p,n,r,lookup):
        other=lookup.get((p,key(n)),[])
        return 'I' if r in other else 'D' if any(decoded_lookup[r]==decoded_lookup[o] for o in other) else 'M' if other else 'X'
    out=['// Generated by tools/audit_caw_archives.py from exact disc archives. Metadata only.','#pragma once','namespace wcw {','struct CawAuditPackage { unsigned archive_crc; const char* package; const char* states; const char* alternate; };','inline constexpr CawAuditPackage caw_audit_packages[] = {']
    allrows=[]
    for ai,(data,packages,rows) in enumerate(archives):
        grouped=defaultdict(list)
        for row,r in rows:
            p,n=row['package'],row['key']
            s=compare(p,n,r,lookups[1 if ai==0 else 0]);alt=compare(p,n,r,lookups[2]) if ai==0 else ''
            name=skins.get(p) or labels.get((p,key(n)),'')
            if name and (ai==0 or s in ('I','D')):
                row['menu_label']=name;row['evidence']='retail selector trace / skin package' if ai==0 else ('byte-identical scoped retail record; retail menu association' if s=='I' else 'same decoded index plane and embedded CLUT; retail menu association')
            else: row['evidence']='unidentified menu identity; body package only'
            if ai==0 or s in ('I','D'):
                row['selector_category']=' / '.join(sorted(categories[p,key(n)]))
                row['retail_preset_key_refs']=' / '.join(sorted(preset_refs[p,key(n)]))
            else:
                row['selector_category']=row['retail_preset_key_refs']=''
            row['comparison']={'I':'identical','D':'modified storage; same decoded indices and CLUT','M':'modified','X':'build-exclusive scoped key'}[s]
            row['alternate_comparison']={'I':'identical','D':'modified storage; same decoded indices and CLUT','M':'modified','X':'build-exclusive scoped key','':''}[alt]
            grouped[p].append((s,alt)); allrows.append(row)
        for p,rs in grouped.items():
            out.append(f'    {{0x{crc(data):08x}u, "{p}", "{"".join(s for s,_ in rs)}", "{"".join(t for _,t in rs)}"}},')
        print(rows[0][0]['build'],len(rows),'archive CRC',f'{crc(data):08x}', 'identified',sum(bool(row['menu_label']) for row,_ in rows),Counter(row['comparison'] for row,_ in rows))
    out+=['};','}']
    a.header.write_text('\n'.join(out)+'\n')
    with a.csv.open('w',newline='') as f:
        w=csv.DictWriter(f,fieldnames=allrows[0].keys());w.writeheader();w.writerows(allrows)
    if a.packages_csv:
        with a.packages_csv.open('w',newline='') as f:
            w=csv.DictWriter(f,fieldnames=package_rows[0].keys());w.writeheader();w.writerows(package_rows)
if __name__=='__main__':main()
