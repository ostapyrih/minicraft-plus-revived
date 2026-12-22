"""Invoke the actual pinned HeartItem and StackableItem methods with the same actor/item inputs."""
import itertools, subprocess
from mechanics import H,J,method
from native_build import source_args
SYMBOL='minicraft.item.HeartItem#interactOn(Tile,Level,int,int,Player,Direction)'
def run(t,stats):
    java=t/'HeartCases.java'
    source=(J/'item/HeartItem.java').read_text()
    assert '"obsidian_heart"), 5)' in source
    code="""import java.util.*;class HeartCases{
static class Player{static int baseHealth=10,maxHealth=30,extraHealth;int health;}
static class Updater{static int warnings;static void notifyAll(String m){warnings++;}}
static class Tile{} static class Level{} static class Direction{}
static class Game{static boolean creative;static boolean isMode(String n){return creative;}}
static class StackableItem{int count;STACK} static class HeartItem extends StackableItem{int health=5;USE}
public static void main(String[] args){try(var r=new Scanner(System.in)){while(r.hasNext()){
var p=new Player();var heart=new HeartItem();Player.extraHealth=r.nextInt()*5;p.health=r.nextInt();
heart.count=r.nextInt();Game.creative=r.nextInt()!=0;Updater.warnings=0;
boolean out=heart.interactOn(null,null,0,0,p,null);
System.out.println((out?1:0)+" "+p.health+" "+Player.extraHealth+" "+heart.count+" "+Updater.warnings);
}}}}"""
    code=code.replace('STACK',method('item/StackableItem.java','protected boolean interactOn(boolean subClassSuccess)')).replace('USE',method('item/HeartItem.java','public boolean interactOn(Tile tile, Level level, int xt, int yt, Player player, Direction attackDir)'))
    java.write_text(code);exe=t/'hearts'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'heart_driver.cpp','-o',exe],check=True)
    rows=['%d %d %d %d'%v for tier in range(5) for v in itertools.product([tier],range(1,11+5*tier),[1,2,4],[0,1])]
    data='\n'.join(rows)+'\n';a=subprocess.check_output(['java',java],input=data,text=True).splitlines()
    b=subprocess.check_output([exe],input=data,text=True).splitlines();assert len(a)==len(b)==len(rows)
    for i,j,n in zip(rows,a,b):assert j==n,(i,j,n)
    stats['heartUse']=len(rows);return len(rows)
