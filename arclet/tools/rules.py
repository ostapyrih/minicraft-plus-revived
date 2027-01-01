"""Derive the small native terrain tables/methods and supported recipe definitions.
Only the pinned upstream grammar is accepted; generated output is reviewable and checked in.
"""
from pathlib import Path
import argparse,re,struct
from assets import ROOT,output
J=ROOT/'src/client/java/minicraft'
def body(s,decl):
    i=s.index('{',s.index(decl));level=1
    for j in range(i+1,len(s)):
        level+=(s[j]=='{')-(s[j]=='}')
        if not level:return s[i+1:j]
    raise ValueError(decl)
def clean(s):return re.sub(r'/\*[\s\S]*?\*/|//[^\n]*','',s)
def f32(n):return struct.unpack('f',struct.pack('f',n))[0]
def ident(n):return n.lower().replace(' ','')
def noise():
    s=clean((J/'util/Simplex.java').read_text())
    grad=[f32(f32(float(n[:-1]))/0.07969837668935331) for n in re.findall(r'[-\d.]+f',body(s,'float[] grad3 ='))]
    grad=(grad*50)[:1024];assert len(grad)==1024
    h='''#pragma once
#include <stdint.h>
namespace world {
struct Noise {
uint64_t seed;
static constexpr uint64_t PRIME_X=0x5205402B9270C86FULL,PRIME_Y=0x598CD327003817B5ULL,PRIME_Z=0x5BCC226E9FA0BACBULL,SEED_FLIP_3D=uint64_t(0)-0x52D547B2E96ED629ULL,HASH_MULTIPLIER=0x53A3F72DEEC546F5ULL;
inline static constexpr float table[]={GRAD};
static constexpr double ROOT3OVER3=0.577350269189626, ROTATE_3D_ORTHOGONALIZER=-0.21132486540518713;
static constexpr float RSQUARED_3D=0.6f;
static int fastRound(double x){return x<0?int(x-0.5):int(x+0.5);}
float grad(uint64_t a,uint64_t b,uint64_t c,float x,float y,float z)const{
uint64_t h=(seed^a^b^c)*HASH_MULTIPLIER;
uint64_t shift=h>>58;if(h>>63)shift|=~uint64_t(0)<<6;
unsigned i=unsigned(h^shift)&1020;return table[i]*x+table[i+1]*y+table[i+2]*z;}
'''.replace('GRAD',','.join(v.hex()+'f' for v in grad))
    for src,dst in [('private float noise3_UnrotatedBase','float noise3_UnrotatedBase(double xr,double yr,double zr)'),('public float noise3_ImproveXY','float sample(double x,double y,double z)')]:
        h+=dst+'{'+body(s,src).replace('long ','uint64_t ')+'}\n'
    return h+'};}\n'
TILES='grass dirt water rock tree sand stairsdown ironore goldore gemore lava asheddirt lapis lavastone hardrock flower cactus cloud cloudcactus infinitefall obsidian obsidianwall rawobsidian'.split()
BIOMES='Surface Desert Forest Ocean River RiverBank Rock IronCave GoldCave GemCave LavaStoneCave Sky Dungeon'.split()
PLACED='stonebrick ornatestone ornatewood stonedoor stonewall stonefence obsidianfence cactus tnt blackbed bluebed brownbed cyanbed graybed greenbed lightbluebed lightgraybed limebed magentabed orangebed pinkbed purplebed redbed yellowbed whitewool blackwool bluewool brownwool cyanwool graywool greenwool lightbluewool lightgraywool limewool magentawool orangewool pinkwool purplewool redwool yellowwool allium blueorchid cornflower dandelion hydrangea iris orangetulip oxeyedaisy peony periwinkle pinklily pinktulip poppy redtulip rose sunflower violet whitelily whitetulip'.split()
def world_types():
    h='''#pragma once
#include <stdint.h>
namespace world{
enum Tile:uint8_t{'''+','.join(TILES+['stairsup','workbench','floorplank','wallplank','door','fence','torch','opendoor','furnacestation','anvilstation','ovenstation','chesttile','ornateobsidian','obsidiandoor','openobsidiandoor','farmland','wheatcrop','loomstation','enchanterstation','whitebedtile','hole','potatocrop','woodlamp','ironlamp','goldlamp','treesapling','dyevatstation','legacyempty','openstonegate',]+[name+'tile' for name in PLACED]+['blasttile','blastcentertile','TILE_COUNT'])+'};\n'
    h+='enum Biome:uint8_t{'+','.join('B'+b for b in BIOMES)+'};\n'
    return h+'}\n'
def biomes():
    h='#pragma once\n#include "noise.h"\n#include "world_types.h"\nnamespace world{\n'
    h+='''struct Field{
Noise noise; int x,y;
double n(int scale,int layer){
static constexpr int scales[]={1,4,8,16,32,64,128,512,2048,8192};
int i=0;while(scales[i]!=scale)++i;return noise.sample(double(x)/scale,double(y)/scale,(layer+10*i)*100);}
double octave(int layer,const double *c){constexpr int scales[]={1,4,8,16,32,64,128,512,2048,8192};double v=0;for(int i=0;i<10;i++)v+=n(scales[i],layer)*c[i];return v;}
};
struct Climate{double t,h,u;};
inline Climate climate(Field& f){'''
    weather=clean((J/'level/noise/LevelNoise.java').read_text())
    for i,k in enumerate(['Temperature','Height','Humidity']):
        coef=body(weather,'public double get'+k).split('layers - ')[1].split(',',1)[1].split(');')[0]
        h+=f'static constexpr double w{i}[]={{'+coef+'};\n'
    h+='return {f.octave(9,w0),f.octave(8,w1),f.octave(7,w2)};}\n'
    h+='inline double ab(double x){return x<0?-x:x;} inline float mn(float a,float b){return a<b?a:b;}\n'
    files=[clean((J/f'level/biome/{b}Biome.java').read_text()) for b in BIOMES]
    def conv(t):
        t=t.replace('noise.getLayers()','10').replace('Math.abs','ab').replace('Math.min','mn').replace('noise.getHeight(x, y)','cl.h')
        t=re.sub(r'noise.getScale(\d+)Noise\(x, y, ',r'f.n(\1,',t).replace('noise.getTileNoise(x, y, ','f.n(1,')
        return t.replace('Math.pow(-cl.h*4, 5)','(((-cl.h*4)*(-cl.h*4))*((-cl.h*4)*(-cl.h*4))*(-cl.h*4))')
    h+='inline float weight(int b,Field &f,Climate cl){switch(b){\n'
    for b,s in zip(BIOMES,files):
        if 'float getGenerationWeight' in s: t=conv(body(s,'float getGenerationWeight'))
        else:
            p=re.search(r'super\(([^)]+)\)',s)[1].replace('f','').split(',')
            tt,hh,uu=map(float,p[:3]);rr=float(p[3]) if len(p)==4 else 1.
            t=f'float a=float(cl.t)-float({tt}),c=float(cl.h)-float({hh}),d=float(cl.u)-float({uu});return float({rr})/(a*a+c*c+d*d);'
        h+=f'case B{b}:{{{t}}}\n'
    h+='}return 0;}\nstruct TileCell{Tile t;int data;bool decor=false;};inline TileCell biomeCell(int b,Field &f,Climate cl,double roll,double second=0){switch(b){\n'
    for b,s in zip(BIOMES,files):
        t=conv(body(s,'public void generate')).replace('LevelNoise noise = map.getTileNoise(x, y);','').replace('new Random(System.nanoTime()).nextDouble()','roll')
        if b=='Dungeon':
            t=t.replace('Random r = new Random(System.nanoTime());','').replace('boolean generateDecor','bool generateDecor')
            assert t.count('r.nextDouble()')==2
            t=t.replace('r.nextDouble()','roll',1).replace('r.nextDouble()','second',1)
            t=t.replace('Structure.ornateLavaPool.draw(map, x, y);','result.decor=true;')
            t='\n'.join(line.rstrip() for line in t.split('\n'))
        t=re.sub(r'map.setTile\(x, y, Tiles.get\("([^"]+)"\), (.*?)\);',lambda m:'result={'+ident(m[1])+','+m[2]+'};',t)
        h+=f'case B{b}:{{TileCell result={{grass,0}};{t}return result;}}\n'
    h+='}return {grass,0};}\ninline Tile biomeTile(int b,Field&f,Climate c,double r){return biomeCell(b,f,c,r).t;}\n}\n'
    return h
ITEMS='wood stone coal acorn apple ironore goldore gem slime plank workbench torch plankwall wooddoor woodfence woodpickaxe woodsword woodaxe woodshovel boat rockpickaxe rocksword furnace anvil iron gold rockaxe ironpickaxe ironaxe ironsword goldpickaxe goldaxe goldsword gempickaxe gemaxe gemsword lapis rawpork cookedpork rawbeef steak leather oven chest cloudore obsidianbrick woodhoe wheatseeds wheat bread shard obsidianheart leatherarmor ironarmor goldarmor gemarmor whitewool string loom shears enchanter obsidianpoppet woodbow rockbow ironbow goldbow gembow arrow bone antidious woodfishingrod ironfishingrod goldfishingrod gemfishingrod rawfish cookedfish cloth rockshovel ironshovel goldshovel gemshovel gunpowder book goldapple whitebed dirt sand grassseeds emptybucket waterbucket lavabucket glass glassbottle potato bakedpotato greenclothes redclothes blueclothes lantern ironlantern goldlantern'.split()
# Append-only save and network IDs. Alternative recipes have independent IDs.
ITEMS+='allium awkwardpotion blackbed blackclothes blackdye blackwool bluebed bluedye blueorchid bluewool brownbed browndye brownwool cactus cornflower cyanbed cyanclothes cyandye cyanwool dandelion dyevat energypotion escapepotion gemclaymore gemhoe goldclaymore goldhoe graybed graydye graywool greenbed greendye greenwool hastepotion healthpotion hydrangea iris ironclaymore ironhoe lavapotion lightbluebed lightbluedye lightbluewool lightgraybed lightgraydye lightgraywool lightpotion limebed limedye limewool magentabed magentadye magentawool obsidiandoor obsidianfence obsidianwall orangebed orangeclothes orangedye orangetulip orangewool ornateobsidian ornatestone ornatewood oxeyedaisy peony periwinkle pinkbed pinkdye pinklily pinktulip pinkwool poppy purplebed purpleclothes purpledye purplewool rawobsidian redbed reddye redtulip redwool regclothes regenpotion rockhoe rose scale snakearmor speedpotion stonebrick stonedoor stonefence stonewall sunflower swimpotion tnt totemofair violet wateringcan whitedye whitelily whitetulip yellowbed yellowclothes yellowdye yellowwool'.split()
def recipes():
    src=clean((J/'item/Recipes.java').read_text())
    rows=[];seen={}
    for shelf,token in re.findall(r'(\w+)Recipes\.add\(new Recipe\(([^;]+)\)\);',src):
        if shelf not in ('craft','workbench','anvil','furnace','oven','loom','enchant','dyeVat'):continue
        parsed=[(ident(k),int(q)) for k,q in re.findall(r'"([^"_]+)_(\d+)"',token)]
        assert parsed and all(k in ITEMS for k,q in parsed),token
        output=parsed[0][0]
        seen[output]=seen.get(output,0)+1
        key=output if seen[output]==1 else output+'#'+str(seen[output])
        needs=parsed[1:];assert 0<len(needs)<=4
        needs += [('wood',0)]*(4-len(needs))
        rows.append((key,'{I%s,%d,I%s,%d,I%s,%d,%s,I%s,%d,I%s,%d}'%(parsed[0]+needs[0]+needs[1]+(str({'craft':0,'workbench':1,'furnace':2,'anvil':3,'oven':4,'loom':5,'enchant':6,'dyeVat':7}[shelf]),)+needs[2]+needs[3])))
    ids=(Path(__file__).with_name('recipe_ids.txt')).read_text().split()
    if {k for k,_ in rows}!=set(ids) or len(ids)!=len(set(ids)):raise ValueError("append new supported recipe IDs explicitly")
    rows=[dict(rows)[key] for key in ids]
    h='enum Item:uint8_t{'+','.join('I'+k for k in ITEMS)+',ITEM_COUNT};\n'
    h+='struct Recipe{Item out;uint8_t qty;Item a;uint8_t qa;Item b;uint8_t qb;uint8_t station; Item c;uint8_t qc; Item d;uint8_t qd;};\n'
    h+='inline constexpr Recipe recipes[]={'+',\n'.join(rows)+'};\n'
    h+='inline constexpr const char* names[]={'+','.join('"'+s+'"' for s in ITEMS)+'};\n'
    return '#pragma once\n#include <stdint.h>\nnamespace play{\n'+h+'}\n'
def dungeon_structures():
    source=(J/'level/Structure.java').read_text();rows=[]
    for key,n in [('dungeonGate',5),('dungeonLock',5),('dungeonBossRoom',9),('ornateLavaPool',7)]:
        block=source.split(key+'.setData("',1)[1].split(');',1)[0]
        data=re.findall(r'"([WODL]+)(?:\\n)?"',block)
        assert len(data)==n and all(len(row)==n for row in data),(key,data)
        rows.append('inline constexpr char '+key+'Tiles[]="'+''.join(data)+'";')
    return '#pragma once\nnamespace world {\n'+'\n'.join(rows)+'\n}\n'
def spark_vectors():
    # Upstream AirWizard.tick uses sin/cos with alternating angles. Generate signed fixed-point
    # velocities so WASM and both native targets agree without a libm dependency.
    import math
    tiers=[]
    for tier in range(3):
        vec=[]
        for t in range(121):
            a=t*0.25*(t%2*2-1); k=(0.7+tier*0.2)*16
            vec.append('{%d,%d}'%(round(math.cos(a)*k),round(math.sin(a)*k)))
        tiers.append('{'+','.join(vec)+'}')
    return '#pragma once\n#include <stdint.h>\nnamespace play { struct Velocity {int8_t x,y;}; inline constexpr Velocity sparkVector[3][121]={'+','.join(tiers)+'}; }\n'
def knight_vectors():
    import math
    entries=','.join('{%d,%d}'%(round(16*math.cos(math.radians(i))),round(16*math.sin(math.radians(i)))) for i in range(360))
    return '#pragma once\n#include <stdint.h>\nnamespace play { struct KnightVelocity{int8_t x,y;}; inline constexpr KnightVelocity knightVector[]={'+entries+'}; }\n'
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--check',action='store_true');a=p.parse_args()
    for name,fn in [('knight_vectors',knight_vectors),('noise',noise),('world_types',world_types),('biomes',biomes),('recipes',recipes),('spark_vectors',spark_vectors),('dungeon_structures',dungeon_structures)]:
        output(ROOT/'arclet/src/generated'/f'{name}.h','// Generated from pinned Minicraft+ Java sources; see tools/rules.py.\n'+fn(),a.check)
