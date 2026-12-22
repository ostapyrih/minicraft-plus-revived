"""Differential Level area overloads (every read/write/data in order) and stair passability."""
import subprocess,itertools
from mechanics import H,method
from native_build import source_args
pairs={
'D':('minicraft.level.Level#setAreaTiles(int,int,int,Tile,int)','world::areaTiles','level/Level.java','public void setAreaTiles(int xt, int yt, int r, Tile tile, int data)'),
'B':('minicraft.level.Level#setAreaTiles(int,int,int,Tile,int,boolean)','world::areaTiles','level/Level.java','public void setAreaTiles(int xt, int yt, int r, Tile tile, int data, boolean overwriteStairs)'),
'F':('minicraft.level.Level#setAreaTiles(int,int,int,Tile,int,TileCheck)','world::areaTiles','level/Level.java','public void setAreaTiles(int xt, int yt, int r, Tile tile, int data, TileCheck condition)'),
'P':('minicraft.level.tile.StairsTile#mayPass(Level,int,int,Entity)','world::stairsPass','level/tile/StairsTile.java','public boolean mayPass(Level level, int x, int y, Entity e)')}
def run(t,stats):
    java=t/'LevelCases.java';code="""import java.util.*;class LevelCases{
static class Entity{}static class Furniture extends Entity{}static class Tile{String name;Tile(String n){name=n;}}
interface TileCheck {boolean check(Tile t,int x,int y);}
static class Level{int seed;StringBuilder log=new StringBuilder();static final Tile up=new Tile("Stairs Up"),down=new Tile("Stairs Down"),rock=new Tile("Rock"),dirt=new Tile("Dirt");
Tile getTile(int x,int y){log.append(" R"+x+","+y);int n=(x+y+seed)%3;return n==0?up:n==1?down:rock;}
void setTile(int x,int y,Tile t,int d){if(t!=dirt)throw new AssertionError();log.append(" W"+x+","+y+","+d);}
 D_RULE B_RULE F_RULE }static class Stair{P_RULE}
public static void main(String[] args){try(var in=new Scanner(System.in)){while(in.hasNext()){
String op=in.next();int x=in.nextInt(),y=in.nextInt(),r=in.nextInt(),d=in.nextInt(),a=in.nextInt();var l=new Level();l.seed=a;
switch(op){case "D":l.setAreaTiles(x,y,r,Level.dirt,d);break; case "B":l.setAreaTiles(x,y,r,Level.dirt,d,a!=0);break;
case "F":l.setAreaTiles(x,y,r,Level.dirt,d,(tile,xx,yy)->tile==Level.rock||((xx-yy)%2)==0);break;
case "P":l.log.append(new Stair().mayPass(l,x,y,a!=0?new Furniture():new Entity())?1:0);break;default:throw new AssertionError();}
System.out.println(l.log);}}}}"""
    for k,(sym,native,rel,sig) in pairs.items():code=code.replace(k+'_RULE',method(rel,sig))
    java.write_text(code);exe=t/'native-level'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'level_driver.cpp','-o',exe],check=True)
    corpus=[f'{op} {x} {y} {r} {d} {a}' for op,x,y,r,d,a in itertools.product('DBF',(-2,1),(-1,2),(-1,0,1,2),(0,15),(0,1))]
    corpus+=['P 0 0 0 0 0','P 1 1 0 0 1']
    serial='\n'.join(corpus)+'\n';gold=subprocess.check_output(['java',java],input=serial,text=True).splitlines()
    native=subprocess.check_output([exe],input=serial,text=True).splitlines();assert len(gold)==len(native)==len(corpus)
    for row,g,n in zip(corpus,gold,native):
        assert g==n,(row,g,n)
        tag='level'+row[0];stats[tag]=stats.get(tag,0)+1
    return len(corpus)
