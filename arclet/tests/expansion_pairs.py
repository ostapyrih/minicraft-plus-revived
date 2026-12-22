"""Actual Java LevelGen.advanceChunk, ChunkManager, level noise, all biomes and registry.
Compare semantic biome, tile, tile data, and ornate-pool events on every generated cell.
Clock is the sole deliberate rule adaptation; Structure.draw is a recording boundary here.
"""
from pathlib import Path
import tempfile,subprocess,sys
H=Path(__file__).resolve().parent
sys.path.insert(0,str(H.parent/'tools'))
from mechanics import method
from rules import J,TILES,BIOMES
PIN='65420db46b8a32fdc81182d1eb7468e959051671'
SYMBOL='minicraft.level.biome.Biomes.BiomeCollection#getClosestBiome(LevelNoise,int,int)'
def run(stats=None):
    cases=[]
    # Range covers both edges of the initial region and negative/faraway chunks.
    for seed in (0x100,-7850268815292):
        for level in (1,0,-1,-2,-3,-4):
            cases.extend((seed,cx,cy,level,-1) for cx,cy in ((-1,-1),(2,0),(2,1),(96,-42)))
    for level in (0,-1,-2,-3,1,-4):
        cases.extend((0x100,2,0,level,c) for c in (5184,1157))
    with tempfile.TemporaryDirectory() as d:
        d=Path(d);cls=d/'classes';cls.mkdir()
        rels=['gfx/Point.java','util/Simplex.java','level/noise/LevelNoise.java','level/ChunkManager.java',
              'level/biome/Biome.java','level/biome/Biomes.java']+[f'level/biome/{b}Biome.java' for b in BIOMES]
        for f in [*rels,'level/LevelGen.java']:
            assert (J/f).read_bytes()==subprocess.check_output(['git','show',PIN+':src/client/java/minicraft/'+f],cwd=H)
        files=[J/f for f in rels]
        def src(path,s):
            f=d/path;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(s);files.append(f)
        src('minicraft/level/tile/Tile.java','package minicraft.level.tile;public class Tile {public final short id; Tile(int i){id=(short)i;}}')
        src('minicraft/level/tile/Tiles.java','''package minicraft.level.tile;import java.util.*;public class Tiles{
static final List<String> names=List.of("'''+ '","'.join(TILES)+'''");
static final Tile[] tiles=new Tile[names.size()];static{for(int i=0;i<tiles.length;i++)tiles[i]=new Tile(i);}
public static Tile get(String name){return get((short)names.indexOf(name.toLowerCase(Locale.ROOT).replace(" ","")));}public static Tile get(short id){return tiles[id];}}''')
        src('minicraft/level/Structure.java','''package minicraft.level;import java.util.*;
public class Structure{public static final Structure ornateLavaPool=new Structure();static final HashSet<Long> events=new HashSet<>();
static long key(int x,int y){return ((long)x<<32)|(y&0xffffffffL);}public void draw(ChunkManager m,int x,int y){events.add(key(x,y));}}''')
        src('minicraft/level/biome/FixedClock.java','''package minicraft.level.biome;
public class FixedClock{
public static void set(long seed,int level,int x,int y,int fixed){
long c=seed^(seed>>>32);
c^=Integer.toUnsignedLong(x)*0x9e3779b97f4a7c15L;c^=Integer.toUnsignedLong(y)*0xbf58476d1ce4e5b9L;
c^=Integer.toUnsignedLong(level)*0x94d049bb133111ebL;
System.value=fixed<0?(c^(c>>>29)):fixed;}}
class System{static long value; static long nanoTime(){return value;}}''')
        src('minicraft/level/LevelGen.java','''package minicraft.level;import minicraft.level.noise.*;import minicraft.level.biome.*;
public class LevelGen{ public static final int SKY_LEVEL=1,SURFACE_LEVEL=0,IRON_LEVEL=-1,GOLD_LEVEL=-2,GEM_LEVEL=-3,DUNGEON_LEVEL=-4;
'''+method('level/LevelGen.java','static void advanceChunk(')+'}')
        src('minicraft/level/ExpansionOracle.java','''package minicraft.level;import java.util.*;import java.io.*;import minicraft.level.biome.*;
public class ExpansionOracle {
static class MapProbe extends ChunkManager{
long seed;int level,fixed;
@Override public Biome getBiome(int x,int y){FixedClock.set(seed,level,x,y,fixed);return super.getBiome(x,y);}}
public static void main(String[] args)throws Exception{
var names=List.of("'''+ '","'.join(BIOMES)+'''");Biomes.initBiomeList();
var in=new Scanner(System.in);var out=new DataOutputStream(new BufferedOutputStream(System.out));
while(in.hasNext()){
long seed=in.nextLong();int cx=in.nextInt(),cy=in.nextInt(),level=in.nextInt(),fixed=in.nextInt();
var r=new Random(seed);long ls=0;for(int z=1;z>=level;--z)ls=r.nextLong();
var m=new MapProbe();m.seed=ls;m.level=level;m.fixed=fixed;Structure.events.clear();
for(int stage=0;stage<4;++stage){
if(m.getChunkStage(cx,cy)!=stage)throw new AssertionError("stage");
if((m.getChunkNoise(cx,cy)!=null)!=(stage==1||stage==2))throw new AssertionError("noise");
LevelGen.advanceChunk(m,cx,cy,level,ls);}
if(m.getChunkStage(cx,cy)!=3)throw new AssertionError("unfinished");
for(int y=cy*64;y<cy*64+64;y++)for(int x=cx*64;x<cx*64+64;x++){
int b=names.indexOf(m.getBiome(x,y).getClass().getSimpleName().replace("Biome",""));if(b<0)throw new AssertionError();
out.writeByte(b);out.writeByte(m.getTile(x,y).id);out.writeByte(m.getData(x,y));out.writeByte(Structure.events.contains(Structure.key(x,y))?1:0);}
}out.flush();}}''')
        subprocess.run(['java','-m','jdk.compiler/com.sun.tools.javac.Main','-d',cls,*files],check=True)
        s=H.parent/'src';exe=d/'expansion'
        subprocess.run(['c++','-std=c++17','-O2','-ffp-contract=off','-I',s,s/'domain_expansion.cpp',s/'domain_initial_surface.cpp',s/'domain_level_random.cpp',H/'expansion_driver.cpp','-o',exe],check=True)
        serial=''.join(' '.join(map(str,row))+'\n' for row in cases).encode()
        java=subprocess.check_output(['java','-Xmx192m','-cp',cls,'minicraft.level.ExpansionOracle'],input=serial)
        cc=subprocess.check_output([exe],input=serial)
        assert len(java)==len(cc)==len(cases)*4096*4
        if java!=cc:
            i=next(i for i,(a,b) in enumerate(zip(java,cc)) if a!=b)
            row=i//16384;k=(i%16384)//4
            raise AssertionError((cases[row],k%64,k//64,('biome','tile','data','structure')[i%4],java[i],cc[i]))
        assert any(java[3::4]) and any(java[2::4]) and TILES.index('stairsdown') in java[1::4]
        classes=set(java[::4]); used=[BIOMES[i] for i in sorted(classes)]
        print(f'{len(cases)} actual Java advanceChunk fixtures across all six layers; {len(java)//4:,} biome/tile/data/structure-anchor tuples matched. Biomes reached: {", ".join(used)}.')
        if stats is not None:stats['closestBiome']=len(java)//4
        return len(java)//4
if __name__=='__main__':run()
