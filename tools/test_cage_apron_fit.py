"""Execute apron-fit MIPS with branch/load delays and unsigned HI/LO math."""
import random
import struct
import unittest
from build_cage_apron_fit import code, CAVE
from test_cage_scale_probe import CPU, model, MASK


class FitCPU(CPU):
    def __init__(self, data, mid=175, null=False):
        super().__init__(150, data, mid, null)
        self.mem.update({CAVE+i: x for i,x in enumerate(code())})
        self.hi = self.lo = 0
        self.hilo_cooldown = 0

    def step(self):
        word = self.read(self.pc,4) if self.pc != 0x8004BDC0 else 0
        op, fn = word>>26, word&63
        if op or fn not in (18,25,27):
            super().step()
            self.hilo_cooldown=max(0,self.hilo_cooldown-1)
            return
        rs,rt,rd = (word>>21)&31,(word>>16)&31,(word>>11)&31
        x,y = self.reg[rs], self.reg[rt]
        if fn in (25,27):
            assert self.hilo_cooldown == 0, "MFLO hazard"
            if fn == 25:
                self.lo, self.hi = x*y&MASK, x*y>>32
            else:
                assert y != 0
                self.lo,self.hi = divmod(x,y)
        if self.load and self.load[0]:
            self.reg[self.load[0]]=self.load[1]&MASK
        self.load=None
        if fn == 18:
            if rd:self.reg[rd]=self.lo
            self.hilo_cooldown=2
        self.pc=self.target if self.target is not None else self.pc+4
        self.target=None

    def run(self):
        for _ in range(20000):
            if self.pc==self.exit:break
            self.step()
        else:raise AssertionError("timeout")
        assert self.calls==1 and self.reg[29]==self.sp and self.reg[31]==self.exit
        assert self.reg[2]==(0 if self.null else self.model)
        assert all(self.reg[i]==0x12340000+i for i in range(16,24))
        return bytes(self.mem[self.model+i] for i in range(len(self.model_data)))


def make_model(points):
    data=bytearray(model([p[1] for p in points]))
    for j,p in enumerate(points):struct.pack_into("<hhh",data,60+j*8,*p)
    return bytes(data)


class Test(unittest.TestCase):
    def test_fit(self):
        rng=random.Random(175)
        for origin in ((-1500,394,-1900),(-120,0,200),(500,-100,-600),(32000,-20000,-32000)):
            ranges=(700,700,700) if origin[0]==32000 else (2573,1131,3017)
            points=[origin,tuple(a+b for a,b in zip(origin,ranges))]
            points += [tuple(a+rng.randint(0,b) for a,b in zip(origin,ranges)) for _ in range(118)]
            rng.shuffle(points)
            raw=make_model(points); expected=bytearray(raw)
            for j,(x,y,z) in enumerate(points):
                struct.pack_into("<hhh",expected,60+j*8,
                                 -950+(x-origin[0])*1899//ranges[0],
                                 394+y-origin[1],
                                 -949+(z-origin[2])*1897//ranges[2])
            cpu=FitCPU(raw)
            self.assertEqual(cpu.run(),expected)
            writes=[(a-cpu.model,n) for a,n in cpu.writes if cpu.model<=a<cpu.model+len(raw)]
            self.assertEqual(sorted(writes),sorted((60+j*8+k,2) for j in range(120) for k in (0,2,4)))

    def test_rejection(self):
        valid=make_model([(-1300+j,394+j,1300-j) for j in range(120)])
        cases=[(valid,174,False),(valid,175,True)]
        for off,val in ((0,0),(4,0),(36,121),(40,61),(40,0xfffffff0),(8,64),(12,1019)):
            bad=bytearray(valid);struct.pack_into("<I",bad,off,val);cases.append((bytes(bad),175,False))
        for axis in range(3):
            for limits in [(25,25),(-32000,32000)]:
                points=[[-1300+j,394+j,1300-j] for j in range(120)]
                for j,p in enumerate(points):p[axis]=limits[j%2]
                cases.append((make_model(points),175,False))
        for data,mid,null in cases:
            cpu=FitCPU(data,mid,null)
            self.assertEqual(cpu.run(),data)
            self.assertFalse(any(cpu.model<=a<cpu.model+len(data) for a,n in cpu.writes))

    def test_already_fitted(self):
        points=[(-950,394,-949),(949,1000,948)]+[(i-60,394+i,i-80) for i in range(118)]
        data=make_model(points)
        self.assertEqual(FitCPU(data).run(),data)


if __name__=="__main__":unittest.main()
