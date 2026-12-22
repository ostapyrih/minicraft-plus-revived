"""Public command: python arclet/tests/initial_surface_pairs.py. No network, display or SDK.
Compare every resulting tile+data across four adjacent chunks written in upstream order.
Uses actual pinned Simplex, Point, ChunkManager, LevelGen constructor + generateTopChunk.
Only unused desktop types, settings and tile registry are replaced by small boundaries.
"""
from pathlib import Path
import tempfile,subprocess,sys
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent/'tools'))
from mechanics import method
from generation_oracle import pool_oracle
from rules import J
PIN='65420db46b8a32fdc81182d1eb7468e959051671'
REL='level/LevelGen.java'
UP='src/client/java/minicraft/'
TILE_NAMES={'Grass':0,'Water':2,'Rock':3,'Sand':5,'Tree':4,'Cactus':16,'Stairs Down':6,'Flower':15,'Lava':10,'Dirt':1,'Iron Ore':7,'Gold Ore':8,'Gem Ore':9,'Lapis':12,'Infinite Fall':19,'Cloud':17,'Cloud Cactus':18,'Obsidian Wall':21,'Obsidian':20,'Raw Obsidian':22,'Obsidian Door':36,'Ornate Obsidian':35}
SYMBOL='minicraft.level.LevelGen#generateTopChunk(ChunkManager,int,int)'
SKY='minicraft.level.LevelGen#generateSkyChunk(ChunkManager,int,int)'
DUNGEON='minicraft.level.LevelGen#generateDungeonChunk(ChunkManager,int,int)'
CAVES='minicraft.level.LevelGen#generateUndergroundChunk(ChunkManager,int,int,int)'
def build_pinned_oracle(d):
    d=Path(d);cls=d/'classes';cls.mkdir()
    rels=[REL,'util/Simplex.java','gfx/Point.java','level/ChunkManager.java']
    for f in rels:
        assert (J/f).read_bytes()==subprocess.check_output(['git','show',PIN+':'+UP+f],cwd=HERE)
    files=[J/f for f in rels[1:]]
    def source(p,text):
        p=d/p;p.parent.mkdir(parents=True,exist_ok=True);p.write_text(text);files.append(p)
    source('minicraft/level/biome/Biome.java','package minicraft.level.biome; public class Biome{}')
    source('minicraft/level/noise/LevelNoise.java','package minicraft.level.noise; public class LevelNoise{}')
    source('minicraft/level/tile/Tile.java','package minicraft.level.tile; public class Tile{public final short id;Tile(int n){id=(short)n;}}')
    reg=''.join('add("%s",%d);'%(s,i) for s,i in TILE_NAMES.items())
    source('minicraft/level/tile/Tiles.java','''package minicraft.level.tile;import java.util.*;
public class Tiles{static Map<String,Tile> names=new HashMap<>();static Tile[] ids=new Tile[64];
static void add(String s,int n){ids[n]=new Tile(n);names.put(s.toLowerCase(Locale.ROOT),ids[n]);}
static{'''+reg+'''}public static Tile get(String s){return names.get(s.toLowerCase(Locale.ROOT));}public static Tile get(short i){return ids[i];}}''')
    pool_oracle(source)
    sky=method(REL,'private static void generateSkyChunk(')
    dungeon=method(REL,'private static void generateDungeonChunk(')
    top=method(REL,'private static void generateTopChunk(')
    caves=method(REL,'private static void generateUndergroundChunk(')
    ctor=method(REL,'public LevelGen(int xOffset, int yOffset, int w, int h, int featureSize, int layer)')
    store=method(REL,'private void setSample(')
    source('minicraft/level/LevelGen.java','''package minicraft.level;import java.util.*;
import minicraft.level.tile.*;import minicraft.gfx.Point;import minicraft.util.Simplex;
public class LevelGen {
static final Random random=new Random(); static final Simplex noise=new Simplex(0); static long worldSeed;
static final int stairRadius=15,NOISE_LAYER_DIFF=100; final int w,h; double[] values;
static class Settings{static String type,theme;static Object get(String s){return s.equals("Type")?type:theme;}}
'''+ctor+store+top+caves+sky+dungeon+'''
public static void main(String[] args)throws Exception{
boolean cave=args.length>0&&args[0].equals("caves"),ends=args.length>0&&args[0].equals("ends");Structure.resolve=true;
var in=new Scanner(System.in);var out=new java.io.DataOutputStream(new java.io.BufferedOutputStream(System.out));
String[] types={"island","box","mountain","irregular"},themes={"normal","forest","desert","plain","hell"};
while(in.hasNext()){
long s=in.nextLong();int ox=in.nextInt(),oy=in.nextInt();
int type=in.nextInt(),theme=in.nextInt();
if(!cave&&!ends){Settings.type="minicraft.settings.type."+types[type]; Settings.theme="minicraft.settings.theme."+themes[theme];}
var levels=new Random(s);
for(int layer=1;layer>=-4;--layer){long ls=levels.nextLong();if(!cave&&!ends)out.writeLong(ls);if(layer==(ends?-3:cave?type:0))worldSeed=ls;}
ChunkManager map=new ChunkManager();
if(ends){
// Reset a fresh-process fixture; do not smuggle in the anticipated cursor from native.
noise.setSeed(0);random.setSeed(0);
if(type==-4){ChunkManager gem=new ChunkManager();for(int x=ox;x<ox+2;x++)for(int y=oy;y<oy+2;y++)generateUndergroundChunk(gem,x,y,3);}
}
for(int x=ox;x<ox+2;x++)for(int y=oy;y<oy+2;y++){if(ends&&type==1)generateSkyChunk(map,x,y);else if(ends&&type==-4)generateDungeonChunk(map,x,y);else if(cave)generateUndergroundChunk(map,x,y,-type);else generateTopChunk(map,x,y);}
for(int y=64*oy;y<64*oy+128;y++)for(int x=64*ox;x<64*ox+128;x++){out.writeByte(map.getTile(x,y).id);out.writeByte(map.getData(x,y));}
}out.flush();}}''')
    subprocess.run(['java','-m','jdk.compiler/com.sun.tools.javac.Main','-d',cls,*files],check=True)
    return cls
def run(stats=None):
    corpus=[(987654321,0,0,t,h) for t in range(4) for h in range(5)]
    corpus+= [(s,x,y,0,0) for s,x,y in [(0,0,0),(1,0,0),(-1,-1,-1),(0x7fffffffffffffff,-2,3),(-0x8000000000000000,1,-2),(0x100,0,0)]]
    with tempfile.TemporaryDirectory() as d:
        d=Path(d);cls=build_pinned_oracle(d)
        src=HERE.parent/'src';exe=d/'native'
        subprocess.run(['c++','-std=c++17','-Wall','-Wextra','-O2','-ffp-contract=off','-I',src,src/'domain_initial_surface.cpp',src/'domain_level_random.cpp',HERE/'initial_surface_driver.cpp','-o',exe],check=True)
        args=''.join(' '.join(map(str,row))+'\n' for row in corpus).encode()
        gold=subprocess.check_output(['java','-cp',cls,'minicraft.level.LevelGen'],input=args)
        native=subprocess.check_output([exe],input=args)
        rowlen=48+128*128*2
        if not (len(gold)==len(native)==rowlen*len(corpus)):raise AssertionError((len(gold),len(native)))
        for i,(a,b) in enumerate(zip(gold,native)):
            if a!=b:
                row=i//rowlen;j=i%rowlen;k=(j-48)//2
                raise AssertionError((corpus[row],('layer seed byte',j) if j<48 else ('x,y',k%128,k//128,'data' if j%2 else 'tile'),a,b))
        print(f'{len(corpus)} four-chunk worlds; {len(corpus)*128*128:,} tile/data pairs and {len(corpus)*6} layer seeds match Java. Includes negative coordinates, joins and all 20 supported surface settings.')
        caveCases=[(s,x,y,level,0) for s,x,y in [(0,0,0),(1,0,0),(-1,-1,-1),(987654321,0,0),(0x7fffffffffffffff,-2,3),(-0x8000000000000000,1,-2),(0x100,0,0)] for level in (-1,-2,-3)]
        exe2=d/'caves'
        subprocess.run(['c++','-std=c++17','-Wall','-Wextra','-O2','-ffp-contract=off','-I',src,src/'domain_initial_surface.cpp',src/'domain_initial_caves.cpp',src/'domain_level_random.cpp',HERE/'initial_caves_driver.cpp','-o',exe2],check=True)
        args=''.join(' '.join(map(str,row))+'\n' for row in caveCases).encode()
        caveJava=subprocess.check_output(['java','-cp',cls,'minicraft.level.LevelGen','caves'],input=args)
        caveNative=subprocess.check_output([exe2],input=args)
        assert len(caveJava)==len(caveNative)==len(caveCases)*128*128*2
        if caveJava!=caveNative:
            i=next(i for i,(a,b) in enumerate(zip(caveJava,caveNative)) if a!=b);k=(i//2)%16384
            raise AssertionError((caveCases[i//32768],k%128,k//128,caveJava[i],caveNative[i]))
        for i,row in enumerate(caveCases):
            ids=set(caveJava[i*32768:(i+1)*32768:2]);level=row[3]
            assert (8+(-level-2)) in ids and 12 in ids and (6 not in ids or level!= -3),(row,ids)
        print(f'{len(caveCases)} four-chunk caves: {len(caveJava)//2:,} actual Java underground tile/data pairs (Iron, Gold, Gem).')
        endCases=[(s,x,y,level,0) for s,x,y in [(0,0,0),(1,0,0),(-1,-1,-1),(987654321,0,0),(0x7fffffffffffffff,-2,3),(-0x8000000000000000,1,-2),(0x100,0,0)] for level in (1,-4)]
        exe3=d/'ends'
        subprocess.run(['c++','-std=c++17','-Wall','-Wextra','-O2','-ffp-contract=off','-DTEST_EXTREME','-I',src,src/'domain_initial_surface.cpp',src/'domain_initial_extremes.cpp',src/'domain_level_random.cpp',HERE/'initial_caves_driver.cpp','-o',exe3],check=True)
        args=''.join(' '.join(map(str,row))+'\n' for row in endCases).encode()
        endJava=subprocess.check_output(['java','-cp',cls,'minicraft.level.LevelGen','ends'],input=args)
        endNative=subprocess.check_output([exe3],input=args)
        assert len(endJava)==len(endNative)==len(endCases)*128*128*2
        if endJava!=endNative:
            i=next(i for i,(a,b) in enumerate(zip(endJava,endNative)) if a!=b);k=(i//2)%16384
            raise AssertionError((endCases[i//32768],k%128,k//128,endJava[i],endNative[i]))
        skies=[endJava[i*32768:(i+1)*32768] for i,(s,x,y,l,c) in enumerate(endCases) if x==0 and y==0 and l==1]
        dungeons=[endJava[i*32768:(i+1)*32768] for i,(s,x,y,l,c) in enumerate(endCases) if x==0 and y==0 and l==-4]
        assert len(set(skies))==1 and len(set(dungeons))==len(dungeons)
        assert {6,17,18,19}==set(skies[0][::2]) and {1,10,20,21,22}.issubset(set(dungeons[0][::2]))
        print(f'{len(endCases)} fresh-process Sky/Dungeon regions; {len(endJava)//2:,} actual Java tile/data pairs (Dungeon follows real Gem generator; cold Sky is seed-independent).')
        if stats is not None:
            stats['initialSurface']=len(corpus)*4;stats['initialCaves']=len(caveCases)*4
            stats['initialSky']=sum(c[3]==1 for c in endCases)*4;stats['initialDungeon']=sum(c[3]==-4 for c in endCases)*4
        return (len(corpus)+len(caveCases)+len(endCases))*4
if __name__=='__main__':run()
