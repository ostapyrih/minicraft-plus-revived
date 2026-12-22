"""Actual AirWizard.doHurt -> MobAi.doHurt -> Mob.doHurt, isolated presentation boundaries."""
from mechanics import H,method
from native_build import source_args
import itertools,subprocess
SYMBOL='minicraft.entity.mob.AirWizard#doHurt(int,Direction)'
KNIGHT='minicraft.entity.mob.ObsidianKnight#doHurt(int,Direction)'
def run(t,stats,kind='AirWizard'):
    java=t/'WizardCases.java';code="""import java.util.*;class WizardCases{
static class Direction{int x,y;int getX(){return x;}int getY(){return y;}}
static class Player{int x=2,y=2;}
static class Level{void add(Object n){}} static class Sound{static void play(String s){}}
static class Color{static int RED;}static class TextParticle{TextParticle(String t,int x,int y,int c){}}
static class Mob{int health,hurtTime,xKnockback=-3,yKnockback=2,x,y;boolean removed;Level level=new Level();
boolean isRemoved(){return removed;} MOB}
static class MobAi extends Mob{Player getClosestPlayer(){return new Player();} AI}
static class Wizard extends MobAi{int attackDelay,attackTime; WIZ}
public static void main(String[] args){try(var in=new Scanner(System.in)){while(in.hasNext()){
var w=new Wizard();w.health=in.nextInt();w.hurtTime=in.nextInt();w.removed=in.nextInt()!=0;
w.attackDelay=in.nextInt();w.attackTime=in.nextInt();int dmg=in.nextInt();var dir=new Direction();
dir.x=in.nextInt();dir.y=in.nextInt();w.doHurt(dmg,dir);
System.out.println(w.health+" "+w.hurtTime+" "+w.xKnockback+" "+w.yKnockback+" "+w.attackDelay+" "+w.attackTime);
}}}}"""
    for key,clazz,access in [('MOB','Mob','protected'),('AI','MobAi','public'),('WIZ',kind,'public')]:
        code=code.replace(' '+key+'}', ' '+method('entity/mob/'+clazz+'.java',access+' void doHurt(int damage, Direction attackDir)')+'}')
    java.write_text(code);exe=t/'wizard'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'wizard_driver.cpp','-o',exe],check=True)
    rows=[' '.join(map(str,(hp,hurt,removed,delay,burst,dmg,*direction))) for hp,hurt,removed,(delay,burst),dmg,direction in
          itertools.product((1,199,2000),(0,5),(0,1),((0,0),(1,0),(0,60)),(0,1,39),((-1,0),(0,1)))]
    serial='\n'.join(rows)+'\n';a=subprocess.check_output(['java',java],input=serial,text=True).splitlines()
    b=subprocess.check_output([exe],input=serial,text=True).splitlines()
    assert len(a)==len(b)==len(rows)
    for row,g,n in zip(rows,a,b):assert g==n,(row,g,n)
    stats['wizardHurt' if kind=='AirWizard' else 'knightHurt']=len(rows);return len(rows)
