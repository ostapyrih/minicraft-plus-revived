"""Initial natural staircase landing geometry vs the actual unfinished-stairs branch of Level.loadChunk.
Record the complete resulting local tile map; do NOT count this as the complete Level.loadChunk method.
"""
from pathlib import Path
import tempfile,subprocess,sys
H=Path(__file__).resolve().parent
sys.path.insert(0,str(H.parent/'tools'))
from mechanics import method
from rules import J
def run():
    areas=[]
    for z in (0,-1,-2,-3,-4):
        for cx,cy in [(-3,4),(2,-2)]:
            x,y=cx*64,cy*64
            # Includes seam, overlapping side walls (but not colliding centers), corners, different child stairs.
            pts=[(x+2,y+2),(x+34,y+33),(x+63,y+63),(x+66,y+63),(x+80,y+78),(x+127,y+123)]
            child=[(pts[0][0]+1,pts[0][1],6),(x+34,y+33,6),(x+81,y+78,23),(x+98,y+78,10)]
            areas.append((z,cx,cy,pts,child))
    with tempfile.TemporaryDirectory() as d:
        d=Path(d);java=d/'LandingOracle.java'
        load=method('level/Level.java','public void loadChunk(int x, int y)')
        a=method('level/Level.java','public void setAreaTiles(int xt, int yt, int r, Tile tile, int data)')
        b=method('level/Level.java','public void setAreaTiles(int xt, int yt, int r, Tile tile, int data, boolean overwriteStairs)')
        st='level/Structure.java';source=(J/st).read_text()
        decl=source[source.index('dungeonGate.setData('):];decl=decl[:decl.index(');')+2]
        java.write_text('''import java.util.*;import java.io.*;public class LandingOracle{
static long key(int x,int y){return ((long)x<<32)|(y&0xffffffffL);}
static class Tile{final String name;final int id;Tile(String n,int i){name=n;id=i;}}
static class Tiles{static final Map<String,Tile> names=new HashMap<>();static final Tile[] by=new Tile[64];
static void add(String n,int i){Tile t=new Tile(n,i);names.put(n,t);by[i]=t;}
static{add("Rock",3);add("dirt",1);add("Hard Rock",14);add("Stairs Up",23);add("Stairs Down",6);
add("Lava",10);add("Obsidian Wall",21);add("Obsidian",20);add("Obsidian Door",36);} static Tile get(String n){return names.get(n);}}
static class Logging{static final Logging WORLD=new Logging();void trace(String x){}}
static class ChunkManager{static final int CHUNK_SIZE=64,CHUNK_STAGE_UNFINISHED_STAIRS=3,CHUNK_STAGE_DONE=4;
Map<Long,Integer>states=new HashMap<>();int getChunkStage(int x,int y){return states.getOrDefault(key(x,y),3);}
void setChunkStage(int x,int y,int stage){states.put(key(x,y),stage);}}
static class LevelGen{static void advanceChunk(ChunkManager m,int x,int y,int d,long seed){throw new AssertionError("not a raw generation fixture");}}
static class Structure{HashSet<TilePoint> tiles=new HashSet<>(); static final Structure dungeonGate=new Structure(),dungeonBossRoom=new Structure();
static{'''+decl+'}'+method(st,'static class TilePoint {')+method(st,'public void setTile(int x, int y, Tile tile)')+method(st,'public void setData(String keys, String data)')+'''
void draw(Level l,int x,int y){for(TilePoint p:tiles)l.setTile(x+p.x,y+p.y,p.t);}}
static class Level{Map<Long,Tile> map=new HashMap<>();int w=128,h=128,depth,seed;ChunkManager chunkManager=new ChunkManager();Level parentLevel;
void setTile(int x,int y,Tile t,int d){map.put(key(x,y),t);}void setTile(int x,int y,Tile t){setTile(x,y,t,0);}
void setTile(int x,int y,String s){setTile(x,y,Tiles.get(s));}Tile getTile(int x,int y){return map.getOrDefault(key(x,y),Tiles.get("Rock"));}
'''+a+b+load+'''}
public static void main(String[] args)throws Exception{
var sc=new Scanner(System.in);var out=new DataOutputStream(new BufferedOutputStream(System.out));while(sc.hasNext()){
var c=new Level();c.depth=sc.nextInt();var p=c.parentLevel=new Level();p.depth=c.depth+1;int cx=sc.nextInt(),cy=sc.nextInt();
for(int i=sc.nextInt();i>0;i--)p.setTile(sc.nextInt(),sc.nextInt(),"Stairs Down");
for(int i=sc.nextInt();i>0;i--)c.setTile(sc.nextInt(),sc.nextInt(),Tiles.by[sc.nextInt()]);
for(int x=cx;x<cx+2;x++)for(int y=cy;y<cy+2;y++)c.loadChunk(x,y);
for(int y=cy*64;y<cy*64+128;y++)for(int x=cx*64;x<cx*64+128;x++)out.writeByte(c.getTile(x,y).id);
}out.flush();}}''')
        src=H.parent/'src';binary=d/'native'
        units=['domain_natural_stairs','domain_expansion','domain_initial_surface','domain_level_random']
        subprocess.run(['c++','-std=c++17','-O2','-ffp-contract=off','-I',src,*[src/(n+'.cpp') for n in units],H/'natural_stair_driver.cpp','-o',binary],check=True)
        args=''
        for z,cx,cy,p,c in areas:
            args+=' '.join(map(str,[z,cx,cy,len(p),*[v for row in p for v in row],len(c),*[v for row in c for v in row]]))+'\n'
        golden=subprocess.check_output(['java',java],input=args.encode())
        native=subprocess.check_output([binary],input=args.encode())
        assert len(golden)==len(native)==len(areas)*16384
        if golden!=native:
            i=next(i for i,(a,b) in enumerate(zip(golden,native)) if a!=b)
            raise AssertionError((areas[i//16384][:3],i%128,(i%16384)//128,golden[i],native[i]))
        print(f'{len(golden):,} resulting landing tiles match the actual Java Level.loadChunk stair branch, including cross-chunk 3x3 landings and 5x5 dungeon gates.')
        atlas=d/'atlas'
        subprocess.run(['c++','-std=c++17','-O2','-ffp-contract=off','-I',src,*[src/(n+'.cpp') for n in units+['domain_initial_caves','domain_initial_extremes']],H/'natural_stair_atlas.cpp','-o',atlas],check=True)
        subprocess.run([atlas],check=True)
        return len(areas)
if __name__=='__main__':run()
