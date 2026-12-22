"""Call actual Skeleton.tick/die with deterministic external boundaries; exclude super AI, scoring and movement from coverage."""
import itertools, subprocess
from mechanics import H,method
from native_build import source_args
def run(t,stats):
    java=t/'SkeletonCases.java'
    source="""import java.util.*;class SkeletonCases{
static class Player {int x,y;}
static class Game {static boolean creative;static boolean isMode(String s){return creative;}}
static class Settings {static int diff;static int getIdx(String s){return diff;}}
static class Items {static String get(String s){return s;}}
static class Enemy {void tick(){} void die(){}}
static class R {int calls,q,r;int nextInt(int n){return switch(calls++){case 0->q%n;case 1->0;case 2->r%n;default->throw new AssertionError();};}}
static class Floor {int bone,arrows,books,added;void add(Arrow a){added++;}
void dropItem(int x,int y,int count,String...items){for(var it:items)switch(it){case "bone"->bone+=count;case "arrow"->arrows+=count;case "Antidious"->books+=count;default->throw new AssertionError();}}}
static class Arrow {Arrow(Skeleton m,int dir,int level){}}
static class Skeleton extends Enemy {int x,y,lvl=1,dir,randomWalkTime,artime,arrowtime=83;
Player p;boolean skip;Floor level=new Floor();R random=new R();Player getClosestPlayer(){return p;}boolean skipTick(){return skip;}TICK DIE}
public static void main(String[] args){try(var r=new Scanner(System.in)){while(r.hasNext()){
var s=new Skeleton();int mode=r.nextInt(),a=r.nextInt(),b=r.nextInt(),c=r.nextInt(),d=r.nextInt(),e=r.nextInt();
if(mode==0){s.artime=a;s.skip=b==0;if(b!=1){s.p=new Player();s.p.x=c;s.p.y=d;}
s.randomWalkTime=b==2?1:0;Game.creative=b==3;s.tick();System.out.println(s.artime+" "+s.level.added);}
else{Settings.diff=a;s.random.q=b;s.random.r=c;s.die();System.out.println(s.level.bone+" "+s.level.arrows+" "+s.level.books);}}}}}"""
    file='entity/mob/Skeleton.java';java.write_text(source.replace('TICK',method(file,'public void tick()')).replace('DIE',method(file,'public void die()')))
    exe=t/'skeleton-pairs'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'skeleton_driver.cpp','-o',exe],check=True)
    rows=[(0,t,flag,x,y,0) for t,flag,(x,y) in itertools.product((0,1,2,83),range(5),((0,0),(99,0),(100,0),(0,101),(60,80),(-60,-79)))]
    rows += [(1,diff,q,r,0,0) for diff in range(3) for q in range(3-diff) for r in range((20,20,30)[diff])]
    data=''.join(' '.join(map(str,row))+'\n' for row in rows)
    ja=subprocess.check_output(['java',java],input=data,text=True).splitlines()
    na=subprocess.check_output([exe],input=data,text=True).splitlines();assert len(ja)==len(na)==len(rows)
    for row,j,n in zip(rows,ja,na):assert j==n,(row,j,n)
    print(f'{len(rows)} matching Java skeleton cooldown/release and loot cases; inherited AI/score and full methods not counted.')
    return len(rows)
