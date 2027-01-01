"""Actual PotionType and PotionItem.applyPotion versus survival use, including refresh."""
from native_build import source_args,SRC
from pathlib import Path
import tempfile,subprocess,re,sys
sys.path.insert(0,str(SRC.parent/'tools'))
from mechanics import method,J
types=(J/'item/PotionType.java').read_text().split('public enum PotionType')[1]
names='Awkward Speed Light Swim Energy Regen Health Lava Haste Escape'.split()
java='''import java.util.*;
class Color {static int get(int... a){return 0;}}
class Level {int depth; Level getTile(int x,int y){return this;} boolean mayPass(Object...args){return true;}}
class Game {static List<String> notifications=new ArrayList<>();}
class World {
    static Level[] levels={new Level()};
    static int lvlIdx(int d){return 0;}
    static void scheduleLevelChange(int d,Runnable r){r.run();}
}
enum PotionType'''+types+'''
class Player {
    Level level=new Level();
    int health=4,x,y;
    double moveSpeed=1;
    void heal(int n){health=Math.min(10,health+n);}
    Level getLevel(){return level;}
    void findStartPos(Level l,boolean b){}
    Map<PotionType,Integer> potioneffects=new HashMap<>();
    Map<PotionType,Integer> getPotionEffects(){return potioneffects;}
    APPLY
    public static void main(String[] args){
        for(String name:args){
            PotionType t=PotionType.valueOf(name);
            Player p=new Player();
            for(int i=0;i<2;++i){
                boolean ok=applyPotion(p,t,true);
                System.out.println((ok?1:0)+" "+p.health+" "+p.potioneffects.getOrDefault(t,0));
                if(p.potioneffects.containsKey(t))p.potioneffects.put(t,1);
            }
        }
    }
}'''.replace('APPLY',method('item/PotionItem.java','public static boolean applyPotion(Player player, PotionType type, boolean'))
cpp=r'''#include "domain/game.h"
#include <cstdio>
using namespace play;
int main(){
    for(Item item:items){
        Game g{};g.start(256);
        g.s.hp=4;
        give(g.s,item,2);
        equipSlot(g.s,0);
        for(int i=0;i<2;i++){
            bool ok=g.useItem(item);
            printf("%d %d %u\n",ok,g.s.hp,unsigned(DURATION));
            if(g.s.items[Iglassbottle]!=(ok?i+1:0) || g.s.items[item]!=(ok?1-i:2))return 2;
            if(ok)g.tick();
        }
    }
}'''.replace('int main()', 'constexpr Item items[]={'+','.join('I'+n.lower()+'potion' for n in names)+'};\nint main()')
with tempfile.TemporaryDirectory() as work:
    p=Path(work)
    (p/'Player.java').write_text(java)
    (p/'use.cpp').write_text(cpp.replace('DURATION','g.s.effects.remaining(item)'))
    subprocess.run(['javac','Player.java'],cwd=p,check=True)
    subprocess.run(['c++','-std=c++17','-O1',*source_args(),'use.cpp','-o','use'],cwd=p,check=True)
    java=subprocess.check_output(['java','Player',*names],cwd=p,text=True).splitlines()
    native=subprocess.check_output(['./use'],cwd=p,text=True).splitlines()
    assert len(java)==len(native)==20
    for i,(a,b) in enumerate(zip(java,native)):
        assert a==b,(names[i//2],a,b)
    print("PASS 20 potion uses and refreshes")
