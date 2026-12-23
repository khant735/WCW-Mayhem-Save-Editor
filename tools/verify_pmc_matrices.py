"""Read-only bounded cross-revision MIPS/GTE matrix and interpolation audit.
Requires user-supplied executables; prints counts, never distributes tables.
"""
import sys,struct,math,random
from pathlib import Path
from verify_prototype_pmc import read_exe,at,signed
def native(exe,entry,angles,mat=None,interp=None):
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

    def load(a,n):return int.from_bytes(exe[a-0x80010000:a-0x80010000+n] if a>=0x80010000 else mem[a:a+n],'little')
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
        elif op in (33,35,37):reg[rt]=signed(load((a+si)&0xffffffff,2),16) if op==33 else load((a+si)&0xffffffff,2 if op==37 else 4)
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
        if interp is not None and pc==end:return struct.unpack_from("<3h",mem,out)
        if pc==0xffffffff:return struct.unpack_from('<9h',mem,32)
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
        print(name,'4096 sin/cos entries; 1000 local and 1000 root matrices; 1000 interpolation vectors, exact match')
if __name__=='__main__':main()
