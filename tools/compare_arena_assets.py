#!/usr/bin/env python3
"""Read-only aggregate comparison of static Mayhem P3O assets and optional BIGF archives.
No geometry/texture payloads are written. Format follows native-cpp/p3o_obj.hpp.
"""
import argparse
import collections
import hashlib
import json
import struct
import zlib
from pathlib import Path

def require(ok, message):
    if not ok:
        raise ValueError(message)

def sha(data):
    return hashlib.sha256(data).hexdigest()

def file_stats(data):
    return dict(bytes=len(data), crc32=f"{zlib.crc32(data):08x}",
                md5=hashlib.md5(data).hexdigest(), sha256=sha(data))

def binary_similarity(a,b):
    # Direct offsets only, not an edit distance; normalize by larger file.
    equal=sum(x==y for x,y in zip(a,b))
    return dict(equal_offsets=equal, denominator=max(len(a),len(b)),
                percent=round(100*equal/max(1,len(a),len(b)),4))

def decode_p3o(data):
    u16=lambda p:struct.unpack_from("<H",data,p)[0]
    u32=lambda p:struct.unpack_from("<I",data,p)[0]
    require(len(data)>=36 and u16(0)==0x163,"not P3O 0163")
    groups,blocks,n=struct.unpack_from("<3H",data,2)
    s=struct.unpack_from("<5I",data,8)
    require(36<=s[0]<=s[1]<=s[2]<=s[3]<=s[4]<=len(data)
          and s[3]-s[2]==s[4]-s[3],"invalid section limits")
    header=s[0]-12*(groups+blocks)
    require(header in (32,36) and 0<groups<=256 and 0<blocks<=256
            and 0<n and s[0]+8*n<=s[1],"invalid static directory")
    require(not (header==36 and groups==19 and u32(28)==s[4]+404),
            "skeletal models are not supported")
    vertices=[struct.unpack_from("<3h",data,s[0]+8*i) for i in range(n)]
    ranges=[]
    start=0
    for g in range(groups):
        count,off,_=struct.unpack_from("<3I",data,header+12*g)
        require(off==s[0]+8*start and start+count<=n,"group extent")
        ranges.append((start,count))
        start+=count
    require(start==n,"group count mismatch")
    num_materials=data[header-1]
    material_start=(u32(header-4)&0xffffff) or s[4]
    require(s[4]<=material_start<=len(data) and material_start+16*num_materials<=len(data),"material table")
    materials=[data[material_start+16*i:material_start+16*(i+1)].split(b"\0")[0].decode("ascii")
               for i in range(num_materials)]
    faces=[]
    idx,packet,other=s[0]+8*n,s[2],s[3]
    for i in range(blocks):
        kind,count,off,pstart=struct.unpack_from("<HHII",data,header+12*(groups+i))
        require(kind in (0,1,4,6) and off==idx and pstart==packet-s[2],"face block")
        textured=kind<=1
        corners=4 if kind in (0,6) else 3
        stride=4+12*corners if textured else 8+4*corners
        opcode=(0x3c if corners==4 else 0x34) if textured else (0x28 if corners==4 else 0x20)
        require(idx+8*count<=s[1] and packet+stride*count<=s[3] and other+stride*count<=s[4],"face extent")
        for _ in range(count):
            require(data[packet+7]&0xfc==opcode and data[other+7]&0xfc==opcode,"packet opcode")
            raw=struct.unpack_from("<4H",data,idx)[:corners]
            require(all(v%4==0 and v//4<n for v in raw),"vertex index")
            order=(2,0,1,3) if corners==4 else (0,1,2)
            indices=tuple(raw[a]//4 for a in order)
            coordinates=tuple(vertices[v] for v in indices)
            uv=tuple(tuple(data[packet+12+12*a:packet+14+12*a]) for a in order) if textured else ()
            # Exact winding-independent cyclic geometry, UV tied to corresponding corner.
            material=(u16(packet+8),u16(other+8)) if textured else None
            name=materials[material[1]] if textured and material[1]<len(materials) else None
            faces.append(dict(xyz=coordinates,uv=uv,material=material,name=name,
                              kind=kind,packet=data[packet:packet+stride],other=data[other:other+stride]))
            idx+=8
            packet+=stride
            other+=stride
    require((idx,packet,other)==(s[1],s[3],s[4]) and faces,"incomplete face coverage")
    return dict(vertices=vertices,faces=faces,groups=ranges,materials=materials)

def canonical(seq):
    seq=tuple(seq)
    rev=seq[::-1]
    return min(*(seq[i:]+seq[:i] for i in range(len(seq))),
               *(rev[i:]+rev[:i] for i in range(len(rev))))

def face_geom(f):
    return canonical(f["xyz"])

def uv_key(f):
    if f["uv"]:
        return canonical(tuple(zip(f["xyz"],f["uv"])))
    return None

def count_intersection(a,b):
    return sum((collections.Counter(a)&collections.Counter(b)).values())

def describe_model(model):
    faces=model["faces"]
    v=model["vertices"]
    return dict(vertices=len(v),unique_xyz=len(set(v)),groups=len(model["groups"]),
                groups_vertex_counts=[n for _,n in model["groups"]],
                triangles=sum(len(f["xyz"])==3 for f in faces),
                quads=sum(len(f["xyz"])==4 for f in faces),faces=len(faces),
                untextured=sum(f["material"] is None for f in faces),
                materials=model["materials"],
                material_face_counts=dict(collections.Counter(
                    f["name"] or ("untextured" if f["material"] is None else "unresolved") for f in faces)),
                primary_secondary_material_pairs=dict(collections.Counter(
                    f'{f["material"][0]}/{f["material"][1]}' for f in faces if f["material"])),
                bounds=[[min(vv[i] for vv in v),max(vv[i] for vv in v)] for i in range(3)])

def compare_models(a,b):
    af,bf=a["faces"],b["faces"]
    shared=count_intersection((face_geom(f) for f in af),(face_geom(f) for f in bf))
    # Count shared textured geometry and UV matches separately; avoid conflating IDs and names.
    at=[f for f in af if f["material"] is not None]
    bt=[f for f in bf if f["material"] is not None]
    au=[f for f in af if f["material"] is None]
    bu=[f for f in bf if f["material"] is None]
    textured=count_intersection(map(face_geom,at),map(face_geom,bt))
    uv=count_intersection(map(uv_key,at),map(uv_key,bt))
    untextured=count_intersection(map(face_geom,au),map(face_geom,bu))
    # Packet bytes may contain vertex/VRAM bookkeeping and are not synonymous with visible colour.
    packets=count_intersection(((face_geom(f),f["packet"],f["other"]) for f in au),
                               ((face_geom(f),f["packet"],f["other"]) for f in bu))
    materials=count_intersection(((uv_key(f),f["name"]) for f in at),
                                 ((uv_key(f),f["name"]) for f in bt))
    numeric=count_intersection(((uv_key(f),f["material"]) for f in at),
                               ((uv_key(f),f["material"]) for f in bt))
    # Match entire group coordinate multisets irrespective of vertex/group order.
    def group_keys(m):
        return [tuple(sorted(m["vertices"][start:start+n])) for start,n in m["groups"]]
    return dict(shared_xyz_records=count_intersection(a["vertices"],b["vertices"]),
                shared_unique_xyz=len(set(a["vertices"])&set(b["vertices"])),
                shared_group_xyz_multisets=count_intersection(group_keys(a),group_keys(b)),
                exact_faces=shared,a_only_faces=len(af)-shared,b_only_faces=len(bf)-shared,
                shared_textured_geometry=textured,shared_textured_geometry_and_uv=uv,
                shared_textured_geometry_uv_material_name=materials,
                shared_textured_geometry_uv_numeric_ids=numeric,
                shared_untextured_geometry=untextured,shared_untextured_geometry_and_packet_bytes=packets)

def floor_overlap(a,b,resolution):
    """Approximate union masks in the shared XZ bounds; no mask is saved."""
    from PIL import Image, ImageDraw, ImageChops
    points=a["vertices"]+b["vertices"]
    require(all(y==0 for x,y,z in points),"B model is not on Y=0")
    xmin,xmax=min(x for x,y,z in points),max(x for x,y,z in points)
    zmin,zmax=min(z for x,y,z in points),max(z for x,y,z in points)
    require(xmax>xmin and zmax>zmin and 2<=resolution<=8192,"invalid floor sample")
    def mask(m):
        im=Image.new("1",(resolution,resolution))
        draw=ImageDraw.Draw(im)
        for f in m["faces"]:
            draw.polygon([((x-xmin)/(xmax-xmin)*(resolution-1),
                           (z-zmin)/(zmax-zmin)*(resolution-1)) for x,y,z in f["xyz"]],fill=1)
        return im
    x,y=mask(a),mask(b)
    pixels=lambda im: sum(im.histogram()[1:])
    shared=pixels(ImageChops.logical_and(x,y))
    union=pixels(ImageChops.logical_or(x,y))
    return dict(grid=resolution,nitro_pixels=pixels(x),mayhem_pixels=pixels(y),
                shared_pixels=shared,union_pixels=union,
                overlap_percent=round(100*shared/max(1,union),6))

def ptl(data):
    require(len(data)>=4,"PTL header")
    count,magic=struct.unpack_from("<HH",data)
    require(magic==0x5029 and 0<count<=(len(data)-4)//32,"PTL directory")
    records=[]
    for i in range(count):
        p=4+32*i
        name=data[p:p+16].split(b"\0")[0].decode("ascii")
        off=struct.unpack_from("<I",data,p+20)[0]
        require(4+32*count<=off<=len(data)-8,"PTL offset")
        magic,flags=struct.unpack_from("<II",data,off)
        require(magic==16,"TIM signature")
        end=off+8
        for _ in range(2 if flags&8 else 1):
            require(end+12<=len(data),"TIM block header")
            size=struct.unpack_from("<I",data,end)[0]
            require(12<=size<=len(data)-end,"TIM block extent")
            end+=size
        records.append(dict(name=name,bytes=end-off,sha256=sha(data[off:end])))
    return records

def obj_geometry(path):
    """Read only XYZ and face corners from a prior static OBJ export."""
    vertices=[]
    faces=[]
    for line in path.read_text().splitlines():
        fields=line.split()
        if not fields: continue
        if fields[0]=="v":
            require(len(fields)>=4,"OBJ vertex")
            vertices.append(tuple(map(float,fields[1:4])))
        if fields[0]=="f":
            idx=[int(f.split("/")[0]) for f in fields[1:]]
            require(len(idx) in (3,4) and all(1<=i<=len(vertices) for i in idx),"OBJ face")
            faces.append(tuple(vertices[i-1] for i in idx))
    require(vertices and faces,"empty OBJ")
    return vertices,faces

def big_members(data):
    require(len(data)>=16 and data[:4] in (b"BIGF",b"BIG4"),"unsupported BIG")
    _,count,end=struct.unpack_from(">III",data,4)
    require(16<=end<=len(data) and count<=(end-16)//9,"BIG directory")
    p=16
    entries={}
    for _ in range(count):
        off,size=struct.unpack_from(">II",data,p)
        p+=8
        q=data.index(b"\0",p,end)
        name=data[p:q].decode("ascii").lower()
        require(end<=off<=len(data) and off+size<=len(data),"BIG extent")
        require(name not in entries or name not in {f"{n}{s}.{e}" for n in ("nitro","mayhem") for s in ("","b","h","l") for e in ("p3o","ptl","psh")},"duplicate target BIG member")
        entries[name]=memoryview(data)[off:off+size]
        p=q+1
    return entries

def shpp(data):
    require(len(data)>=16 and data[:4]==b"SHPP","SHPP signature")
    size,n=struct.unpack_from("<II",data,4)
    require(size==len(data) and 0<n<=(size-16)//8,"SHPP size/count")
    offsets=[struct.unpack_from("<I",data,20+8*i)[0] for i in range(n)]+[size]
    require(16+8*n<=offsets[0] and all(b-a>=16 for a,b in zip(offsets,offsets[1:])),"SHPP extents")
    records=[]
    for i,(a,b) in enumerate(zip(offsets,offsets[1:])):
        header,w,h=struct.unpack_from("<IHH",data,a)
        records.append(dict(tag=data[16+8*i:20+8*i].decode("ascii"),width=w,height=h,mode=hex(header&255),bytes=b-a,sha256=sha(data[a:b])))
    return records

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--models",type=Path,help="directory containing six extracted P3O assets")
    ap.add_argument("--motex",type=Path,help="MOTEX.BIG (also supplies model and PTL bytes)")
    ap.add_argument("--data",type=Path,help="DATA.BIG supplying PSH animations")
    ap.add_argument("--controls",action="store_true",help="compare all 16 non-Mayhem arena families")
    ap.add_argument("--floor-grid",type=int,action="append",default=[],help="optional PIL raster grid size (repeatable)")
    ap.add_argument("--prototype-h-obj",type=Path,help="previous prototype Mayhem H OBJ export (derived evidence only)")
    args=ap.parse_args()
    require(args.models or args.motex,"provide --models or --motex")
    out={"models":{},"comparisons":{}}
    models={}
    raw={}
    motex=big_members(args.motex.read_bytes()) if args.motex else {}
    names=[n+s+".p3o" for s in ("b","h","l") for n in ("nitro","mayhem")]
    for name in names:
        data=bytes(motex[name]) if args.motex else (args.models/name).read_bytes()
        raw[name]=data
        models[name]=decode_p3o(data)
        out["models"][name]={**file_stats(data),**describe_model(models[name])}
    for s in ("b","h","l"):
        x,y=f"nitro{s}.p3o",f"mayhem{s}.p3o"
        out["comparisons"][s]={**binary_similarity(raw[x],raw[y]),**compare_models(models[x],models[y])}
    # Cross-detail matches test whether a face simply moved to another component.
    out["cross_detail_exact_faces"]={s:{t:compare_models(models[f"nitro{s}.p3o"],models[f"mayhem{t}.p3o"])["exact_faces"] for t in ("b","h","l")} for s in ("b","h","l")}
    if args.floor_grid:
        out["b_floor_overlap"]=[floor_overlap(models["nitrob.p3o"],models["mayhemb.p3o"],n) for n in args.floor_grid]
    if args.controls:
        controls={}
        families=("ambash","bshbeac","fallbra","halowee","nnitro","roadwil","saturda","slambor","souledo","stamped","starcad","suprbrw","thunder","uncensr","ww3")
        for suffix in ("b","h","l"):
            base=models[f"mayhem{suffix}.p3o"]
            rows={}
            for family in ("nitro",)+families:
                name=family+suffix+".p3o"
                data=bytes(motex[name]) if args.motex else (args.models/name).read_bytes()
                m=decode_p3o(data)
                summary=compare_models(m,base)
                rows[name]={k:summary[k] for k in ("shared_unique_xyz","exact_faces")}
            controls[suffix]=rows
        out["controls"]=controls
    if args.prototype_h_obj:
        pv,pf=obj_geometry(args.prototype_h_obj)
        rv=models["mayhemh.p3o"]["vertices"]
        rf=[f["xyz"] for f in models["mayhemh.p3o"]["faces"]]
        out["prototype_h_derived_obj"]={"obj_sha256":sha(args.prototype_h_obj.read_bytes()),
             "vertices":len(pv),"faces":len(pf),"shared_xyz_records":count_intersection(rv,pv),
             "shared_unique_xyz":len(set(rv)&set(pv)),
             "exact_faces":count_intersection(map(canonical,rf),map(canonical,pf))}
    if args.motex:
        out["ptl"]={}
        for s in ("h","l"):
            a,b=(bytes(motex[f"{n}{s}.ptl"]) for n in ("nitro","mayhem"))
            ar,br=ptl(a),ptl(b)
            out["ptl"][s]={"nitro":{**file_stats(a),"entries":ar},"mayhem":{**file_stats(b),"entries":br},
                           "binary":binary_similarity(a,b),
                           "shared_tim_records":count_intersection((f["sha256"] for f in ar),(f["sha256"] for f in br))}
    if args.data:
        archive=big_members(args.data.read_bytes())
        a,b=(bytes(archive[n+".psh"]) for n in ("nitro","mayhem"))
        out["psh"]={"nitro":{**file_stats(a),"frames":shpp(a)},
                    "mayhem":{**file_stats(b),"frames":shpp(b)},
                    "binary":binary_similarity(a,b),
                    "shared_frame_records":count_intersection(
                        (f["sha256"] for f in shpp(a)),(f["sha256"] for f in shpp(b)))}
    print(json.dumps(out,indent=2,sort_keys=True))

if __name__=="__main__":
    main()

