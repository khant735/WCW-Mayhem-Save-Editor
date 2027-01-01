from v7 import *
import csv,hashlib
ACTOR=0x800F99A8
# Derived from signed retail LUI/addiu, not an unsigned low-half OR.
assert word(0x80016E64)==0x3C038010 and word(0x80016E68)==0x246399A8
assert ((word(0x80016E64)&65535)<<16)+sx(word(0x80016E68)&65535)==ACTOR
def auditmap(f,col):
 return {int(r['Address'],16):int(r[col],16) for r in csv.DictReader(open(f))}
def words(h):
 p={}
 for a,v in h.items():
  sh=(a&2)*8;p[a&~3]=(p.get(a&~3,word(a&~3))&~(65535<<sh))|v<<sh
 return p
old=auditmap('complete.csv','Diagnostic')
v6=auditmap('v6.csv','V6')
CAM=words(v6)
# two exact erroneous unsigned address constants in V6
assert CAM[0x8006CDF0]==0x3C0A8010 and CAM[0x8006CE44]==0x3C0A8010
CAM[0x8006CDF0]=0x3C0A800F;CAM[0x8006CE44]=0x3C0A800F
# replace wide V6 preset allowlist with P2/P42 (observed) and normal-play/transition checks.
a=A(0x8006CD6C);i=a.i
# t2=800A0000, t3=preset (loaded in incoming branch delay slot)
i(9,'t4','z',2);a.b(4,'t3','t4','mode');i(9,'t4','z',42)
a.b(5,'t3','t4','no');a.nop()
a.label('mode');i(36,'t3','t2',0xc460);i(35,'t4','t2',0x9df0)
a.b(5,'t3','z','no');a.nop()
i(12,'t4','t4',3);a.b(5,'t4','z','no');a.nop()
a.j(0x8006CDD4);a.nop()
a.label('no');a.j(0x8006CE8C);a.nop()
CAM.update(a.out(0x8006CDD4))
# V7 HUD replacement: corrected actor root low signed LUI, new fifth row from actual camera native bone targets.
HUD=dict(HP)
assert HUD[0x8005C084]==0x3C0A8011
HUD[0x8005C084]=0x3C0A8010
HELP=0x80059BC0;FMT=0x80059C78
HUD[0x8005C0B4]=0x08000000|((HELP>>2)&0x3ffffff)
# helper entered with V7 private 128-byte stack; native call args at 58/5c/60, save first X/Z in 64/68.
a=A(HELP);i=a.i;r=a.r
# avoid native function dereference if render pointer missing
a.ptr('t2',0x8009C3D0);i(35,'t0','t2',0);i(35,'t1','t2',4);a.nop()
a.b(4,'t0','z','skip');a.nop();a.b(4,'t1','z','skip');a.nop()
for n in (0,1):
 i(9,'a0','z',n);i(9,'a1','sp',0x58);i(9,'a2','sp',0x5c);a.j(0x80016DCC,True);i(9,'a3','sp',0x60)
 if n==0:
  i(35,'t0','sp',0x58);i(35,'t1','sp',0x60);i(43,'t0','sp',0x64);i(43,'t1','sp',0x68)
i(35,'a2','sp',0x64);i(35,'a3','sp',0x68);i(35,'t0','sp',0x58);i(35,'t1','sp',0x60)
r(3,'a2','z','a2',9);r(3,'a3','z','a3',9);r(3,'t0','z','t0',9);r(3,'t1','z','t1',9)
i(43,'t0','sp',0x10);i(43,'t1','sp',0x14);a.ptr('a1',FMT);a.j(DRAW,True);a.nop()
a.label('skip');i(35,'ra','sp',0x70);a.nop();r(8,'z','ra','z');a.nop()
HUD.update(a.out(FMT));data=b'T1 %d %d T2 %d %d\0';data=data.ljust((len(data)+3)//4*4,b'\0')
HUD.update({FMT+k:struct.unpack_from('<I',data,k)[0] for k in range(0,len(data),4)})
assert FMT+len(data)<=0x80059C98
# only intentional differences intersect existing HUD, otherwise none
hud=half(HUD);cam=half(CAM)
assert set(cam)&set(old)==set()
assert set(cam)&set(hud)==set()
assert {a for a,v in hud.items() if a in old and v!=old[a]}=={0x8005C084,0x8005C0B4,0x8005C0B6}
# camera code is an intentional replacement of DISABLED V6, no V5 code loaded.
assert set(cam)==set(v6)
for a in cam:
 assert a< OBASE
def main():
 for name,patch in [('HUD',HUD),('Camera',CAM)]:
  if name=='HUD':
   write('GS_WW3_V8_'+name+'.txt',patch)
   write('GS_Restore_WW3_V8_'+name+'.txt',patch,True)
  else:
   hooks={a+i for a in (0x80017E54,0x80017EF4,0x80018A18,0x80018C5C) for i in (0,2)}
   for restore in (False,True):
    name2='GS_'+('Restore_' if restore else '')+'WW3_V8_Camera.txt'
    h=half(patch)
    Path(name2).write_text(''.join(f'{a:08X} {(word(a&~3)>>(8*(a&2))&65535 if restore else h[a]):04X}\n' for a in sorted(h,key=lambda a:((a in hooks)!=restore,a))))
 with open('Address_Audit.csv','w') as f:
  w=csv.writer(f);w.writerow(['Module','Address','Retail','V8','V7 baseline'])
  for name,h in [('HUD',hud),('Camera',cam)]:
   for a,v in sorted(h.items()):
    retail=word(a&~3)>>(8*(a&2))&65535
    w.writerow([name,f'{a:08X}',f'{retail:04X}',f'{v:04X}',f'{old.get(a,retail):04X}'])
 print('HUD',len(hud),'Camera',len(cam),'new target row',len(set(hud)-set(old)), 'V7 changes',[(hex(a),hex(v)) for a,v in hud.items() if a in old and old[a]!=v])
if __name__=='__main__':main()
