"""Check placement from the pinned Java TileItem declarations, without using the port generator."""
import re, subprocess, tempfile
from pathlib import Path
from native_build import source_args,SRC
J=SRC.parents[1]/'src/client/java/minicraft'
def key(s):return s.lower().replace(" ","")
items=re.search(r'enum Item:uint8_t\{(.*?)\}',(SRC/'generated/recipes.h').read_text())[1].split(',')[:-1]
tiles=dict(grass='grass',water='water',lava='lava',cloud='cloud',hole='hole',dirt='dirt',sand='sand',
           floorplank='woodplanks',rawobsidian='rawobsidian',obsidian='obsidian',ornateobsidian='ornateobsidian',rock='rock')
src=(J/'item/TileItem.java').read_text()
names=lambda s:set(map(key,re.findall('"([^"]+)"',s)))
solid=names(re.search(r'solidTiles = \{([^}]+)',src)[1])
wool=names((J/'item/WoolItem.java').read_text().split('new TileModel(name),')[1].split(');')[0])
cases=[]
for i,item in enumerate(items):
    name=item[1:]
    if name.endswith('wool'): allowed=wool
    else:
        row=next((x for x in src.splitlines() if 'new TileItem("' in x and key(x.split('"')[1])==name),None)
        if not row or (i<101 and name!='obsidianbrick'):continue
        allowed=solid if 'solidTiles' in row else names(row.split('), ')[-1])
    for tile,t in tiles.items():
        cases.append((item,tile,int(t in allowed)))
with tempfile.TemporaryDirectory() as d:
    p=Path(d)/'check.cpp'
    p.write_text("""#include "domain/construction.h"
#include <cstdio>
using namespace play;
int main(){
"""+''.join(f'puts(constructionTarget({i},{t})!=TILE_COUNT?"1":"0");\n' for i,t,_ in cases)+'}')
    subprocess.run(['c++','-std=c++17','-O1',*source_args(),p,'-o',p.with_suffix('')],check=True)
    actual=subprocess.check_output([p.with_suffix('')],text=True).splitlines()
    assert len(actual)==len(cases)
    diff=[(case,value) for case,value in zip(cases,actual) if case[2]!=int(value)]
    assert not diff,(len(diff),diff[:5])
    print("PASS",len(cases),"Java placement conditions")
