"""Call pinned whole hurt/tick/pass functions. Wood-only wall damage is checked, but not credited as all materials."""
import itertools, subprocess
from mechanics import H, method
from native_build import source_args
P="minicraft.level.tile."
pairs={
    "doorHurt":(P+"DoorTile#hurt(Level,int,int,Mob,int,Direction)","play::hurtDoor"),
    "wallTick":(P+"WallTile#tick(Level,int,int)","rules::recover"),
    **{f"pass{n}":(P+n+"Tile#mayPass(Level,int,int,Entity)","world::pass") for n in ("Door","Floor","Wall","Fence")}
}
def run(t,stats):
    java=t/"ConstructionOracle.java"
    body="""import java.util.*;class ConstructionOracle{
    static class Entity{}static class Mob extends Entity{}static class Player extends Mob{}static class Direction{}
    enum Material{Wood,Stone,Obsidian}
    static class Game{static boolean creative;static boolean isMode(String n){return creative;}}
    static class Level{int data,lo,hi,changed;int getData(int x,int y){return data;}void setData(int x,int y,int d){data=d;}
    void setTile(int x,int y,String t){if(!t.equals("Wood Planks"))throw new AssertionError(t);changed=1;data=0;}
    void add(Object p){}void dropItem(int x,int y,int low,int high,String item){if(!item.equals("Plank"))throw new AssertionError(item);lo=low;hi=high;}}
    static class Tiles{static String get(String s){return s;}}static class Items{static String get(String s){return s;}}
    static class Sound{static void play(String s){}}static class Color{static int RED;}
    static class SmashParticle{SmashParticle(int a,int b){}}static class TextParticle{TextParticle(String s,int a,int b,int c){}}
    static class Door{DOORHURT DOORPASS}static class Wall{Material type=Material.Wood;WALLHURT WALLTICK WALLPASS}
    static class Floor{FLOORPASS}static class Fence{FENCEPASS}
    public static void main(String[] args){try(var sc=new Scanner(System.in)){while(sc.hasNextInt()){
    int op=sc.nextInt(),a=sc.nextInt(),b=sc.nextInt(),c=sc.nextInt();var l=new Level();l.data=a;
    if(op<2){boolean r=op==0?new Door().hurt(l,4,5,b==1?new Player():new Mob(),c,new Direction()):new Wall().tick(l,4,5);System.out.println((r?1:0)+" "+l.data);}
    else if(op==2){Game.creative=c!=0;new Wall().hurt(l,4,5,b);System.out.println(l.data+" "+l.changed+" "+l.lo+" "+l.hi);}
    else {var e=b==1?new Player():new Entity();boolean r=switch(op){case 3->new Door().mayPass(l,4,5,e);case 4->new Floor().mayPass(l,4,5,e);case 5->new Wall().mayPass(l,4,5,e);default->new Fence().mayPass(l,4,5,e);};System.out.println(r?1:0);}
    }}}}"""
    for n in ("Door","Wall","Floor","Fence"):
        rel="level/tile/"+n+"Tile.java"
        body=body.replace(n.upper()+"PASS",method(rel,"public boolean mayPass(Level level, int x, int y, Entity e)"))
    body=body.replace("DOORHURT",method("level/tile/DoorTile.java","public boolean hurt(Level level, int x, int y, Mob source, int dmg, Direction attackDir)"))
    body=body.replace("WALLHURT",method("level/tile/WallTile.java","public void hurt(Level level, int x, int y, int dmg)"))
    body=body.replace("WALLTICK",method("level/tile/WallTile.java","public boolean tick(Level level, int xt, int yt)"))
    java.write_text(body)
    exe=t/"construction-driver";subprocess.run(["c++","-std=c++17","-O2",*source_args(),H/"construction_driver.cpp","-o",exe],check=True)
    rows=[(0,a,b,c) for a,b,c in itertools.product((0,1,7),range(2),(0,5))]
    rows += [(1,a,0,0) for a in (0,1,50,99)]
    rows += [(2,a,b,c) for a,b,c in itertools.product((0,1,65,90,99),(0,1,10,31),range(2))]
    rows += [(op,a,b,0) for op,a,b in itertools.product(range(3,7),(0,1,7),range(2))]
    data="".join("%d %d %d %d\n"%row for row in rows)
    ja=subprocess.check_output(["java",java],input=data,text=True).splitlines()
    na=subprocess.check_output([exe],input=data,text=True).splitlines()
    assert len(ja)==len(na)==len(rows)
    tags=["doorHurt","wallTick","woodWallDamage","passDoor","passFloor","passWall","passFence"]
    for row,j,n in zip(rows,ja,na):
        assert j==n,(row,j,n)
        tag=tags[row[0]];stats[tag]=stats.get(tag,0)+1
    from construction_placement_oracle import source
    placement=t/"WoodPlacement.java";placement.write_text(source())
    grid=list(itertools.product(range(4),range(16)))
    js=subprocess.check_output(["java",placement],input="".join(f"{i} {b}\n" for i,b in grid),text=True).splitlines()
    ns=subprocess.check_output([exe],input="".join(f"7 {i} {b} 0\n" for i,b in grid),text=True).splitlines()
    assert len(js)==len(ns)==len(grid)
    for row,j,n in zip(grid,js,ns):assert j==n,(row,j,n)
    stats["woodPlacement"]=len(grid)
    return len(rows)+len(grid)
