"""Partial: real SummonItem.interactOn/StackableItem/Player.payStamina. Poppet and Totem of Air, normal mode."""
import itertools,subprocess
from mechanics import H,method
from native_build import source_args
SYMBOL='minicraft.item.SummonItem#interactOn(Tile,Level,int,int,Player,Direction)'
def run(t,stats):
    java=t/'SummonCases.java'
    source="""import java.util.*;import java.awt.Rectangle;class SummonCases{
static class Entity{}static class AirWizard extends Entity{static boolean active;}
static class ObsidianKnight extends Entity{static boolean active;}
static class KnightStatue extends Entity{int hp;KnightStatue(int h){hp=h;}}
static class Game{static List<String> notifications=new ArrayList<>();static boolean isMode(String m){return false;}}
static class Localization{static String getLocalized(String s){return s;}}static class Tile{}static class Direction{}
static class Logger{static Logger tag(String t){return new Logger();}void debug(String s){}void warn(String s,Object o){}}
enum PotionType{Energy}static class Player{int x,y,stamina;Map<PotionType,Integer> potioneffects=new HashMap<>();PAY}
static class Level{int w=32,h=32,depth,hp,atX,atY;List<Entity> old=new ArrayList<>();List<Entity> getEntityArray(){return old;}
void add(Entity e,int x,int y,boolean centered){if(e instanceof AirWizard){if(centered)throw new AssertionError();hp=1;atX=(x>>4)-w/2;atY=(y>>4)-h/2;return;}if(!(e instanceof KnightStatue)||!centered)throw new AssertionError();hp=((KnightStatue)e).hp;atX=x-w/2;atY=y-h/2;}}
static class StackableItem{int count;STACK} static class Summon extends StackableItem{String mob="Obsidian Knight";USE}
public static void main(String[] args){try(var r=new Scanner(System.in)){while(r.hasNext()){
var w=new Level();int mode=r.nextInt();w.depth=mode==1?-4:mode==2?1:0;var p=new Player();p.x=(w.w/2+r.nextInt())*16;p.y=(w.h/2+r.nextInt())*16;
if(mode>=2){p.x+=8;p.y+=8;}int phase=r.nextInt();if(phase==0)w.old.add(new KnightStatue(5000));ObsidianKnight.active=phase==1;p.stamina=r.nextInt();
var i=new Summon();if(mode>=2){i.mob="Air Wizard";AirWizard.active=phase==1;}i.count=r.nextInt();Game.notifications.clear();boolean out=i.interactOn(null,w,0,0,p,null);
System.out.println((out?1:0)+" "+p.stamina+" "+i.count+" "+w.hp+" "+w.atX+" "+w.atY);
}}}}"""
    source=source.replace('PAY',method('entity/mob/Player.java','public boolean payStamina(int cost)')).replace('STACK',method('item/StackableItem.java','protected boolean interactOn(boolean subClassSuccess)')).replace('USE',method('item/SummonItem.java','public boolean interactOn(Tile tile, Level level, int xt, int yt, Player player, Direction attackDir)'))
    java.write_text(source);exe=t/'summon'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'summon_driver.cpp','-o',exe],check=True)
    rows=[' '.join(map(str,row)) for row in itertools.product((0,1),(-4,-3,0,3,4),(-4,0,3,4),range(3),(0,1,2,10),(1,3))]
    rows+=[' '.join(map(str,row)) for row in itertools.product((2,3),(-1,0,1),(-1,0,1),range(3),(0,1,2,10),(1,3))]
    inputs='\n'.join(rows)+'\n';a=subprocess.check_output(['java',java],input=inputs,text=True).splitlines()
    b=subprocess.check_output([exe],input=inputs,text=True).splitlines();assert len(a)==len(b)==len(rows)
    for row,j,n in zip(rows,a,b):assert j==n,(row,j,n)
    print(f'{len(rows)} matching Poppet and Totem normal-mode SummonItem.interactOn cases (partial; not counted as complete).')
    return len(rows)
