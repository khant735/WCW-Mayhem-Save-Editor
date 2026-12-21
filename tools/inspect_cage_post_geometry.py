#!/usr/bin/env python3
"""Read-only Nitro RAM post / connector / pad bounds; no asset export."""
import argparse
import json
import struct
from pathlib import Path

def inspect(data):
    if len(data) not in (2*1024*1024,8*1024*1024):
        raise ValueError("Expected raw PS1 RAM dump")
    def offset(ptr):
        if not 0x80000000<=ptr<0x80200000:raise ValueError("Invalid RAM pointer")
        return ptr-0x80000000
    report=[]
    for slot,ptr in enumerate(struct.unpack_from("<4I",data,0x99ff8)):
        obj=offset(ptr)
        modelptr=struct.unpack_from("<I",data,obj+16)[0]
        m=offset(modelptr)
        if data[m:m+8]!=bytes.fromhex("6301010002003900"):
            raise ValueError("Unexpected turnbuckle header")
        count,start=struct.unpack_from("<II",data,m+36)
        if count!=57 or start!=72:raise ValueError("Unexpected turnbuckle descriptor")
        points=[struct.unpack_from("<hhh",data,m+start+8*i) for i in range(count)]
        def bounds(group):
            return {a:[min(p[i] for p in group),max(p[i] for p in group)] for i,a in enumerate("xyz")}
        post=points[48:57]
        if set(p[1] for p in post)!={391,831}:raise ValueError("Unexpected post levels")
        translation=struct.unpack_from("<hhh",data,obj)
        report.append({"slot":slot,"object":hex(ptr),"model":hex(modelptr),"translation":translation,
                       "all_bounds":bounds(points),"post_48_56":bounds(post),
                       "candidate_pad_0_29":bounds(points[:30]),"candidate_connector_30_47":bounds(points[30:48])})
    return report

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("ram",type=Path);a=p.parse_args()
    print(json.dumps(inspect(a.ram.read_bytes()),indent=2))
