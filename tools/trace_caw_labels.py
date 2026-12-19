import json,sys,collections,re
from pathlib import Path
from mayhem_caw_tables import *
from trace_caw_local import Trace
if len(sys.argv)!=3: raise SystemExit('Usage: trace_caw_labels.py SLUS_009.63 FLUFF.OVR')
exe=Path(sys.argv[1]).read_bytes(); overlay=Path(sys.argv[2]).read_bytes()
if hashlib.sha256(exe).hexdigest()!=SLUS_SHA or hashlib.sha256(overlay).hexdigest()!=FLUFF_SHA: raise SystemExit('Unsupported executable revision')
m=exe_image(exe);f=Image(overlay,FLUFF_BASE);groups=inspect_groups(m); menus=inspect_menus(f)
# Names of parameter categories from exact values and the dispatcher groups;
# the textual category descriptors here are explanatory labels, not game UI captions.
cat={5:'Head',6:'Hair style',7:'Hair colour',8:'Facial hair',9:'Mask',10:'Sunglasses',11:'Piercing',12:'Head tattoo',13:'Headwear',14:'Upper clothing',15:'Chest logo',16:'Tie',17:'Jacket/vest',18:'Neck accessory',19:'Chest piercing',20:'Chest tattoo',21:'Back tattoo',22:'Left arm tattoo',23:'Right arm tattoo',24:'Arm band',25:'Arm pad',26:'Wristwear',27:'Gloves',28:'Arm cuff',29:'Leg skin',30:'Lower clothing',31:'Belt',32:'Lower logo',33:'Lower pattern',34:'Left leg tattoo',35:'Right leg tattoo',36:'Left knee pad',37:'Right knee pad',38:'Arm clothing',39:'Footwear',56:'Clothing tears',58:'Clothing side'}
# Group-layer label relationships go through exact dispatch and resolver.
rows=[]; errors=[];presets=[]
for i in range(13):
 t=Trace(m,f);t.call(0x8003C6B0,3,i);active=[]
 for (g,l),v in t.layers(groups).items():
  if not v:continue
  key=t.resolve(g,l)
  if key and re.match(r'^[a-zA-Z]{2}',key):active.append({'group':g,'layer':l,'selector':v,'key':key,'archive':ARCHIVES[g]})
 presets.append({'preset':i,'name':menus[3]['labels'][i]['name'],'skin_package':t.r(0x8009ea49,1)+1,'active_keys':active})
for skin in range(7):
 t=Trace(m,f);t.call(0x8003C6B0,3,0);t.call(0x8003C6B0,4,skin);base=bytes(t.mem); baseline=t.layers(groups)
 for param in list(range(5,40))+[56,58]:
  if param==5:
   p=m.u32(0x8008cec8+min(skin, 6)*4);labels=[]
   for n in range(26):
    q=m.u32(p+8*n)
    if not q:break
    name=m.cstring(q)
    if not name:break
    labels.append({'index':n,'name':name})
  else:labels=menus[param]['labels']
  for item in labels:
   n=item['index'];name=item['name'];t.mem[:]=base;t.events=[]
   try:
    t.call(0x8003C6B0,param,n)
    active=t.layers(groups)
    # Actual positive final selectors touched by the setter; ignore empty
    # and numeric pseudo-keys, which are not texture identifiers.
    for g,l in sorted({(g,l) for g,l,v in t.events}):
     if (g,l) not in active:raise ValueError(f'bad layer {g},{l}')
     v=active[g,l]
     if not v:continue
     key=t.resolve(g,l)
     if not key or not re.match(r'^[a-zA-Z]{2}',key):continue
     rows.append({'skin_context':skin,'parameter':param,'choice':n,'label':name,'category':cat.get(param,''),'group':g,'layer':l,'selector':v,'archive':ARCHIVES[g],'key':key,'unchanged_from_baseline':v==baseline[g,l]})
   except (ValueError,IndexError) as e:errors.append((skin,param,n,name,str(e)))
 # Hair colour depends on the selected hair geometry. Trace every non-bald
 # style and colour together, preserving the composite name.
 for hair in menus[6]['labels'][1:]:
  for color in menus[7]['labels'][1:]:
   t.mem[:]=base;t.events=[]
   try:
    t.call(0x8003C6B0,6,hair['index']);t.events=[]
    t.call(0x8003C6B0,7,color['index']);active=t.layers(groups)
    for g,l in sorted({(g,l) for g,l,v in t.events}):
     v=active[g,l]
     if not v:continue
     key=t.resolve(g,l)
     if not key or not re.match(r'^[a-zA-Z]{2}',key):continue
     rows.append({'skin_context':skin,'parameter':7,'choice':color['index'],'hair_style':hair['index'],'label':hair['name'].strip()+' / '+color['name'],'category':'Hair style and colour','group':g,'layer':l,'selector':v,'archive':ARCHIVES[g],'key':key,'unchanged_from_baseline':v==baseline[g,l]})
   except (ValueError,IndexError) as e:errors.append((skin,7,color['index'],hair['name'],str(e)))
 print('finished context',skin,'rows',len(rows),'errors',len(errors),file=sys.stderr)
result={'preset_traces':presets,'menu_texture_refs':rows,'trace_errors':errors}
json.dump(result,sys.stdout,indent=2)
