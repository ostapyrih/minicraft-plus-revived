"""Actual MobAi/PassiveMob/Mob on an open field with the same per-tick random tape."""
from native_build import source_args
from pathlib import Path
import tempfile,subprocess,sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from mechanics import method
java="""import java.util.*;
class Cases {
 static class Direction { static Direction getDirection(int x,int y){return null;} }
 static class Player extends Ai { Map<PotionType,Integer> potioneffects;boolean isWithin(int n,Ai e){return false;} }
 enum PotionType{Time}
 static class Level {boolean entityNearPlayer(Ai m){return true;} Player[] getPlayers(){return new Player[0];}}
 static class Body {int x,y,tickTime;void tick(){tickTime++;}boolean move(int a,int b){x+=a;y+=b;return a!=0||b!=0;}}
 static class Ai extends Body {
    Random random=new Random();int lifetime,age,randomWalkChance=40,randomWalkDuration=45,randomWalkTime;
    boolean slowtick; Level level=new Level();Level getLevel(){return level;}void remove(){}boolean skipTick(){return false;}
    int xmov,ymov,speed=1,walkTime=2,walkDist,xKnockback,yKnockback,hurtTime;
    boolean isSwimming(){return false;}boolean isWooling(){return false;} Direction dir;
    TICK
    public boolean move(int x,int y){return move(x,y,true);}
    MOVE
    WALK
 }
 public static void main(String[] args){
    for(int seed=1;seed<=64;seed++){
       Ai a=new Ai();
       for(int t=1;t<=90;t++){
         a.random.setSeed(((long)seed<<32)^((long)t*2654435761L));
         a.tick();System.out.println(a.x+" "+a.y);
       }
    }
 }
}"""
for token,file,signature in [('TICK','MobAi','public void tick('),('MOVE','Mob','private boolean move('),('WALK','PassiveMob','public void randomizeWalkDir(')]:
    java=java.replace(token,method('entity/mob/'+file+'.java',signature))
cpp=r'''#include "domain/game.h"
#include "domain/food.h"
#include <cstdio>
using namespace play;
int main(){
    for(int seed=1;seed<=64;seed++){
        Game g{};g.start(seed);
        auto &s=g.s;
        for(auto &m:s.mobs)m=Mob{};
        for(int i=-4;i<=4;i++)for(int j=-4;j<=4;j++)set(s,i,j,0,grass);
        s.x=8;s.y=8;
        auto &m=s.mobs[0];m={0,0,0,Cow,5};
        for(int t=1;t<=90;t++){
            g.tick();printf("%d %d\n",16*m.x+m.offsetX(),16*m.y+m.offsetY());
        }
    }
}'''
with tempfile.TemporaryDirectory() as work:
    p=Path(work)
    (p/'Cases.java').write_text(java)
    (p/'walk.cpp').write_text(cpp)
    ref=subprocess.check_output(['java','Cases.java'],cwd=p,text=True).splitlines()
    subprocess.run(['c++','-std=c++17','-O1',*source_args(),'walk.cpp','-o','walk'],cwd=p,check=True)
    got=subprocess.check_output(['./walk'],cwd=p,text=True).splitlines()
    assert len(ref)==len(got)==5760
    for i,(a,b) in enumerate(zip(ref,got)):assert a==b,(i//90+1,i%90+1,a,b)
    print('PASS 5760 Java passive mob positions')
