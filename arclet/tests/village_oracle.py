"""Instrument the original Level.generateVillages, Structure stamps, Chest and Inventory operations.
Boundary shims are resource file loading, entity registration, initial world tile memory and visuals.
"""
from pathlib import Path
from mechanics import method
from rules import J
DATA=J.parents[1]/'resources/resources/data/chestloot/villagehouse.txt'
def build():
    st='level/Structure.java';source=(J/st).read_text()
    names=['villageHouseNormal','villageHouseTwoDoor','villageRuinedOverlay1','villageRuinedOverlay2']
    stamps=''
    for name in names:
        body=source[source.index(name+'.setData('):];stamps+=body[:body.index(');')+2]
    inv='item/Inventory.java'
    return '''import java.util.*;import java.io.*;import java.nio.file.*;import java.util.function.Consumer;
public class VillageOracle{
@interface Nullable{} @interface NotNull{}
static class Item {String n;Item(String s){n=s;}String getName(){return n;} Item copy(){return new Item(n);} }
static class PowerGloveItem extends Item{PowerGloveItem(){super("");}}
static class Logging{static final Logging INVENTORY=new Logging();void warn(String s,Exception e){throw new AssertionError(s);}}
static class StackableItem extends Item{int count=1,maxCount=100;StackableItem(String s){super(s);}
StackableItem copy(){var i=new StackableItem(n);i.count=count;return i;}'''+method('item/StackableItem.java','public boolean stacksWith(Item other)')+'''}
static String[] names={"book","gunpowder","torch","bread","wood","string","cloth","steak"};
static class Items{static Item get(String s){if(!Arrays.asList(names).contains(s))throw new AssertionError(s);return s.equals("book")?new Item(s):new StackableItem(s);}}
static class Inventory{List<Item> items=new ArrayList<>();int maxItem=27;boolean unlimited=false;
'''+''.join(method(inv,s) for s in ['public int invSize()','public List<Item> add(@NotNull Item item, int num)','public @Nullable Item add(@Nullable Item item)',
'public void tryAdd(Random random, int chance, Item item, int num, boolean allOrNothing)','public void tryAdd(Random random, int chance, @Nullable Item item, int num)'])+'''}
static class Load{static List<String>data;static List<String>loadFile(String path)throws IOException{if(!path.endsWith("/villagehouse.txt"))throw new AssertionError(path);return data;}}
static class CrashHandler{static class ErrorInfo{enum ErrorType{REPORT}; ErrorInfo(String s,ErrorType t,String msg){}}
static void errorHandle(Exception e,ErrorInfo i){throw new AssertionError(e);}}
static class Furniture{Furniture copy(){throw new AssertionError();}}
static class Chest extends Furniture{Inventory inventory=new Inventory();int x,y;
'''+method('entity/furniture/Chest.java','public void populateInvRandom(')+'''}
static class Tile{final int id;Tile(int i){id=i;}}
static class Tiles{static final Tile[] by=new Tile[256];
static {for(int i=0;i<256;++i)by[i]=new Tile(i);}
static Tile get(String s){return by[switch(s.toLowerCase(Locale.ROOT)){case "grass"->0;case "wood planks"->25;case "wood wall"->26;case "wood door"->27;default->throw new AssertionError(s); }];}}
static class Point{int x,y;}
static class Structure{HashSet<TilePoint> tiles=new HashSet<>();Map<Point,Furniture> furniture=new HashMap<>();
static Structure villageHouseNormal=new Structure(),villageHouseTwoDoor=new Structure(),villageRuinedOverlay1=new Structure(),villageRuinedOverlay2=new Structure();
static{'''+stamps+'}'+method(st,'static class TilePoint {')+method(st,'public void setTile(int x, int y, Tile tile)')+method(st,'public void setData(String keys, String data)')+method(st,'public void draw(Level level, int xt, int yt, Consumer<Furniture> furnitureHandler)')+'''
void draw(Level l,int x,int y){
if(this==villageHouseNormal||this==villageHouseTwoDoor)l.plans.add(new int[]{x,y,this==villageHouseTwoDoor?1:0,0});
else l.plans.get(l.plans.size()-1)[3]=this==villageRuinedOverlay2?1:0;
draw(l,x,y,f->{throw new AssertionError();});
}}
static class Level{int w=128,h=128;Random random;byte[] base=new byte[w*h],writes=new byte[144*144];
List<int[]> plans=new ArrayList<>();List<Chest> chests=new ArrayList<>();
Level(long seed){random=new Random(seed);Arrays.fill(writes,(byte)255);}
Tile getTile(int x,int y){int overlay=writes[(y+8)*144+x+8]&255;return Tiles.by[overlay==255?(base[y*128+x]&255):overlay];}
void setTile(int x,int y,Tile t){writes[(y+8)*144+x+8]=(byte)t.id;}
void add(Chest c,int px,int py){if((px&15)!=0||(py&15)!=0)throw new AssertionError();c.x=px>>4;c.y=py>>4;chests.add(c);}
void add(Furniture f,int x,int y,boolean tiles){throw new AssertionError();}
'''+method('level/Level.java','private void generateVillages()')+'''}
static void loot(DataOutputStream out,Inventory i)throws Exception{out.writeByte(i.items.size());for(Item item:i.items){out.writeByte(Arrays.asList(names).indexOf(item.n));out.writeByte(item instanceof StackableItem?((StackableItem)item).count:1);}}
public static void main(String[] args)throws Exception{Load.data=Files.readAllLines(Path.of(args[0]));
var in=new DataInputStream(new BufferedInputStream(System.in));var out=new DataOutputStream(new BufferedOutputStream(System.out));
for(;;){long seed;try{seed=in.readLong();}catch(EOFException end){break;}int mode=in.readUnsignedByte();
var l=new Level(seed);if(mode==1){Chest c=new Chest();c.populateInvRandom(l.random,"villagehouse",1);loot(out,c.inventory);}
else{in.readFully(l.base);l.generateVillages();out.writeByte(l.plans.size());for(int[] h:l.plans)for(int v:h)out.writeByte(v);
out.write(l.writes);out.writeByte(l.chests.size());for(Chest c:l.chests){out.writeByte(c.x);out.writeByte(c.y);loot(out,c.inventory);}}
out.writeLong(l.random.nextLong());}out.flush();}}'''
