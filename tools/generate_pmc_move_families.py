from pathlib import Path
import struct, argparse
parser=argparse.ArgumentParser(description="Generate candidate move tags from extracted USA retail banks")
parser.add_argument("banks",type=Path)
parser.add_argument("output",type=Path)
args=parser.parse_args()
# Selected literal names, not substring matching. Semantic tags are candidates.
groups={
'Grapple':'CHKSLM_ CHKSLM BKBRKR_ BKBRKR BAKSLD BAKSLD_ FACLOKF FNTSPLX DDT_D DDT DTHVYDR DIAMCUT HURAA HURAA_D GORILLA HIPTOSS PWRSLAM MLTDWN MLTDWN_ BDYSLAM PWRBOMB PILDRVR SUPVERT SUPBEBE SUPHENN SUPSNAP DLEGSLA STRSLAM SHBRKR SHBRKR_ SMLPCKG SMARE SMARE_D BAKDROP BLYBLYR FACESLM GORILLB GUTKN_D GUTKN SPNEBST THRTLFT GUTTILT DDTINV DDTINV_ SLMSID SLMSID_ BULLDOG HURAC HURAC_D NEWSLAM SUPBEBA SUPGER SUPGER_ VICROLL SUPFCAR SUPHURA SUPRPLE TRNDDT TRNDDT_ TBKSM TBKSM_D APRNGRB APRNGRP GRPL2AP GRPL_1 GRPL_1_ GRPLBKA MVGRPL MVGRPL_ RGRPLBK PWRBMBR',
'Punch':'PWRPNCH QCKPNCH KIDPUN BAKFIST',
'Kick':'KIKFRNT KIKCRY RNDHOUS BAKKIKS DRPKI DRPKIKB SLDKIKO APRKIKA KIKMAJO',
'Strike':'DBLXHND HEDBUTT HEADBUT EBHEAD ARMSMSH ARMBUTS CLTHLIN CLTHRUN CLTHFL FLYNGCL CLTHRER DBLAXE DBLAXE_ FORARMR ELBODRP ELBOHED FISTDRP STMBDY STFA STFA_D KNBODY TBKLAXE TBKELB TBKHEDB TBKKN TBKSHOT FLBDYPR KNFL SHDBLKF KNCLIP KNCLIP_ SHLDRBT PUNKIKC',
'Running':'CLTHRUN RUNTURN RUN_ORP RUNBLKR',
'GroundAttack':'ELBODRP ELBOHED FISTDRP STMBDY STFA STFA_D KNBODY LEGDROP SENTONA',
'GroundGrapple':'BOSCRAB CRIPFAC LEGLOKI LEGLOKF LEGLOKC LEGLOKS LIONTAM CHNLCKB TOEHOLD ARMBARB',
'Aerial':'450SPL 450SPL_ CRKSCRW FLYNGCL FLBDYPR CLTHFL KNFL SHDBLKF MSLDRPK TBKLAXE TBKELB TBKHEDB TBKKN LGDRPLT TBKMOON TBKSPL TBKSHOT',
'Corner':'CLMBUCK CNRSTNC CNRRDST CNRREC TBKLJUM TBSITID TBKLTRI TBKSTA FTCHKTB MNKFLIP SHLDRBT PUNKIKC TRNDDT TRNDDT_ TREEWOE TBKSM TBKSM_D SUPRPLE TBKSTPN TBKLAXE TBKELB TBKHEDB TBKKN TBKMOON TBKSPL TBKSHOT',
'Climb':'CLMBUCK APRCLIM CLDNAPR',
'Rope':'ENT2ROP ENTTORO EXT2ROP EXTTORO THR2ROP THRTORO FLTHROP FALTORO RUN_ORP',
'Apron':'APRNCHK APRCLIM APRNHTD APRNGRB APRNGRP GRPL2AP APRHLDA APRJUMP APRKIKA APRKNA APRSHFL APRSTBK APRSTND APRNSPL CLDNAPR APRNHTM APRNHTR APRNHIT',
'Whip':'IRIWHIP IRSHWHP',
'Reversal':'KIKREVA KIKREVB PUNREVA PUNREVB CLTHREV BATREVD CHRREVC WEOREVA WEOREVB SIDSTPD REVLEGS GRPBAKA GRPHAMA',
'Weapon':'HITBATB CHRHITB BATSWNG BATDROP BATSHFL BATSTNC BATBACK BATFWD BATHEDA BATSTAB CHRSWNG CHRDROP CHRSHFL CHRSTNC CHRBACK CHRFWD CHRHEDA CHRSTAB HITBATF CHRHITF 2HANDUP BATUP CHRSRIN BATSRIN CHR2RIN BAT2RIN BATREVD CHRREVC',
}
# Restrict context-specific inferred types to corroborating class. The same name
# can appear with different IDs or class in different banks.
allowed={'GroundAttack':{9,10},'GroundGrapple':{9,10,14},'Aerial':{4,5,12},'Corner':{0,4,11,12,16},'Climb':{0,17},'Rope':{0,1,4},'Apron':{1,4,17},'Whip':{0},'Reversal':{5,8,14,1},'Weapon':{14,15},'Running':{0,2,5,14}}
p=args.banks; b=(p/'wrestler.pch').read_bytes();u=lambda b,o:struct.unpack_from('<H',b,o)[0]
rows={}
for file in p.glob('*.pmc'):
 a=file.read_bytes()
 if len(a)<4 or a[2]!=0 or file.stem.lower()=='fluff':continue
 count=u(a,0)
 if not 0<count<=4096 or 4+12*count>len(a):continue
 starts=sorted(set(struct.unpack_from('<I',a,4+12*i)[0] for i in range(count)))
 ends=dict(zip(starts,starts[1:]+[len(a)]))
 for i in range(u(a,0)):
  q=4+12*i;o=struct.unpack_from('<I',a,q)[0];name=a[q+4:q+12].split(b'\0')[0].decode('ascii','replace')
  if o<4+12*count or o+4>len(a):continue
  f=o+u(a,o+2);end=ends[o]
  if f<o+344 or f+6>end or end>len(a) or u(a,f+2)!=end-o:continue
  k=u(a,f)
  if k>=570:continue
  c=b[0x823c+28*k+9]
  if c==18:continue
  tags=[g for g,labels in groups.items() if name in labels.split() and (g not in allowed or c in allowed[g])]
  if 'Weapon' in tags and c==15 and file.stem.lower()!='wpn_pw': tags.remove('Weapon')
  if 'Punch' in tags or 'Kick' in tags: tags.append('Strike')
  if 'Corner' in tags and 'Strike' in tags:tags.append('CornerStrike')
  if 'Corner' in tags and 'Grapple' in tags:tags.append('CornerGrapple')
  if c==12 and name in 'TBKLAXE TBKELB TBKHEDB TBKKN TBKMOON TBKSPL TBKSHOT'.split():tags.append('TopRopeAttack')
  if c==11 and name in 'SUPRPLE SUPHURA'.split():tags.extend(['Corner','CornerGrapple','TopRopeGrapple'])
  if name in 'ENT2ROP ENTTORO EXT2ROP EXTTORO'.split() and c==0:tags.append('RingEntryExit')
  if any(t in tags for t in ('Corner','Rope','Apron')):tags.append('Environment')
  if tags:rows[(k,name.lower(),c)]=tags
# Exact label and ID/class tuples from retail, human interpreted categories.
out=['// Retail PMC label/ID/class observations; semantic tags are candidates.','// Generated from the selected label families in the retail inventory.']
for (k,n,c),tags in sorted(rows.items()):
 out.append(' { %d, "%s", %d, %s },'%(k,n,c,' | '.join('pmcTypeBit(PmcMoveType::'+t+')' for t in dict.fromkeys(tags))))
args.output.write_text('\n'.join(out)+'\n')
print(len(rows),'unique observed tuples')
