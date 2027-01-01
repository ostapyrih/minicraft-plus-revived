"""Run upstream inventory, drop, recipe and tool serialization and ItemEntity code against the port."""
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

player=(J/'entity/mob/Player.java').read_text()
cancel=player[player.index('if (isFishing) {',player.index('Item drop = activeItem.copy();')):]
cancel=cancel[:cancel.index('}')+1]
java='''import java.util.*;
import java.util.function.*;
enum Fill { Empty,Water }
class BucketItem extends StackableItem {
    BucketItem(Fill f){super(f.name(),1);}
    EDIT_BUCKET
}
class Item { public String getData(){return id;} int count=1; String id="bench"; Item copy(){return new Item();} }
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
interface Action { void act(); }
class Rectangle {
    static final int CENTER_DIMS=0;
    int x,y,w,h;
    Rectangle(int x,int y,int w,int h,int kind){this.x=x-w/2;this.y=y-h/2;this.w=w;this.h=h;}
    int getLeft(){return x;} int getTop(){return y;}
    int getRight(){return x+w;} int getBottom(){return y+h;}
    INTERSECTS
}
class Entity {
    int x,y,xr,yr;
    Random random=new Random();
    Entity(int a,int b){xr=a;yr=b;}
    void touchedBy(Entity e){}
    BASE_SOLID
    BASE_BLOCKS
    BOUNDS
}
class Furniture extends Entity {
    Furniture(){super(3,2);}
    FURN_BLOCKS
}
class Contacts {
    Entity obstacle;
    List<Entity> getEntitiesInRect(Rectangle r) {
        return obstacle!=null && r.intersects(obstacle.getBounds())?List.of(obstacle):List.of();
    }
}
class Sound { static void play(String s){} }
class ItemEntity extends Entity {
    double xa,ya,za,xx,yy,zz; int time,lifeTime; Item item;
    boolean removed; void remove(){removed=true;}
    static boolean walls;
    MAX_FRONT
    int moveAxis(int at,int across,int delta) {
        if(!walls || delta==0)return at+delta;
        int dir=Integer.signum(delta);
        return calculateMaxFrontClosestTile(dir,delta,across-2,across+2,at+dir*2,
            (front,side)->front==64 && side==64)-dir*2;
    }
    Contacts level=new Contacts();
    ITEM_SOLID
    HITBOX
    void move(int dx,int dy){
        int sx=Integer.signum(dx),sy=Integer.signum(dy);
        if(dx!=0)moveByEntityHitBoxChecks(sx,x+sx*xr,moveAxis(x,y,dx)+sx*xr,()->x+sx,()->y,()->x+=sx,y-yr,y+yr,(a,b)->{},(a,b)->{});
        if(dy!=0)moveByEntityHitBoxChecks(sy,y+sy*yr,moveAxis(y,x,dy)+sy*yr,()->x,()->y+sy,()->y+=sy,x-xr,x+xr,(a,b)->{},(a,b)->{});
    }
    CTOR
    TICK
}
enum ToolType { Axe }
class Direction {}
class ToolItem extends Item {
    int dur;
    TOOL_DATA
    ToolType type=ToolType.Axe;
    int level=0,wear=0;
    boolean payDurability(){wear++;return true;}
    int getDamage(){return 10;}
}
class Level {
    int data=0,depth=0,wood=0,acorn=0,stone=0,coal=0;
    void add(Object o){}
    void setTile(int x,int y,int t){data=0;}
    void setData(int x,int y,int v){data=v;}
    int getData(int x,int y){return data;}
    // Supply identical controlled RNG draws at the game boundary.
    static class Rolls {
        int state=257;
        int nextInt(int n){
            state^=state<<13;state^=state>>>17;state^=state<<5;
            return Integer.remainderUnsigned(state,n);
        }
    }
    Rolls random=new Rolls();
    DROP_METHODS
    void add(ItemEntity e){
        if((e.x>>4)!=0 || (e.y>>4)!=2)throw new AssertionError();
        if(e.item.id.equals("Wood"))wood++;
        else if(e.item.id.equals("Acorn"))acorn++;
        else if(e.item.id.equals("Stone"))stone++;
        else if(e.item.id.equals("Coal"))coal++;
        else throw new AssertionError();
        random.nextInt(65520); // native launch seed
    }
}
class Color {static int RED;}
class SmashParticle {SmashParticle(int a,int b){}}
class TextParticle {TextParticle(String s,int a,int b,int c){}}
class Tiles {static int get(String s){return 0;}}
class AchievementsDisplay {static void setAchievement(String s,boolean b){}}
class AdvancementElement {
    static class AdvancementTrigger {
        static class ItemUsedOnTileTrigger {
            static ItemUsedOnTileTrigger INSTANCE=new ItemUsedOnTileTrigger();
            void trigger(Object value){}
            static class ItemUsedOnTileTriggerConditionHandler {
                static class ItemUsedOnTileTriggerConditions {
                    ItemUsedOnTileTriggerConditions(Object...args){}
                }
            }
        }
    }
}
class Settings {static String get(String s){return "normal";}}
class Rock {
    int damage;
    ROCK_HEALTH
    boolean dropCoal=false;
    Level.Rolls random=new Level.Rolls();
    ROCK_HURT
}
class Tree {
    Level.Rolls random;
    TREE_INTERACT
    TREE_HURT
}
class Player extends Entity {
    Player(){super(4,3);}
    boolean payStamina(int cost){return true;}
    boolean isFishing=true;
    int fishingTicks,maxFishingTicks;
    void dropRod(){ CANCEL_CAST }
    BAG_DATA
    ADD_OR_DROP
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
        Player saved=new Player();
        for(int wear:new int[]{0,7}){
            ToolItem pick=new ToolItem();
            pick.id="ironpickaxe";
            pick.dur=PICK_DUR*3-wear;
            saved.add(pick);
        }
        for(int i=2;i<27;i++)saved.add(new Item());
        String[] data=saved.getItemData().split(":");
        System.out.println(data.length+" "+data[0]+" "+data[1]);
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
        for(int n:new int[]{1,2}) {
            Player q=new Player();
            if(n==2) for(int j=0;j<27;j++)q.add(new Item());
            BucketItem b=new BucketItem(Fill.Empty);b.count=n;
            q.activeItem=b.editBucket(q,Fill.Water);
            System.out.println(q.activeItem.id+" "+q.activeItem.count+" "+q.ground.size());
        }
        p.dropRod();System.out.println(p.isFishing?1:0);
        Player full=new Player();
        for(int j=0;j<27;j++)full.add(new Item());
        for(int j=0;j<140;j++)full.tryAddToInvOrDrop(Items.get("wood"));
        System.out.println(full.ground.stream().mapToInt(i->i.count).sum());
        for(int j=140;j<180;j++)full.tryAddToInvOrDrop(Items.get("wood"));
        System.out.println(full.ground.size());
        for(boolean equipped:new boolean[]{false,true}){
            Level level=new Level();
            Tree tree=new Tree();tree.random=level.random;
            ToolItem axe=new ToolItem();
            for(int i=0;i<(equipped?1:5);i++){
                if(!tree.interact(level,0,2,p,equipped?axe:null,new Direction()))tree.hurt(level,0,2,4);
            }
            System.out.println(axe.wear+" "+level.wood+" "+level.acorn);
        }
        Level quarry=new Level();
        Rock rock=new Rock();
        for(int hit=0;hit<25;hit++)rock.hurt(quarry,0,2,2);
        System.out.println(quarry.stone+" "+quarry.coal);
        for(int mode=0;mode<4;mode++)for(int seed:new int[]{0,1,77,337,65519}){
            ItemEntity.walls=mode==1;
            Entity.random.setSeed(seed);
            ItemEntity e=new ItemEntity(new Item(),1032,1032);
            if(mode>=2)e.level.obstacle=mode==2?new Entity(4,3):new Furniture();
            for(int t=0;t<e.lifeTime;t++){
                if(mode>=2){
                    e.level.obstacle.x=t<7?1064:1048;
                    e.level.obstacle.y=1032;
                }
                if(t>0)e.tick();
                System.out.println(e.lifeTime+" "+e.x+" "+e.y+" "+(int)e.zz);
            }
        }
    }
}'''.replace('ROCK_HEALTH',field('level/tile/RockTile.java','maxHealth')).replace(
    'ROCK_HURT',method('level/tile/RockTile.java','public void hurt(Level level, int x, int y, int dmg)')).replace('TOOL_DATA',method('item/ToolItem.java','public String getData(')).replace(
    'BAG_DATA',method(inv,'public String getItemData(')).replace(
    'PICK_DUR',re.search(r'Pickaxe\(3, (\d+)\)',(J/'item/ToolType.java').read_text())[1]).replace('DROP_METHODS','\n'.join(method('level/Level.java',sig) for sig in (
    'public void dropItem(int x, int y, int mincount,','public void dropItem(int x, int y, int count,',
    'public void dropItem(int x, int y, Item...','public ItemEntity dropItem(int x, int y, Item i)'))).replace('TREE_INTERACT',method('level/tile/TreeTile.java','public boolean interact(')).replace(
    'TREE_HURT',method('level/tile/TreeTile.java','public void hurt(Level level, int x, int y, int dmg)')).replace('MAX_FRONT',method('level/Level.java','public static int calculateMaxFrontClosestTile(')).replace('EDIT_BUCKET',method('item/BucketItem.java','private BucketItem editBucket(').replace('private ','')).replace(
    'ADD_OR_DROP',method('entity/mob/Player.java','public void tryAddToInvOrDrop(').replace('@Nullable ','')).replace(
    'CANCEL_CAST',cancel).replace('PICKUP',method('entity/mob/Player.java','public void pickupItem(')).replace('MAX_COUNT',field('item/StackableItem.java','maxCount')).replace(
    'MAX_ITEM',field(inv,'maxItem')).replace('DROP',drop).replace(
    'ADD',method(inv,'public @Nullable Item add(').replace('@Nullable ','')).replace(
    'REMOVE',method(inv,'private int removeFromStack(')).replace(
    'CAN_CRAFT',method('item/Recipe.java','private boolean getCanCraft(Player')).replace(
    'CRAFT',method('item/Recipe.java','public boolean craft(Player')).replace(
    'CTOR',method(entity,'public ItemEntity(Item item, int x, int y)')).replace(
    'TICK',method(entity,'public void tick()')).replace('Random random=', 'static Random random=')

for key,file,sig in [
    ('INTERSECTS','gfx/Rectangle','public boolean intersects('),
    ('BASE_SOLID','entity/Entity','public boolean isSolid('),
    ('BASE_BLOCKS','entity/Entity','public boolean blocks('),
    ('BOUNDS','entity/Entity','protected Rectangle getBounds('),
    ('FURN_BLOCKS','entity/furniture/Furniture','public boolean blocks('),
    ('ITEM_SOLID','entity/ItemEntity','public boolean isSolid('),
    ('HITBOX','entity/Entity','protected boolean moveByEntityHitBoxChecks(')]:
    java=java.replace(key,method(file+'.java',sig))
cpp=r'''#include "coop/wire.h"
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
    coop::Session session{};
    session.open(256);
    if(!session.join(0,1)) return 5;
    auto &saved=session.g.s;
    give(saved,Iwood,2);
    equipSlot(saved,0);
    give(saved,Iironpickaxe,2);
    saved.pack.slots[1].wear=7;
    give(saved,Iworkbench,25);
    session.players[0].read(saved);
    uint8_t bytes[coop::MAX_IMAGE];
    coop::View loaded{};
    int size=coop::encode(session,bytes,sizeof bytes);
    if(!size || !coop::decode(bytes,size,loaded)) return 6;
    auto &bag=loaded.players[0].pack;
    if(bag.hand.qty!=2 || bag.hand.item!=Iwood) return 7;
    printf("%u",unsigned(bag.count));
    for(unsigned i=0;i<2;++i){
        auto slot=bag.slots[i];
        if(slot.item!=Iironpickaxe) return 8;
        printf(" ironpickaxe_%d",wearLimit(slot.item)-slot.wear);
    }
    puts("");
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
    for(int n=1;n<=2;n++){
        Game g{};g.start(256);
        auto &v=g.s;
        set(v,0,1,Surface,water);
        give(v,Iemptybucket,n);equipSlot(v,0);
        if(n==2) give(v,Iworkbench,27);
        g.useItem(Iemptybucket);v.pack.sync(v.items,v.wear);
        auto h=v.pack.hand;
        printf("%s %u %u\n",h.item==Iwaterbucket?"Water":"Empty",unsigned(h.qty),unsigned(v.ground.count));
    }
    Game angler{};angler.start(256);
    set(angler.s,0,1,Surface,water);
    give(angler.s,Iwoodfishingrod,1);equipSlot(angler.s,0);
    if(!angler.useItem(Iwoodfishingrod) || !angler.s.fishingLine.active) return 1;
    discard(angler.s,BagSlots,false);
    printf("%d\n",angler.s.fishingLine.active);
    State overflow{};give(overflow,Iworkbench,27);
    for(int j=0;j<140;j++)give(overflow,Iwood,1);
    int total=0;
    for(int j=0;j<overflow.ground.count;j++)total+=overflow.ground.entries[j].stack.qty;
    for(int j=0;j<overflow.ground.waiting;j++)total+=overflow.ground.pending[j].amount;
    printf("%d\n",total);
    for(int j=140;j<180;j++)give(overflow,Iwood,1);
    printf("%u\n",unsigned(overflow.ground.count));
    for(int equipped=0;equipped<2;equipped++){
        Game g{};g.start(256);
        if(!g.move(0,1))return 4;
        give(g.s,Iwoodaxe,1);
        if(equipped && !equipSlot(g.s,0))return 5;
        for(int i=0;i<(equipped?1:5);i++)g.action();
        int wood=0,acorn=0;
        if(g.s.items[Iwood] || g.s.items[Iacorn])return 6;
        for(unsigned j=0;j<g.s.ground.count;j++){
            auto &d=g.s.ground.entries[j];
            if(d.x!=0 || d.y!=2 || d.stack.qty!=1)return 7;
            wood+=d.stack.item==Iwood;acorn+=d.stack.item==Iacorn;
        }
        printf("%d %d %d\n",g.s.wear[Iwoodaxe],wood,acorn);
    }
    Game quarry{};
    quarry.start(256);
    if(!set(quarry.s,0,2,Surface,rock))return 9;
    for(int hit=0;hit<25;hit++)
        if(!quarry.harvest(rock,0,2,Surface))return 10;
    if(quarry.s.items[Istone] || quarry.s.items[Icoal])return 11;
    int stone=0,coal=0;
    for(unsigned j=0;j<quarry.s.ground.count;j++){
        auto &d=quarry.s.ground.entries[j];
        if(d.x!=0 || d.y!=2 || d.stack.qty!=1)return 12;
        stone+=d.stack.item==Istone;coal+=d.stack.item==Icoal;
    }
    printf("%d %d\n",stone,coal);
    int seeds[]={0,1,77,337,65519};
    for(int mode=0;mode<4;mode++)for(int seed:seeds){
        Game g{};g.start(256);
        g.s.x=10;
        for(int x=-5;x<=5;++x)for(int y=-5;y<=5;++y)
            if(!set(g.s,x,y,0,mode==1 && (x||y)?rock:grass))return 2;
        g.s.ground.count=1;
        auto &d=g.s.ground.entries[0];
        d.stack={Iwood,1,0};d.seed=seed;d.offset=136;d.initDuration();
        for(unsigned t=0;t<d.lifetime();t++){
            if(mode==2)g.s.mobs[0].x=t<7?2:1;
            if(mode==3 && (t==0 || t==7)){
                set(g.s,2,0,Surface,t?grass:workbench);
                if(t)set(g.s,1,0,Surface,workbench);
            }
            if(t)tickDrops(g,1);
            if(!g.s.ground.count)return 3;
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
    print('PASS full-bag tool persistence, 9 ordered bag/ground comparisons, 2 pickups, bucket exchanges, rod cancellation, overflow, rock loot, equipped vs stowed axe and',len(actual)-20,'Java throw frames with open floor, walls, moving mobs and furniture')
