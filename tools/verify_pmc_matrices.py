"""Read-only bounded cross-revision MIPS/GTE matrix and interpolation audit.
Requires user-supplied executables; prints counts, never distributes tables.
"""
import sys,struct,math,random
from pathlib import Path
from verify_prototype_pmc import read_exe,at,signed
def native(exe,entry,angles,mat=None,interp=None,root_key=None,root_interp=None,mirror=None):
    # bounded MIPS + GPF (signed, sf=12, lm=0) subset.
    reg=[0]*32;mem=bytearray(256);lo=0;gte=[0]*32
    if mat is None:struct.pack_into('<3h',mem,0,*angles);reg[4]=0
    else:struct.pack_into('<9h',mem,32,*mat);reg[4]=angles[0]&0xffffffff
    reg[5]=32;reg[31]=0xffffffff;pc=entry;pending=None
    if interp is not None:
        left,right,weight,out,end=interp
        # Stack frame of the native interpolation path. This harness enters
        # after decompression and native Q12 division, before axis wrapping.
        mem=bytearray(512);reg[29]=0;reg[19]=weight
        struct.pack_into('<3h',mem,24,*left);struct.pack_into('<3h',mem,32,*right)
        struct.pack_into('<I',mem,168 if entry==0x8005590c else 164,4096-weight)

    if mirror is not None:
        flag,mirror_end,mirror_kind=mirror
        reg[20]=0x80;mem[0xd1]=flag
        if mirror_kind=='exact':struct.pack_into('<3h',mem,24,*angles)
    mapped={}
    if root_key is not None:
        key,table,countdown,y_scale=root_key
        mem=bytearray(2048);rec=0x100;data=0x300;output=0x20
        struct.pack_into('<H',mem,rec+0x14c,data-rec)
        struct.pack_into('<3h',mem,data+6,*key)
        reg[4:8]=[20,1,output,0] # ordinary action, second key
        mapped[table+20*4]=rec
        mapped[countdown]=0 # stable default branch, not whole actor state
        assert struct.unpack_from('<I',exe,y_scale-0x80010000)[0]==3800
    if root_interp is not None:
        left,right,weight,end=root_interp
        mem=bytearray(256);reg[16]=weight;reg[20]=0x40
        struct.pack_into('<3h',mem,0x10,*left)
        struct.pack_into('<3h',mem,0x18,*right)
    def load(a,n):
        if a in mapped:return mapped[a]
        return int.from_bytes(exe[a-0x80010000:a-0x80010000+n] if a>=0x80010000 else mem[a:a+n],'little')
    for _ in range(300):
        w=at(exe,pc);op=w>>26;rs=w>>21&31;rt=w>>16&31;rd=w>>11&31;sh=w>>6&31;fn=w&63;si=signed(w&65535,16);a=reg[rs];b=reg[rt];target=None
        if op==0:
            if fn==0:reg[rd]=b<<sh
            elif fn==2:reg[rd]=b>>sh
            elif fn==3:reg[rd]=signed(b,32)>>sh
            elif fn==8:target=a
            elif fn==18:reg[rd]=lo
            elif fn in (24,25):lo=a*b&0xffffffff
            elif fn in (32,33):reg[rd]=a+b
            elif fn in (34,35):reg[rd]=a-b
            elif fn==36:reg[rd]=a&b
            elif fn==37:reg[rd]=a|b
            elif fn==38:reg[rd]=a^b
            else:raise ValueError(hex(w))
        elif op==1 and rt==1:
            if signed(a,32)>=0:target=pc+4+si*4
        elif op==2:target=(pc&0xf0000000)|((w&0x3ffffff)<<2)
        elif op in (4,5):
            if (a==b)==(op==4):target=pc+4+si*4
        elif op==9:reg[rt]=a+si
        elif op==10:reg[rt]=int(signed(a,32)<si)
        elif op==12:reg[rt]=a&(w&65535)
        elif op==15:reg[rt]=(w&65535)<<16
        elif op in (33,35,36,37):reg[rt]=signed(load((a+si)&0xffffffff,2),16) if op==33 else load((a+si)&0xffffffff,1 if op==36 else 2 if op==37 else 4)
        elif op in (41,43):
            n=2 if op==41 else 4;mem[a+si:a+si+n]=(b&((1<<(8*n))-1)).to_bytes(n,'little')
        elif op==18:
            if rs==4:gte[rd]=signed(b&65535,16)
            elif rs==0:reg[rt]=gte[rd]
            elif w==0x4b98003d:
                for i in range(9,12):gte[i]=max(-32768,min(32767,(gte[8]*gte[i])>>12))
            else:raise ValueError(hex(w))
        else:raise ValueError(hex(w))
        reg[0]=0;reg=[v&0xffffffff for v in reg]
        pc=(pc+4 if pending is None else pending);pending=target
        if mirror is not None and pc==mirror_end:
            if mirror_kind=='selector':return reg[2] if entry==0x800554cc else reg[30]
            return struct.unpack_from('<3h',mem,24 if mirror_kind=='exact' else 40)
        if interp is not None and mirror is None and pc==end:return struct.unpack_from("<3h",mem,out)
        if root_interp is not None and pc==end:return struct.unpack_from('<3h',mem,0x40)
        if pc==0xffffffff:
            if root_key is not None:return struct.unpack_from('<3h',mem,0x20)
            return struct.unpack_from('<9h',mem,32)
    raise ValueError('limit')
def sc(x):return round(math.sin(x*math.tau/4096)*4096),round(math.cos(x*math.tau/4096)*4096)
def q(a,b):return a*b>>12
def model(angles):
    (sx,cx),(sy,cy),(sz,cz)=map(sc,angles)
    a=q(cx,sy);b=q(sx,sy)
    return q(cz,cy),q(cz,b)-q(cx,sz),q(cz,a)+q(sx,sz),q(sz,cy),q(sz,b)+q(cx,cz),q(sz,a)-q(sx,cz),-sy,q(cy,sx),q(cy,cx)
def mm(a,b):return tuple(sum(a[i*3+k]*b[k*3+j] for k in range(3))>>12 for i in range(3) for j in range(3))
def main():
    r,p=map(lambda s:read_exe(Path(s)),sys.argv[1:])
    rng=random.Random(3030)
    for name,e,m,root,t in [('retail',r,0x8005d1a0,(0x8005c780,0x8005cac0,0x8005c920),0x80091820),('prototype',p,0x80060000,(0x8005f5e0,0x8005f920,0x8005f780),0x80095c00)]:
        assert all(struct.unpack_from('<hh',e,t-0x80010000+4*i)==sc(i) for i in range(4096))
        for _ in range(1000):
            a=tuple(rng.randint(-4096,4096) for _ in range(3))
            assert native(e,m,a)==model(a),(name,a,native(e,m,a),model(a))
            (sx,cx),(sy,cy),(sz,cz)=map(sc,a)
            rx=(4096,0,0,0,cx,-sx,0,sx,cx);rz=(cz,-sz,0,sz,cz,0,0,0,4096);ry=(cy,0,sy,0,4096,0,-sy,0,cy)
            actual=(4096,0,0,0,4096,0,0,0,4096)
            for addr,angle in zip(root,(a[0],a[2],a[1])):actual=native(e,addr,(angle,),actual)
            assert actual==mm(ry,mm(rz,rx)),(name,a,actual,mm(ry,mm(rz,rx)))
        start,end=(0x8005590c,0x80055acc) if name=="retail" else (0x8005889c,0x80058a5c)
        for _ in range(1000):
            left=tuple(rng.randint(-2048,2048) for _ in range(3))
            right=tuple(rng.randint(-2048,2048) for _ in range(3))
            weight=rng.randrange(4097)
            expected=[]
            for x,y in zip(left,right):
                if abs(x-y)>2048:
                    if x<0:x+=4096
                    elif y<0:y+=4096
                expected.append((x*(4096-weight)+y*weight)>>12)
            assert native(e,start,(0,0,0),interp=(left,right,weight,40,end))==tuple(expected)
        selector,selector_end,exact,exact_end,mirror_end,map_addr=(
            (0x800554cc,0x80055500,0x8005567c,0x800556ac,0x80055aec,0x8008f3a0)
            if name=='retail' else (0x800584bc,0x800584f0,0x80058634,0x80058660,0x80058a7c,0x800937a0))
        maps=[e[map_addr-0x80010000+i*20:map_addr-0x80010000+(i+1)*20] for i in range(2)]
        assert maps[0]==bytes(range(20))
        assert maps[1]==bytes([0,1,12,13,14,15,16,17,8,18,10,11,2,3,4,5,6,7,9,19])
        for flag in (0,1,2,3,128,255):
            assert native(e,selector,(0,0,0),mirror=(flag,selector_end,'selector'))==map_addr+20*(flag&1)
            for _ in range(200):
                a=tuple(rng.choice([-32768,32767,-1,0,1,rng.randint(-32768,32767)]) for _ in range(3))
                expected=(a[0],signed((-a[1])&65535,16),signed((-a[2])&65535,16)) if flag&1 else a
                assert native(e,exact,a,mirror=(flag,exact_end,'exact'))==expected
                left=tuple(rng.randint(-2048,2048) for _ in range(3))
                right=tuple(rng.randint(-2048,2048) for _ in range(3))
                weight=rng.randrange(4097)
                normal=native(e,start,(0,0,0),interp=(left,right,weight,40,end))
                expected=(normal[0],signed((-normal[1])&65535,16),signed((-normal[2])&65535,16)) if flag&1 else normal
                assert native(e,start,(0,0,0),interp=(left,right,weight,40,end),mirror=(flag,mirror_end,'interpolated'))==expected
        print(name,'6 map selector flags; 1200 exact and 1200 interpolated mirror vectors, exact match')
        print(name,'4096 sin/cos entries; 1000 local and 1000 root matrices; 1000 interpolation vectors, exact match')
        # Root decoder's record pointer table and stable-state global addresses.
        # Scaled endpoints feed the separate native interpolation tail.
        entry,table,countdown,y_scale,blend,blend_end=(
            (0x80054cb0,0x800a6260,0x8008f4c4,0x8008f4cc,0x80044ba8,0x80044c30)
            if name=='retail' else (0x80057cb0,0x800a9c28,0x800938c4,0x800938cc,0x80047f68,0x80047ff0))
        for _ in range(1000):
            keys=[tuple(rng.randint(-32768,32767) for _ in range(3)) for _ in range(2)]
            scaled=[]
            for key in keys:
                expected=tuple(x*s>>12 for x,s in zip(key,(3686,3800,3686)))
                assert native(e,entry,(0,0,0),root_key=(key,table,countdown,y_scale))==expected
                scaled.append(expected)
            weight=rng.randrange(4097)
            expected=tuple((a*(4096-weight)+b*weight)>>12 for a,b in zip(*scaled))
            assert native(e,blend,(0,0,0),root_interp=(*scaled,weight,blend_end))==expected
        print(name,'2000 default-state root key vectors + 1000 Q12 root blend vectors, exact match')
if __name__=='__main__':main()
