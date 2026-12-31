"""Run upstream inventory, drop, recipe and open-floor ItemEntity code against the port."""
from pathlib import Path
import re, subprocess, sys, tempfile
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from mechanics import method,J
from native_build import source_args

inv='item/Inventory.java'
entity='entity/ItemEntity.java'
menu=(J/'screen/InventoryMenu.java').read_text()
drop=menu[menu.index('Item drop = invItem.copy();'):menu.index('if (holder.getLevel() != null)')]
def field(file,name):
    return re.search(r'int '+name+r' = \d+;', (J/file).read_text())[0]

java='''import java.util.*;
class Item { int count=1; String id="bench"; Item copy(){return new Item();} }
class StackableItem extends Item {
    MAX_COUNT
    StackableItem(String s,int n){id=s;count=n;}
    StackableItem copy(){return new StackableItem(id,count);}
    boolean stacksWith(Item i){return id.equals(i.id);}
}
class PowerGloveItem extends Item {}
class Logging {
    static Logging INVENTORY=new Logging();
    void warn(String s,Exception e){throw new AssertionError();}
    void info(String s){throw new AssertionError();}
}
class Game { static boolean isMode(String s){return false;} }
class Items { static Item get(String s){return new StackableItem(s,1);} }
class Entity { int x,y; Random random=new Random(); Entity(int a,int b){} }
class Sound { static void play(String s){} }
class ItemEntity extends Entity {
    double xa,ya,za,xx,yy,zz; int time,lifeTime; Item item;
    boolean removed; void remove(){removed=true;}
    void move(int dx,int dy){x+=dx;y+=dy;}
    CTOR
    TICK
}
class Player {
    Player inventory=this;
    Item activeItem;
    int score;
    void addScore(int n){score+=n;}
    PICKUP
    MAX_ITEM
    boolean unlimited=false,creativeInv=false;
    int x,y,selection;
    interface Action { void act(); }
    Action onStackUpdateListener;
    List<Item> items=new ArrayList<>(),ground=new ArrayList<>();
    void remove(int i){items.remove(i);}
    void removeSelectedEntry(){remove(selection);}
    void drop(int index,boolean dropOne){
        selection=index;
        Item invItem=items.get(index);
        DROP
        ground.add(drop);
    }
    ADD
    REMOVE
    int count(Item i){return items.stream().filter(v->i.id.equals(v.id)).mapToInt(v->v.count).sum();}
    void removeItems(Item i,int n){removeFromStack((StackableItem)i,n);}
    Player getInventory(){return this;}
    Player getLevel(){return this;}
    void dropItem(int x,int y,Item i){ground.add(i);}
    int amount=2;
    Map<String,Integer> costs=Map.of("wood",1);
    Item getProduct(){return Items.get("plank");}
    CAN_CRAFT
    CRAFT
    void dump(){
        for(Item i:items) System.out.print(i.id+i.count+" ");
        System.out.print("|");
        for(Item i:ground) System.out.print(i.id+i.count+" ");
        System.out.println();
    }
    public static void main(String[] args){
        Player p=new Player();
        for(int n:new int[]{98,107}){p.add(new StackableItem("wood",n));p.dump();}
        p.removeItems(Items.get("wood"),36);p.dump();
        p.drop(1,true);p.dump();
        p.drop(0,false);p.dump();
        p.craft(p);p.dump();
        p=new Player();
        p.add(new StackableItem("wood",2));
        for(int i=0;i<26;i++)p.add(new Item());
        for(int i=0;i<3;i++){p.craft(p);p.dump();}
        for(int capacity:new int[]{0,26}) {
            Player q=new Player();
            q.activeItem=new StackableItem("wood",97);
            q.add(new StackableItem("wood",94));
            for(int i=0;i<capacity;i++)q.add(new Item());
            ItemEntity drop=new ItemEntity(new StackableItem("wood",19),1032,1032);
            q.pickupItem(drop);
            System.out.println(q.activeItem.count+" "+q.count(Items.get("wood"))+" "+(drop.removed?0:drop.item.count));
        }
        for(int seed:new int[]{0,1,77,337,65519}){
            Entity.random.setSeed(seed);
            ItemEntity e=new ItemEntity(new Item(),1032,1032);
            for(int t=0;t<e.lifeTime;t++){
                if(t>0)e.tick();
                System.out.println(e.lifeTime+" "+e.x+" "+e.y+" "+(int)e.zz);
            }
        }
    }
}'''.replace('PICKUP',method('entity/mob/Player.java','public void pickupItem(')).replace('MAX_COUNT',field('item/StackableItem.java','maxCount')).replace(
    'MAX_ITEM',field(inv,'maxItem')).replace('DROP',drop).replace(
    'ADD',method(inv,'public @Nullable Item add(').replace('@Nullable ','')).replace(
    'REMOVE',method(inv,'private int removeFromStack(')).replace(
    'CAN_CRAFT',method('item/Recipe.java','private boolean getCanCraft(Player')).replace(
    'CRAFT',method('item/Recipe.java','public boolean craft(Player')).replace(
    'CTOR',method(entity,'public ItemEntity(Item item, int x, int y)')).replace(
    'TICK',method(entity,'public void tick()')).replace('Random random=', 'static Random random=')

cpp=r'''#include "domain/game.h"
#include <cstdio>
using namespace play;
void print(Stack x){
    printf("%s%u ",x.item==Iwood?"wood":x.item==Iplank?"plank":"bench",unsigned(x.qty));
}
void dump(State &s){
    for(int i=0;i<s.pack.count;i++) print(s.pack.slots[i]);
    printf("|");
    for(int i=0;i<s.ground.count;i++) print(s.ground.entries[i].stack);
    puts("");
}
int main(){
    State s{},full{};
    give(s,Iwood,98);dump(s);
    give(s,Iwood,107);dump(s);
    s.pack.remove(Iwood,36,false);s.items[Iwood]-=36;dump(s);
    discard(s,1,true);dump(s);
    discard(s,0,false);dump(s);
    craft(s,recipes[2]);dump(s);
    give(full,Iwood,2);give(full,Iworkbench,26);
    for(int i=0;i<3;i++){craft(full,recipes[2]);dump(full);}
    for(int capacity=0;capacity<=26;capacity+=26){
        Pack p{};
        p.hand={Iwood,97,0};p.add(Iwood,94);p.add(Iworkbench,capacity);
        unsigned left=p.add(Iwood,19,0,true);
        printf("%u %u %u\n",unsigned(p.hand.qty),p.total(Iwood)-p.hand.qty,left);
    }
    int seeds[]={0,1,77,337,65519};
    for(int seed:seeds){
        GroundItem d{};d.seed=seed;d.offset=136;d.initDuration();
        for(;d.age<d.lifetime();d.age++){
            auto p=dropPose(d);
            printf("%u %d %d %d\n",d.lifetime(),1024+p.x,1024+p.y,p.z);
        }
    }
}'''
with tempfile.TemporaryDirectory() as work:
    base=Path(work)
    (base/'Player.java').write_text(java)
    (base/'port.cpp').write_text(cpp)
    subprocess.run(['javac','Player.java'],cwd=base,check=True)
    subprocess.run(['c++','-std=c++17','-O1',*source_args(),'port.cpp','-o','port'],cwd=base,check=True)
    def lines(*args):
        return subprocess.check_output(args,cwd=base,text=True).splitlines()
    expected=lines('java','Player')
    actual=lines('./port')
    assert len(actual)==len(expected),(len(actual),len(expected))
    for i,(a,b) in enumerate(zip(actual,expected)):
        assert a==b,(i,a,b)
    print('PASS 9 ordered bag/ground comparisons, 2 pickup cases and',len(actual)-11,'Java open-floor throw frames')
