"""Call actual KnightStatue.interact; compare return, touches, removal, spawn HP and notification."""
import subprocess,itertools
from mechanics import H,method
from native_build import source_args
SYMBOL='minicraft.entity.furniture.KnightStatue#interact(Player,Item,Direction)'
def run(t,stats):
    java=t/'StatueCases.java';java.write_text("""
import java.util.*;
class StatueCases {
 static class Player{} static class Item{} static class Direction{}
 static class Localization{static String getLocalized(String s){return s;}}
 static class Game{static ArrayList<String> notifications=new ArrayList<>();}
 static class ObsidianKnight {static boolean active;int health;ObsidianKnight(int h){health=h;active=true;}}
 static class Furniture {boolean removed;void remove(){removed=true;}}
 static class Level {int spawned;void add(ObsidianKnight k,int x,int y,boolean centered){if(x!=25||y!=78||centered)throw new AssertionError();spawned=k.health;}}
 static class Statue extends Furniture {int x=25,y=78,touches,bossHealth;Level level=new Level();BODY}
 public static void main(String[] args){try(var in=new Scanner(System.in)){while(in.hasNext()){
 var s=new Statue();s.touches=in.nextInt();ObsidianKnight.active=in.nextInt()!=0;s.bossHealth=in.nextInt();
 Game.notifications.clear();boolean out=s.interact(new Player(),new Item(),new Direction());
 int notice=Game.notifications.isEmpty()?0:switch(Game.notifications.get(0)){
 case "minicraft.notifications.statue_tapped"->1;case "minicraft.notifications.statue_touched"->2;case "minicraft.notification.boss_limit"->3;default->throw new AssertionError();};
 System.out.println((out?1:0)+" "+s.touches+" "+(s.removed?1:0)+" "+s.level.spawned+" "+notice);
 }}}}""".replace('BODY',method('entity/furniture/KnightStatue.java','public boolean interact(Player player, Item heldItem, Direction attackDir)')))
    exe=t/'statue';subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'knight_statue.cpp','-o',exe],check=True)
    rows=['%d %d %d'%r for r in itertools.product(range(3),(0,1),(1,2499,5000))]
    serial='\n'.join(rows)+'\n';a=subprocess.check_output(['java',java],input=serial,text=True).splitlines()
    b=subprocess.check_output([exe],input=serial,text=True).splitlines();assert len(a)==len(b)==len(rows)
    for row,g,n in zip(rows,a,b):assert g==n,(row,g,n)
    stats['knightStatue']=len(rows);return len(rows)
