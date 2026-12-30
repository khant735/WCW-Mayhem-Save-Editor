#!/usr/bin/env python3
"""Read-only native music selector and optional ZZMUSIC.BIG archive audit.

Supply directories with the user's own original game files. No audio is exported.
Outputs JSON metadata (names, offsets, sizes, hashes and associations) to stdout.
"""
import argparse
import collections
import hashlib
import json
import struct
from pathlib import Path

BASE = 0x8000F800
PROFILES = {
    "retail": ("SLUS_009.63", "967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a",
               0x7C234, 0x7C0B0, 0x800302DC, 0x8003B5D4, 0x8004900C, 0x8003060C, 0x800B08E0),
    "prototype": ("PSX.EXE", "e9e68ac2f9e9f71c43526ea2744555849bb5f2ae1a622e36305f1080a1cefd8a",
                  0x80654, 0x804D0, 0x80033F5C, 0x8003EEF4, 0x8004C14C, 0x8003428C, 0x800B4260),
}
FACTIONS = ("WCW", "nWo Black and White", "nWo Wolfpac", "Horsemen", "Cruiserweight", "Hardcore")
FALLBACK = (24, 23, 21, 20, 19, 19)

def sha(data): return hashlib.sha256(data).hexdigest()

def word(data, pos): return struct.unpack_from("<I", data, pos)[0]

def cstring(data, pos):
    if not 0 <= pos < len(data): raise ValueError("string pointer outside file")
    return data[pos:data.index(0, pos)].decode("ascii")

def entries(data):
    if data[:2] == b"\xc0\xfb":
        end, count, pos, width = int.from_bytes(data[2:4], "big")+4, int.from_bytes(data[4:6], "big"), 6, 3
    elif data[:4] in (b"BIGF", b"BIG4"):
        count, end, pos, width = *struct.unpack_from(">II", data, 8), 16, 4
    else: raise ValueError("unsupported BIG signature")
    if not pos <= end <= len(data) or count > (end-pos)//(2*width+1):
        raise ValueError("invalid BIG directory")
    for index in range(count):
        if pos+2*width >= end: raise ValueError("truncated BIG entry")
        off = int.from_bytes(data[pos:pos+width], "big")
        size = int.from_bytes(data[pos+width:pos+2*width], "big")
        pos += 2*width
        stop = data.index(0, pos, end)
        name = data[pos:stop].decode("ascii")
        if off < end or off+size > len(data): raise ValueError("invalid BIG extent")
        yield index, name, off, size
        pos = stop+1

def get_entry(data, name):
    matches = [(o,s) for _,n,o,s in entries(data) if n.lower()==name]
    if len(matches)!=1: raise ValueError("missing or duplicate "+name)
    off,size=matches[0]
    return data[off:off+size]

def audit(directory, revision):
    filename, digest, table, indices, selector, accessor, loader, menu, overlay_base = PROFILES[revision]
    exe = (directory/filename).read_bytes()
    if sha(exe)!=digest: raise ValueError("unrecognized executable: "+filename)
    if struct.unpack_from("<26h", exe, indices)!=tuple(range(26)):
        raise ValueError("music directory indices differ")
    if word(exe, accessor-BASE)!=0x848201F2: raise ValueError("roster ID accessor differs")
    native = []
    for i in range(30):
        key, index, ptr = struct.unpack_from("<hhI", exe, table+i*8)
        native.append({"key":key, "index":index, "label":cstring(exe,ptr-BASE)})
    if native[0]["key"]!=-1 or native[-1]["key"]!=-1: raise ValueError("selector terminators differ")
    direct = {r["key"]:r for r in native[1:-1]}
    pch = get_entry((directory/"DATA.BIG").read_bytes(), "wrestler.pch")
    if pch[:4]!=b"KCHR" or struct.unpack_from("<II",pch,4)!=(56,508):
        raise ValueError("unexpected wrestler.pch layout")
    strings=12+56*508+4
    roster=[]
    for i in range(56):
        row=pch[12+i*508:12+(i+1)*508]
        key=struct.unpack_from("<h",row,498)[0]
        faction=row[31]
        index=direct[key]["index"] if key in direct else FALLBACK[faction]
        roster.append({"row":i,"code":row[504:506].decode("ascii"),"name":cstring(pch,strings+word(row,0)),
                       "music_key":key,"faction":FACTIONS[faction],"base_index":index,
                       "arena_1_index":25 if index==24 else index,
                       "arena_16_index":index,
                       "assignment":"direct" if key in direct else "faction fallback"})
    overlay_calls={}
    for name in ("FLUFF.OVR","GAME.OVR"):
        data=(directory/name).read_bytes()
        targets={"selector":selector,"frontend_pool":menu}
        overlay_calls[name]={"sha256":sha(data),"direct_jal_sites":{
            label:[f"0x{overlay_base+i:08x}" for i in range(0,len(data)-3,4)
                   if word(data,i)==(0x0C000000|((target>>2)&0x3FFFFFF))]
            for label,target in targets.items()}}
    archive=directory/"ZZMUSIC.BIG"
    tracks=[]
    if archive.is_file():
        data=archive.read_bytes()
        for i,name,off,size in entries(data):
            payload=data[off:off+size]
            tracks.append({"directory_index":i,"native_filename":name,"offset":off,"bytes":size,
                           "schl":payload.startswith(b"SCHl"),"sha256":sha(payload)})
    layout_verified=len(tracks)==26 and all(t["schl"] and t["native_filename"].lower().endswith(".asf") for t in tracks)
    groups=collections.defaultdict(list)
    for t in tracks: groups[t["sha256"]].append(t["directory_index"])
    return {"revision":revision,"executable_sha256":sha(exe),"selector":hex(selector),
            "loader":hex(loader),"native_table":native,"roster":roster,"overlays":overlay_calls,
            "archive_status":"directory inspected" if archive.is_file() else "missing",
            "archive_sha256":sha(data) if archive.is_file() else None,
            "native_index_layout_matches":layout_verified,"tracks":tracks,
            "duplicate_payload_groups":[g for g in groups.values() if len(g)>1]}

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("retail",type=Path); p.add_argument("prototype",type=Path)
    a=p.parse_args()
    r=audit(a.retail,"retail"); j=audit(a.prototype,"prototype")
    if r["native_table"]!=j["native_table"]: raise ValueError("native music table differs")
    if [{k:v for k,v in x.items() if k!="name"} for x in r["roster"]]!=[{k:v for k,v in x.items() if k!="name"} for x in j["roster"]]:
        raise ValueError("native roster assignments differ")
    cross=[]
    for x in r["tracks"]:
        for y in j["tracks"]:
            if x["sha256"]==y["sha256"]:cross.append([x["directory_index"],y["directory_index"]])
    print(json.dumps({"retail":r,"prototype":j,"cross_revision_exact_payload_matches":cross},indent=2))
if __name__=="__main__":main()

