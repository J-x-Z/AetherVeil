# SPDX-License-Identifier: MIT
"""Assemble portable shader bodies and static UI metadata. Never executes shader text."""
from pathlib import Path
import json,sys
out=Path(sys.argv[1]);out.mkdir(exist_ok=True,parents=True)
catalog=json.loads(Path("scenes.json").read_text())
def sl(name):return (Path('gpu')/name).read_text()
used=[]
routes=[]
for i,s in enumerate(catalog):
    path=Path('gpu')/(s[0]+'.glsl')
    used.append(path.read_text())
    routes.append('else if(k=='+str(i)+') d=art_'+s[0]+'(id,h,r,f);')
body=sl('base.glsl')+'\n'+'\n'.join(used)+'\n'+sl('chime.glsl')+'\n'+sl('space.glsl').replace('/*ROUTE*/','\n    '.join(routes))
grade=sl('grade.glsl')
(out/'Lumen.metal').write_text(sl('metal.in').replace('/*BODY*/',body+grade))
three=len(catalog)
for item in json.loads(Path('classic/catalog.json').read_text()):
    catalog.append([item['id'],item['name'],item['en'],item['tag'],0,item['phase'],"#b3bacb",1,1])
assert len(set(s[0] for s in catalog))==len(catalog)
with (out/'catalog.h').open('w') as f:
    print('#pragma once\nenum { AVDefault=12, AVSpatialCount=13, AVLumenCount='+str(three)+', AVCount='+str(len(catalog))+' };',file=f)
    for i,key in [(0,'AVKey'),(1,'AVName'),(2,'AVEnglish'),(3,'AVHint'),(6,'AVAccent')]:
        print('static NSString *const '+key+'[AVCount] = {'+','.join('@'+json.dumps(s[i],ensure_ascii=False) for s in catalog)+'};',file=f)
    for i,key in [(4,'AVPoints'),(5,'AVPhase'),(7,'AVFit'),(8,'AVLight')]:
        print('static const double '+key+'[AVCount] = {'+','.join(str(s[i] if i<len(s) else 1) for s in catalog)+'};',file=f)

from portable import emit
emit(out,catalog,three,body,grade)
