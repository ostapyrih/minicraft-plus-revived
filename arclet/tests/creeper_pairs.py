"""Run shipped Java tick/contact/death bodies against a small recording game level. No graphics, network or device."""
import itertools,subprocess
from mechanics import H,method
from native_build import source_args
def run(t,stats):
    java=t/'CreeperCases.java'
    source='''import java.util.*;class CreeperCases{
static int sound,dead,tiles,loot,hurt,bound,roll;static boolean creative;static int diff;
static class Settings{static int getIdx(String s){return diff;}}static class Game{static boolean isMode(String s){return creative;}}
static class Sound{static void play(String s){sound=s.equals("fuse")?1:2;}}
static class Point{int x,y;Point(int x,int y){this.x=x;this.y=y;}public boolean equals(Object o){return o instanceof Point&&((Point)o).x==x&&((Point)o).y==y;}}
static class Entity{int x,y;void die(){dead=1;}}
static class Mob extends Entity{void hurt(Mob m,int n){hurt=n;}}static class Player extends Mob{}static class Spawner extends Entity{}
static class Item{}static class Items{static Item get(String k){if(!k.equals("Gunpowder"))throw new AssertionError(k);return new Item();}}
static class ExplosionTileTicker{static void addTicker(Level l,int x,int y,int r){tiles++;}}
static class Tile{boolean mayPass(Level l,int x,int y,Entity e){return true;}}
static class Level{Mob target;List<Entity> getEntitiesOfClass(Class<?> k){return List.of(target);}
List<Entity> getEntitiesInTiles(int x,int y,int r){return Math.abs((target.x>>4)-x)<=r&&Math.abs((target.y>>4)-y)<=r?List.of(target):List.of();}
Point[] getAreaTilePositions(int x,int y,int r){var ps=new ArrayList<Point>();for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)ps.add(new Point(x+i,y+j));return ps.toArray(new Point[0]);}
Tile getTile(int x,int y){return new Tile();}void dropItem(int x,int y,Item...items){loot+=items.length;}}
static class R{int nextInt(int n){bound=n;return roll%n;}}
static class Enemy extends Mob{int lvl,xmov=1,ymov=1;Level level=new Level();R random=new R();void tick(){} DROP}
static class Creeper extends Enemy{int fuseTime;boolean fuseLit;static final int MAX_FUSE_TIME=60,TRIGGER_RADIUS=64,BLAST_DAMAGE=50;TICK TOUCH DIE}
public static void main(String[] args){var in=new Scanner(System.in);while(in.hasNext()){
String op=in.next();int clock=in.nextInt();var c=new Creeper();c.x=c.y=328;c.fuseLit=clock!=0;c.fuseTime=Math.max(0,clock-1);
boolean p=in.nextInt()!=0;creative=in.nextInt()!=0;c.level.target=p?new Player():new Mob();
c.level.target.x=c.x+in.nextInt()*16;c.level.target.y=c.y+in.nextInt()*16;c.lvl=in.nextInt();diff=in.nextInt();roll=in.nextInt();
sound=dead=tiles=loot=hurt=0;bound=-1;
if(op.equals("T"))c.tick();else if(op.equals("C"))c.touchedBy(c.level.target);else c.die();
System.out.println((op.equals("T")&&dead!=0?0:c.fuseLit?c.fuseTime+1:0)+" "+hurt+" "+sound+" "+dead+" "+tiles+" "+loot+" "+(c.xmov==0&&c.ymov==0?1:0)+" "+bound);
}}}'''
    for key,clazz,sig in [('TICK','Creeper','public void tick()'),('TOUCH','Creeper','protected void touchedBy(Entity entity)'),('DIE','Creeper','public void die()'),('DROP','MobAi','protected void dropItem(int mincount, int maxcount, Item... items)')]:
        source=source.replace(key,method('entity/mob/'+clazz+'.java',sig))
    java.write_text(source)
    raw=[('T',k,p,c,x,y,r,d,0) for k,p,c,(x,y),r,d in itertools.product((0,1,2,61),(0,1),(0,1),((0,0),(1,0),(1,-1),(2,0),(2,-2),(3,3),(4,0),(-4,-2)),(1,2,3),(0,1,2))]
    raw += [('C',k,p,c,0,0,1,1,0) for k,p,c in itertools.product((0,1,2,61),(0,1),(0,1))]
    raw += [('D',k,1,0,0,0,1,d,n) for k,d,n in itertools.product((0,1,2,61),range(3),range(4))]
    data=''.join(' '.join(map(str,row))+'\n' for row in raw)
    exe=t/'creeper-driver';subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'creeper_driver.cpp','-o',exe],check=True)
    j=subprocess.check_output(['java',java],input=data,text=True).splitlines()
    n=subprocess.check_output([exe],input=data,text=True).splitlines();assert len(raw)==len(j)==len(n)
    for row,a,b in zip(raw,j,n):assert a==b,(row,a,b)
    print(f'{len(raw)} direct Creeper Java/native contact, clock, gated detonation, damage and kill-drop cases. Pixel parent, furniture and the original tile animation are not full-method claims.')
    return len(raw)
