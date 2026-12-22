"""Call actual pinned WaterTile/LavaTile ticks and BucketItem.getFilling. Compare return, four neighbours and RNG usage."""
import itertools,subprocess
from mechanics import H,method
from native_build import source_args
WATER='minicraft.level.tile.WaterTile#tick(Level,int,int)'
LAVA='minicraft.level.tile.LavaTile#tick(Level,int,int)'
BUCKET='minicraft.item.BucketItem#getFilling(Tile)'
def run(t,stats):
    water=method('level/tile/WaterTile.java','public boolean tick(Level level, int xt, int yt)')
    lava=method('level/tile/LavaTile.java','public boolean tick(Level level, int xt, int yt)')
    fill=method('item/BucketItem.java','private static Fill getFilling(Tile tile)')
    s="""import java.util.*;class LandscapeCases{
    static class R{int a,b,used;boolean nextBoolean(){used++;return a!=0;}int nextInt(int n){if(n!=2)throw new AssertionError(n);used++;return b;}}
    static class Tile{int id;R random=new R();}
    static class HoleTile extends Tile{}static class WaterTile extends Tile{ WATER }static class LavaTile extends Tile{ LAVA }
    static Tile[] t={new Tile(),new HoleTile(),new WaterTile(),new LavaTile(),new Tile(),new Tile()};
    static class Tiles{static Tile get(String name){return switch(name.toLowerCase(Locale.ROOT)){case "hole"->t[1];case "raw obsidian"->t[4];default->throw new AssertionError(name);};}}
    enum Fill{Empty(1),Water(2),Lava(3);Tile contained;Fill(int i){contained=t[i];}}
    static class BucketItem{ FILL }
    static class Level{Tile[] cells=new Tile[5];int idx(int x,int y){if(Math.abs(x)+Math.abs(y)>1)throw new AssertionError();return x<0?1:x>0?2:y<0?3:y>0?4:0;}
    Tile getTile(int x,int y){return cells[idx(x,y)];}void setTile(int x,int y,Tile value){cells[idx(x,y)]=value;}}
    public static void main(String[] args){for(int i=0;i<t.length;++i)t[i].id=i;
    try(var scan=new Scanner(System.in)){while(scan.hasNextInt()){
       int k=scan.nextInt(),a=scan.nextInt(),b=scan.nextInt();var l=new Level();for(int i=1;i<5;i++)l.cells[i]=t[scan.nextInt()];
       if(k==6){var z=BucketItem.getFilling(l.cells[1]);System.out.println(z==null?-1:z.ordinal());continue;}
       Tile src=t[k];l.cells[0]=src;src.random.a=a;src.random.b=b;src.random.used=0;
       boolean out=src instanceof WaterTile?((WaterTile)src).tick(l,0,0):((LavaTile)src).tick(l,0,0);
       System.out.println((out?1:0)+" "+src.random.used+" "+l.cells[1].id+" "+l.cells[2].id+" "+l.cells[3].id+" "+l.cells[4].id);
    }}}}"""
    src=t/'LandscapeCases.java';src.write_text(s.replace(' WATER ',water).replace(' LAVA ',lava).replace(' FILL ',fill))
    exe=t/'landscape';subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'landscape_driver.cpp','-o',exe],check=True)
    rows=[(k,a,b,*neighbours) for k,a,b in itertools.product((2,3),range(2),range(2)) for neighbours in itertools.product(range(4),repeat=4)]
    rows.extend((6,0,0,k,0,0,0) for k in range(6))
    data=''.join(' '.join(map(str,row))+'\n' for row in rows)
    ja=subprocess.check_output(['java',src],input=data,text=True).splitlines();na=subprocess.check_output([exe],input=data,text=True).splitlines()
    assert len(ja)==len(na)==len(rows)
    for row,j,n in zip(rows,ja,na):assert j==n,(row,j,n)
    for code,tag in [(2,'waterFlow'),(3,'lavaFlow'),(6,'bucketFill')]:stats[tag]=sum(r[0]==code for r in rows)
    return len(rows)
