"""Verbatim Slime/MobAi Java random walk, Slime.tick jump phase and death drop with injected boundary RNG."""
import itertools,subprocess
from mechanics import H,method
from native_build import source_args
SLIME='minicraft.entity.mob.Slime#randomizeWalkDir(boolean)'
BASE='minicraft.entity.mob.MobAi#randomizeWalkDir(boolean)'
def run(t,stats):
    java=t/'SlimeCases.java';source='''import java.util.*;class SlimeCases{
static class R {int calls;int[] tape=new int[3];int nextInt(int n){System.out.print(n+":");return tape[calls++]%n;}}
static class Game{static boolean score;static boolean isMode(String s){return score;}}
static class Settings{static int diff;static int getIdx(String s){return diff;}}
static class Item{}static class Items{static Item get(String k){if(!k.equals("slime"))throw new AssertionError(k);return new Item();}}
static class L{int loot;void dropItem(int x,int y,Item...items){loot+=items.length;}}
static class MobAi{int x,y,jumpTime,xmov,ymov,randomWalkTime,randomWalkChance=40,randomWalkDuration=60;
R random=new R();L level=new L();void die(){}void tick(){} BASECALL DROP}
static class Slime extends MobAi{SUBCALL TICK DIE}
public static void main(String[] args){try(var r=new Scanner(System.in)){while(r.hasNext()){
String op=r.next();var s=op.equals("M")?new MobAi():new Slime();s.jumpTime=r.nextInt();s.xmov=r.nextInt();s.ymov=r.nextInt();s.randomWalkTime=r.nextInt();boolean f=r.nextInt()!=0;
for(int i=0;i<3;i++)s.random.tape[i]=r.nextInt();
if(op.equals("M") && s.jumpTime==9){s.randomWalkChance=200;s.randomWalkDuration=20;}
if(op.equals("M") && s.jumpTime==-19){s.randomWalkChance=1;s.randomWalkDuration=0;}
if(op.equals("D")){Game.score=f;Settings.diff=s.xmov;s.die();System.out.println(" "+s.level.loot);continue;}
if(op.equals("T"))s.tick();else s.randomizeWalkDir(f);
System.out.println(" "+s.jumpTime+" "+s.xmov+" "+s.ymov+" "+s.randomWalkTime);}}}}'''
    for key,clazz,sig in [('BASECALL','MobAi','public void randomizeWalkDir(boolean byChance)'),('DROP','MobAi','protected void dropItem(int mincount, int maxcount, Item... items)'),('SUBCALL','Slime','public void randomizeWalkDir(boolean byChance)'),('TICK','Slime','public void tick()'),('DIE','Slime','public void die()')]:
        source=source.replace(key,method('entity/mob/'+clazz+'.java',sig))
    java.write_text(source);exe=t/'slime-rule'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'slime_driver.cpp','-o',exe],check=True)
    rows=[(k,j,x,y,w,f,a,b,c) for k,j,(x,y),w,f,a,(b,c) in itertools.product('SM',(-19,-10,-1,0,1,9),((-1,1),(0,0)),(0,42),(0,1),(0,1,39),((0,2),(2,0),(1,1)))]
    rows += [('T',j,x,y,0,0,0,0,0) for j,x,y in itertools.product((-100,-11,-10,-9,0,1,2,9,10),(-1,0,1),(-1,0,1))]
    rows += [('D',0,d,0,0,f,q,0,0) for d,f,q in itertools.product(range(3),(0,1),range(4))]
    data=''.join(' '.join(map(str,row))+'\n' for row in rows)
    a=subprocess.check_output(['java',java],input=data,text=True).splitlines();b=subprocess.check_output([exe],input=data,text=True).splitlines()
    assert len(a)==len(b)==len(rows)
    for row,j,n in zip(rows,a,b):
        assert j==n,(row,j,n)
        if row[0] in 'SM':k='slime'+row[0];stats[k]=stats.get(k,0)+1
    print(f'{len(rows)} matching Java walk gating, ordered RNG, raw jump countdown, death loot. Full inherited tick/death not claimed.')
    return len(rows)
