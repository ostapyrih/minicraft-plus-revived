"""Exercise the pinned watering and fuse branches on deterministic inputs."""
from native_build import source_args,SRC
from pathlib import Path
import tempfile,subprocess,re,sys
sys.path.insert(0,str(SRC.parent/'tools'))
from mechanics import method,J
water=(J/'item/WateringCanItem.java').read_text()
crop=next(J.rglob('CropTile.java')).relative_to(J)
bomb=(J/'entity/furniture/Tnt.java').read_text()
java="""import java.util.*;
class Cases {
 static class Entity {int x,y; boolean removed; Level level; public void tick(){} void remove(){removed=true;}}
 static class Mob extends Entity {int damage; void onExploded(Tnt t,int d){damage=d;}}
 static class Sound {static void play(String s){}}
 static class AchievementsDisplay {static void setAchievement(String s,boolean b){}}
 static class ExplosionTileTicker {static void addTicker(Level l,int x,int y,int r){}}
 static class Tile {void onExplode(Level l,int x,int y){}}
 static class Rectangle {static int CENTER_DIMS; Rectangle(int... args){}}
 static class Tnt extends Entity {boolean fuseLit=true; int ftik; CONSTANTS TICK}
 static class Level {
   List<Entity> targets=new ArrayList<>();
   List<Entity> getEntitiesInRect(Rectangle r){return targets;}
   Tile[] getAreaTiles(int x,int y,int r){return new Tile[0];}
   int data;
   int getData(int x,int y){return data;}
   void setData(int x,int y,int d){data=d;}
 }
 int maxAge=7;
 FERTILIZE
 GET
 int CAPACITY_VALUE

 int content;
 public static void main(String[] args) {
    Cases c=new Cases();
    Level level=new Level();
    for(int f:new int[]{0,149,150,511}){
        level.data=f<<7|19;
        c.content=c.CAPACITY;
        c.content--;
        int fertilization=c.getFertilization(level.data);
        if(fertilization<LIMIT)c.fertilize(level,0,0,1);
        System.out.println(c.content+" "+level.data);
    }
    Tnt charge=new Tnt();charge.level=level;
    for(int y=-32;y<=32;y++)for(int x=-32;x<=32;x++){
        Mob m=new Mob();m.x=x;m.y=y;level.targets.add(m);
    }
    for(int i=1;i<=Tnt.FUSE_TIME+1;i++){
        if(!charge.removed)charge.tick();
        System.out.println(charge.removed?1:0);
    }
    for(Entity e:level.targets)System.out.println(((Mob)e).damage);
 }
}""".replace('FERTILIZE',method(str(crop),'public void fertilize(')).replace('GET',method(str(crop),'public int getFertilization(')).replace('CAPACITY_VALUE',re.search('CAPACITY = [0-9]+;',water)[0]).replace('LIMIT',re.search('fertilization < ([0-9]+)',water)[1])
java=java.replace('CONSTANTS',' '.join(re.findall('private static int (?:FUSE_TIME|BLAST_RADIUS|BLAST_DAMAGE) = [0-9]+;',bomb)))
java=java.replace('TICK',method('entity/furniture/Tnt.java','public void tick('))
cpp=r'''#include "domain/game.h"
#include "domain/farming.h"
#include <cstdio>
using namespace play;
int main(){
    for(int f=0;f<=511;f=f==0?149:f==149?150:f==150?511:512){
        Game g{};g.start(256);
        auto &s=g.s;
        give(s,Iwateringcan,1);equipSlot(s,0);
        set(s,0,1,0,water);
        g.useItem(Iwateringcan);
        set(s,0,1,0,wheatcrop);
        s.plots[0]={uint8_t(findEdit(s,0,1,0)+1),uint16_t(f<<7|19)};
        g.useItem(Iwateringcan);
        printf("%d %d\n",s.pack.hand.wear,s.plots[0].data);
    }
    Game g{};g.start(256);
    set(g.s,0,1,0,grass);
    give(g.s,Itnt,1);g.useItem(Itnt);g.action();
    g.s.x=7;
    for(int t=1;t<=91;t++){g.tick();printf("%d\n",g.tile(0,1,0)!=tnttile); }
    for(int y=-32;y<=32;y++)for(int x=-32;x<=32;x++)printf("%d\n",blastDamage(x,y));
}'''
with tempfile.TemporaryDirectory() as work:
    p=Path(work)
    (p/'Cases.java').write_text(java)
    (p/'use.cpp').write_text(cpp)
    subprocess.run(['c++','-std=c++17','-O1',*source_args(),'use.cpp','-o','use'],cwd=p,check=True)
    ref=subprocess.check_output(['java','Cases.java'],cwd=p,text=True).splitlines()
    native=subprocess.check_output(['./use'],cwd=p,text=True).splitlines()
    assert len(ref)==len(native)
    mismatches=[(i,a,b) for i,(a,b) in enumerate(zip(ref,native)) if a!=b]
    assert not mismatches,mismatches[:5]
    print('PASS 4 watering thresholds, 91 TNT frames and 4225 blast offsets')
