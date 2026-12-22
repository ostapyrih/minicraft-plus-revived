"""Differential subset only: pinned Sheep.interact for non-dye inputs; dye remains unported."""
import itertools,subprocess
from mechanics import H,J,method
from native_build import source_args
SYMBOL='minicraft.entity.mob.Sheep#interact(Player,Item,Direction)'
def run(t,stats):
    java=t/'ClipCases.java'
    source="""import java.util.*;class ClipCases{
@interface Nullable{} static class Player{} static class Direction{} static class Item{}
enum Color{WHITE} enum ToolType{Shears,Axe}
static class Game{static boolean creative;static boolean isMode(String m){return creative;}}
static class ToolItem extends Item{ToolType type;int dur;PAY}
static class DyeItem extends Item{Color color;int count;}
static class Items{static String get(String s){return s;}}
static class Sheep{Color color=Color.WHITE;boolean cut;int wool,roll;
void dropItem(int lo,int hi,String name){if(lo!=1||hi!=3||!name.equals("WHITE Wool"))throw new AssertionError();wool+=1+roll%3;} USE}
public static void main(String[] args){try(var r=new Scanner(System.in)){while(r.hasNext()){
var s=new Sheep();s.cut=r.nextInt()!=0;int kind=r.nextInt();var tool=new ToolItem();tool.type=kind==2?ToolType.Shears:ToolType.Axe;
tool.dur=r.nextInt();s.roll=r.nextInt();Game.creative=r.nextInt()!=0;
boolean out=s.interact(new Player(),kind==0?null:tool,new Direction());
System.out.println((out?1:0)+" "+(s.cut?1:0)+" "+s.wool+" "+tool.dur);}}}}"""
    source=source.replace('PAY',method('item/ToolItem.java','public boolean payDurability()')).replace('USE',method('entity/mob/Sheep.java','public boolean interact(Player player, @Nullable Item item, Direction attackDir)'))
    java.write_text(source);exe=t/'sheep'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'sheep_driver.cpp','-o',exe],check=True)
    rows=[' '.join(map(str,row)) for row in itertools.product((0,1),(0,1,2),(0,1,8,42),(0,1,2,7),(0,1))]
    inputs='\n'.join(rows)+'\n';a=subprocess.check_output(['java',java],input=inputs,text=True).splitlines()
    b=subprocess.check_output([exe],input=inputs,text=True).splitlines();assert len(a)==len(b)==len(rows)
    for row,j,n in zip(rows,a,b):assert j==n,(row,j,n)
    print(f'{len(rows)} matching Sheep.interact non-dye cases (partial; not counted as a complete paired symbol).')
    return len(rows)
