#!/usr/bin/env python3
"""Read-only cage runtime diagnostics from a raw DuckStation PS1 RAM dump."""
import argparse
import json
import struct
from pathlib import Path
import build_cage_apron_fit as apron
import build_cage_measured_fit as measured
import build_cage_post_recess as recess
import build_cage_scale_probe as scale
import build_cage_direct_probe as direct
import build_cage_position_probe as position
from inspect_cage_geometry import model_geometry
from inspect_cage_post_geometry import inspect as post_geometry

BASE=0x80000000
CAGE_SIG=bytes.fromhex("6301010001007800")

def inspect(raw):
    if len(raw) not in (2*1024*1024,8*1024*1024):
        raise ValueError("Expected raw 2 MiB or 8 MiB PS1 RAM dump, not a save state")
    data=raw[:2*1024*1024]
    def at(addr,n):return data[addr-BASE:addr-BASE+n]
    def word(addr):return struct.unpack("<I",at(addr,4))[0]
    def matches(addr,body):return at(addr,len(body))==body
    def words(mapping):return all(word(addr)==value for addr,value in mapping.items())
    mode=next((label for label,body in [
        ("measured-fit",measured.code()),("apron-fit",apron.code()),("old 150% scale",scale.code(150)),("old 200% scale",scale.code(200))]
        if matches(apron.CAVE,body)),"unrecognized or stock")
    output={"fit_code":mode,
            "fit_hooks":[hex(word(a)) for a in apron.HOOKS],
            "direct_loader_active":words({a:direct.NEW for a,_ in direct.SITES}),
            "old_position":next((label for label,m in [("stock",position.STOCK),
                                ("Y=-394",position.words(-394)),("Y=-128",position.words(-128)),
                                ("Y=0",position.words(0))] if words(m)),"mixed/unrecognized"),
            "post_recess_code":matches(recess.CAVE,recess.body()),
            "post_recess_hooks":[hex(word(a)) for a in recess.HOOKS],
            "rope_lookup":list(struct.unpack("<12i",at(recess.ROPE,48))),
            "candidate_cages":[]}
    # The signature is not unique; only report candidates with a valid descriptor
    # and an attached type-1 object. Do not claim a model ID solely from its header.
    start=0
    while True:
        m=data.find(CAGE_SIG,start)
        if m<0:break
        start=m+1
        if m%4 or m+12253>len(data):continue
        try:g=model_geometry(data[m:m+12253])
        except ValueError:continue
        needle=struct.pack("<I",BASE+m)
        q=0;objects=[]
        while True:
            hit=data.find(needle,q)
            if hit<0:break
            q=hit+1
            o=hit-16
            if o<0 or o%4 or o+32>len(data) or data[o+30]!=1:continue
            xyz=struct.unpack_from("<hhh",data,o)
            world={a:[v+xyz[j] for v in g["bounds"][a]] for j,a in enumerate("xyz")}
            objects.append({"object":hex(BASE+o),"translation":xyz,"world_bounds":world})
        if objects:
            output["candidate_cages"].append({"model":hex(BASE+m),"geometry":g,
                                               "attached_type1_candidates":objects})
    try:
        posts=post_geometry(raw)
        for p in posts:
            p["world_post_bounds"]={a:[v+p["translation"][j] for v in p["post_48_56"][a]]
                                   for j,a in enumerate("xyz")}
        output["posts"]=posts
    except ValueError as e:output["post_error"]=str(e)
    ropes=[]
    for ptr in struct.unpack_from("<12I",data,0x99fc0):
        if not BASE<=ptr<BASE+len(data)-0x1e8:continue
        o=ptr-BASE
        if data[o+30]!=6:continue
        ropes.append({"object":hex(ptr),"start":struct.unpack_from("<hhh",data,o+0xb4),
                      "end":struct.unpack_from("<hhh",data,o+0xb4+64)})
    output["ropes"]=ropes
    return output

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("ram",type=Path);a=p.parse_args()
    print(json.dumps(inspect(a.ram.read_bytes()),indent=2))
