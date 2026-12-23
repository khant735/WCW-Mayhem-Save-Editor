#!/usr/bin/env python3
"""Aggregate prototype-to-retail arena audit; never exports game asset bytes."""
import argparse
import collections
import csv
import json
import struct
from pathlib import Path
from compare_arena_assets import (big_members, binary_similarity, compare_models, decode_p3o,
    describe_model, file_stats, ptl, require, sha, count_intersection, uv_key, face_geom)

def tim_indexed8(data):
    """Return PS1 8-bit TIM palette/index metadata and decoded RGBA (in memory)."""
    require(len(data)>=32 and struct.unpack_from("<II",data)==(16,9),"not an indexed 8-bit TIM")
    size,_,_,colors,rows=struct.unpack_from("<I4H",data,8)
    require((size,colors,rows)==(524,256,1),"unsupported CLUT dimensions")
    palette=data[20:532]
    pos=8+size
    size,_,_,words,h=struct.unpack_from("<I4H",data,pos)
    w=words*2
    require(w>0 and h>0 and size==12+w*h and pos+size==len(data),"invalid TIM pixels")
    indices=data[pos+12:]
    def rgba(v):
        return bytes(((v&31)*255//31,((v>>5)&31)*255//31,((v>>10)&31)*255//31,
                      0 if v==0 else (255 if v==0x8000 or not v&0x8000 else 128)))
    colors=[rgba(v[0]) for v in struct.iter_unpack("<H",palette)]
    pixels=b"".join(colors[i] for i in indices)
    return dict(width=w,height=h,palette_sha256=sha(palette),indices_sha256=sha(indices),
                rgba_sha256=sha(pixels)),pixels

def textures(data):
    output={}
    for i,entry in enumerate(ptl(data)):
        off=struct.unpack_from("<I",data,4+32*i+20)[0]
        info,pixels=tim_indexed8(data[off:off+entry["bytes"]])
        require(entry["name"] not in output,"duplicate texture name")
        output[entry["name"]]=({**entry,**info,"slot":i},pixels)
    return output

def compare_texture(a,b):
    x,px=a;y,py=b
    size=(x["width"],x["height"])==(y["width"],y["height"])
    return dict(a=x["name"],b=y["name"],same_tim=x["sha256"]==y["sha256"],
                same_palette=x["palette_sha256"]==y["palette_sha256"],
                same_indices=size and x["indices_sha256"]==y["indices_sha256"],
                same_rgba=size and px==py,
                equal_rgba_pixels=sum(px[i:i+4]==py[i:i+4] for i in range(0,len(px),4)) if size else None,
                total_pixels=len(px)//4 if size else None)

def low_slot_only(a,b):
    """Prove any changed bytes are only the first byte of a textured primary material ID."""
    am,bm=decode_p3o(a),decode_p3o(b)
    require(len(a)==len(b) and len(am["faces"])==len(bm["faces"]),"different low topology")
    start=struct.unpack_from("<I",a,16)[0]
    expected={}
    for af,bf in zip(am["faces"],bm["faces"]):
        require(len(af["packet"])==len(bf["packet"]),"packet stride changed")
        if af["material"] and bf["material"] and af["material"][0]!=bf["material"][0]:
            expected[start+8]=(af["material"][0],bf["material"][0],af["name"],bf["name"])
        start+=len(af["packet"])
    actual={i:(x,y) for i,(x,y) in enumerate(zip(a,b)) if x!=y}
    proven=set(actual)==set(expected) and all(actual[i]==t[:2] and t[2]==t[3] for i,t in expected.items())
    return dict(changed_bytes=len(actual),only_primary_slot_bytes=proven,
                slot_changes=[dict(old=k[0],new=k[1],material=k[2],faces=v) for k,v in
                    sorted(collections.Counter((t[0],t[1],t[2]) for t in expected.values()).items())],
                changed_offsets=sorted(actual))

def slot_matches(model,tex):
    ordered={v[0]["slot"]:name for name,v in tex.items()}
    return sum(ordered.get(f["material"][0])==f["name"] for f in model["faces"] if f["material"])

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--prototype",required=True,type=Path)
    ap.add_argument("--retail-index",required=True,type=Path)
    ap.add_argument("--retail-models",type=Path)
    ap.add_argument("--retail-motex",type=Path)
    ap.add_argument("--retail-h-pngs",type=Path,help="optional prior native retail H export folder")
    args=ap.parse_args()
    require(args.retail_models or args.retail_motex,"provide retail models or raw retail MOTEX")
    raw=args.prototype.read_bytes();proto=big_members(raw)
    retail=big_members(args.retail_motex.read_bytes()) if args.retail_motex else {}
    rows=[r for r in csv.DictReader(args.retail_index.open()) if r["path"].startswith("MOTEX.BIG/") and r["path"].count("/")==1]
    index={r["path"].split("/")[1].lower():r for r in rows}
    require(len(index)==len(rows),"ambiguous retail index names")
    if retail:
        require(all(n in retail and sha(retail[n])==r["sha256"] for n,r in index.items()),"retail archive index mismatch")
    out={"prototype_archive":{**file_stats(raw),"members":len(proto)},
         "retail_index":dict(members=len(index),common=len(proto.keys()&index.keys()),
             identical=sum(sha(proto[n])==index[n]["sha256"] for n in proto.keys()&index.keys()),
             retail_only=sorted(index.keys()-proto.keys()),prototype_only=sorted(proto.keys()-index.keys())),
         "models":{},"ptl":{},"textures":{}}
    out["classic_nitro_supplementary"]={n:{"prototype":file_stats(proto[n]),
        "retail_index_sha256":index[n]["sha256"],"identical_to_retail_sha256":sha(proto[n])==index[n]["sha256"]}
        for n in ("nitro.p3o","nitro.ptl","nitrofx.p3o","nitrofx.ptl")}
    for n in ("nitro","mayhem"):
        for s in "bhl":
            name=f"{n}{s}.p3o";a=bytes(proto[name]);b=bytes(retail[name]) if retail else (args.retail_models/name).read_bytes()
            require(sha(b)==index[name]["sha256"],"retail model index mismatch: "+name)
            am,bm=decode_p3o(a),decode_p3o(b)
            out["models"][name]={"prototype":{**file_stats(a),**describe_model(am)},
                 "retail":{**file_stats(b),**describe_model(bm)},"identical":a==b,
                 "geometry":compare_models(am,bm),"binary":binary_similarity(a,b)}
            if name=="mayheml.p3o":out["models"][name]["slot_only"]=low_slot_only(a,b)
    alltex={}
    for n in ("nitro","mayhem"):
        for s in "hl":
            name=f"{n}{s}.ptl";a=bytes(proto[name]);ta=textures(a);alltex[name]=ta
            identical=sha(a)==index[name]["sha256"]
            out["ptl"][name]={"prototype":file_stats(a),"retail_index":index[name],
                 "identical_to_retail_sha256":identical,"prototype_textures":[i[0] for i in ta.values()]}
            if identical or retail:
                tb=textures(bytes(retail[name]) if retail else a)
                out["ptl"][name]["retail_texture_comparison"]=[compare_texture(ta[k],tb[k]) for k in sorted(ta.keys()&tb.keys())]
                out["ptl"][name]["retail_slots"]={k:v[0]["slot"] for k,v in tb.items()}
    for s in "hl":
        a,b=alltex[f"nitro{s}.ptl"],alltex[f"mayhem{s}.ptl"]
        pairs=[(f"nt{k}{'l' if s=='l' else ''}",f"may{k}") for k in ("logo1","logo2","girder1","girder2","boilerplate","entrance")]
        pairs.append((f"Anim_jumbo_nit{'l' if s=='l' else ''}","Anim_jumbo_may"))
        out["textures"][s]=[compare_texture(a[x],b[y]) for x,y in pairs]
    out["prototype_internal_h_l_tim_matches"]={n:count_intersection(
        (v[0]["sha256"] for v in alltex[f"{n}h.ptl"].values()),
        (v[0]["sha256"] for v in alltex[f"{n}l.ptl"].values())) for n in ("nitro","mayhem")}
    if args.retail_h_pngs:
        from PIL import Image
        rows=[]
        t=alltex["mayhemh.ptl"]
        for path in args.retail_h_pngs.glob("asset_tim_*.png"):
            slot,name=path.name[len("asset_tim_"):].split("_",1)
            require(name.endswith("%2Etim.png"),"unexpected export name")
            name=name[:-len("%2Etim.png")]
            info,data=t[name]
            with Image.open(path) as im:
                im=im.convert("RGBA")
                rows.append(dict(name=name,prototype_slot=info["slot"],retail_export_slot=int(slot),
                    same_rgba=im.size==(info["width"],info["height"]) and im.tobytes()==data))
        require(len(rows)==len(t) and set(x["name"] for x in rows)==set(t),"incomplete retail PNG subset")
        out["mayhem_h_prior_retail_png_comparison"]=sorted(rows,key=lambda x:x["prototype_slot"])
    # Primary slots and alternate material-name candidate: check both PTLs, not a loader proof.
    for build in ("prototype","retail"):
        n="mayheml.p3o";b=bytes(proto[n]) if build=="prototype" else (bytes(retail[n]) if retail else (args.retail_models/n).read_bytes())
        model=decode_p3o(b)
        t=alltex["mayheml.ptl"]
        if build=="retail" and retail: t=textures(bytes(retail["mayheml.ptl"]))
        d={"low_package_name_matches":slot_matches(model,t),"textured_faces":sum(f["material"] is not None for f in model["faces"])}
        if build=="prototype":d["high_package_name_matches"]=slot_matches(model,alltex["mayhemh.ptl"])
        elif retail:d["high_package_name_matches"]=slot_matches(model,textures(bytes(retail["mayhemh.ptl"])))
        elif "mayhem_h_prior_retail_png_comparison" in out:
            names={x["retail_export_slot"]:x["name"] for x in out["mayhem_h_prior_retail_png_comparison"]}
            d["high_export_name_matches"]=sum(names.get(f["material"][0])==f["name"] for f in model["faces"] if f["material"])
        out.setdefault("mayhem_l_slot_check",{})[build]=d
    print(json.dumps(out,indent=2,sort_keys=True))

if __name__=="__main__":main()
