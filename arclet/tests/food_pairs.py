"""MobAi.dropItem: same RNG bounds and ordered multi-item drop calls as actual pinned Java."""
import subprocess,itertools
from mechanics import H,method
from native_build import source_args
SYMBOL='minicraft.entity.mob.MobAi#dropItem(int,int,Item[])'
def run(t,stats):
    java=t/'FoodCase.java'
    source="""import java.util.*;class FoodCase{
static class Item{String s;Item(String n){s=n;}}static StringBuilder log;
static class R{int roll;int nextInt(int n){log.append(" R"+n);return roll%n;}}
static class L{void dropItem(int x,int y,Item...items){log.append(" W"+x+","+y);for(var item:items)log.append(","+item.s);}}
int x,y;R random=new R();L level=new L(); RULE
public static void main(String[] args){try(var sc=new Scanner(System.in)){while(sc.hasNext()){
var m=new FoodCase();m.x=sc.nextInt();m.y=sc.nextInt();int lo=sc.nextInt(),hi=sc.nextInt();m.random.roll=sc.nextInt();int n=sc.nextInt();log=new StringBuilder();var items=new Item[]{new Item("leather"),new Item("raw beef")};m.dropItem(lo,hi,Arrays.copyOf(items,n));System.out.println(log);}}}}"""
    java.write_text(source.replace('RULE',method('entity/mob/MobAi.java','protected void dropItem(int mincount, int maxcount, Item... items)')))
    exe=t/'food-test';subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'food_driver.cpp','-o',exe],check=True)
    inputs=[f'{x} {-x} {lo} {hi} {r} {n}' for x,(lo,hi),r,n in itertools.product((-8,0,9),((0,0),(0,1),(0,2),(1,2),(1,3)),(0,1,7),(0,1,2))]
    data='\n'.join(inputs)+'\n';a=subprocess.check_output(['java',java],input=data,text=True).splitlines();b=subprocess.check_output([exe],input=data,text=True).splitlines()
    assert len(inputs)==len(a)==len(b)
    for row,va,vb in zip(inputs,a,b):assert va==vb,(row,va,vb)
    stats['foodDrops']=len(inputs);return len(inputs)
