"""Use real pixel-to-tile structure geometry in headless map-generation tests."""
from rules import J
from mechanics import method

def pool_oracle(src):
    struct='level/Structure.java';source=(J/struct).read_text()
    pool=source[source.index('ornateLavaPool.setData('):];pool=pool[:pool.index(');')+2]
    src('minicraft/level/Structure.java','''package minicraft.level;import java.util.*;import minicraft.level.tile.*;
public class Structure{private HashSet<TilePoint> tiles=new HashSet<>(); static Boolean resolve=false;
static final HashSet<Long> events=new HashSet<>();static long key(int x,int y){return ((long)x<<32)|(y&0xffffffffL);}
public static final Structure ornateLavaPool=new Structure(){
@Override public void draw(ChunkManager m,int x,int y){events.add(key(x,y));if(resolve)super.draw(m,x,y);}};
static{'''+pool+'}'+method(struct,'static class TilePoint {')+method(struct,'public void setTile(int x, int y, Tile tile)')+method(struct,'public void setData(String keys, String data)')+method(struct,'public void draw(ChunkManager map, int xt, int yt)')+'}')
