"""Verbatim zombie death and crop harvest; compare RNG bounds/order, loot, requested score and soil moisture.
Scoring, floor entities, audio and inherited death side effects are boundaries, not measured parity."""
import itertools,subprocess
from mechanics import H,method
from native_build import source_args
ZOMBIE='minicraft.entity.mob.Zombie#die()'
CROP='minicraft.level.tile.farming.CropTile#harvest(Level,int,int,Entity)'
def run(t,stats):
    java=t/'PotatoCases.java'
    source='''import java.util.*;class PotatoCases{
static class R {int i;int[] tape=new int[5];int nextInt(int n){System.out.print(n+":");return tape[i++]%n;}}
static class Item {String k; Item(String s){k=s.toLowerCase();}}
static class Items {static Item get(String k){return new Item(k);}}
static class Tiles {static String get(String s){return s;}}static class Sound{static void play(String s){}}
static class Entity{}static class Player extends Entity{int score; void addScore(int a){score+=a;}}
static class Level{Map<String,Integer> bag=new HashMap<>();int data;int getData(int x,int y){return data;}void setTile(int x,int y,String t,int d){if(!t.equals("farmland"))throw new AssertionError(t);data=d;}
void dropItem(int x,int y,int n,Item it){bag.merge(it.k,n,Integer::sum);}void dropItem(int x,int y,Item...items){for(var it:items)dropItem(x,y,1,it);}int qty(String s){return bag.getOrDefault(s,0);}}
static final String[] difficulties={"easy","normal","hard"};static int diff;static class Settings{static String get(String k){return "minicraft.settings.difficulty."+difficulties[diff];}}
static class Enemy {R random;Level level;int x=0,y=0;void die(){} DROP}
static class Zombie extends Enemy {ZOMBIEDIE}
static class Crop {int maxAge=7;String name,seed;R random;HARVEST}
public static void main(String[] args){try(var sc=new Scanner(System.in)){while(sc.hasNext()){
int mode=sc.nextInt(),d=sc.nextInt();var r=new R();for(int i=0;i<5;i++)r.tape[i]=sc.nextInt();var l=new Level();
if(mode==0){diff=d;var z=new Zombie();z.random=r;z.level=l;z.die();
System.out.println(" "+l.qty("cloth")+" "+l.qty("iron")+" "+(l.qty("green clothes")+2*l.qty("red clothes")+3*l.qty("blue clothes"))+" "+l.qty("potato"));}
else{var c=new Crop();c.random=r;c.name=(d&2)!=0?"wheat":"potato";c.seed=(d&2)!=0?"wheat seeds":null;
var p=new Player();l.data=r.tape[4];c.harvest(l,0,0,(d&1)!=0?p:new Entity());
System.out.println(" "+l.qty("wheat seeds")+" "+l.qty(c.name)+" "+p.score+" "+l.data);}}}}}'''
    java.write_text(source.replace('ZOMBIEDIE',method('entity/mob/Zombie.java','public void die()')).replace('DROP',method('entity/mob/MobAi.java','protected void dropItem(int mincount, int maxcount, Item... items)')).replace('HARVEST',method('level/tile/farming/CropTile.java','protected void harvest(Level level, int x, int y, Entity entity)')))
    exe=t/'potato-pairs';subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'potato_driver.cpp','-o',exe],check=True)
    rows=[(0,*r) for r in itertools.product(range(3),(0,1,2),(1,2),(18,19),range(5),(3,4))]
    rows += [(1,f,a,b,0,0,((age<<3)|m)+(200<<7)) for f,age,m,a,b in itertools.product(range(4),range(8),(0,7),(0,2),(0,4))]
    data=''.join(' '.join(map(str,row))+'\n' for row in rows)
    a=subprocess.check_output(['java',java],input=data,text=True).splitlines();b=subprocess.check_output([exe],input=data,text=True).splitlines()
    assert len(a)==len(b)==len(rows)
    for row,j,n in zip(rows,a,b):assert j==n,(row,j,n)
    print(f'{len(rows)} matching Java Zombie die loot and seeded/seedless CropTile.harvest vectors; real score ledger and pickup entities not covered.')
    return len(rows)
