"""Extract the pinned four registry entries AND TileItem.interactOn; presentation side effects are sinks."""
import re
from mechanics import method
from rules import J
def source():
    registry=(J/"item/TileItem.java").read_text()
    ground=re.search(r'String\[\] solidTiles = \{[^}]+\};',registry)[0]
    entries="\n".join(line for line in registry.splitlines() if
        any(('new TileItem("'+key+'"') in line for key in ("Plank","Plank Wall","Wood Door","Wood Fence")))
    assert entries.count("items.add(")==4
    src="""import java.util.*;class WoodPlacement{
    static final List<String> names=List.of("HOLE","WATER","CLOUD","WOOD PLANKS","GRASS","DIRT","SAND","RAW OBSIDIAN","OBSIDIAN","ORNATE OBSIDIAN","ASHED DIRT","LAVA","ROCK","WOOD WALL","WOOD DOOR","WOOD FENCE");
    static class Game{static List<String> notifications=new ArrayList<>();static boolean isMode(String n){return false;}}
    static class Localization{static String getLocalized(String...s){return s[0];}}static class Sound{static void play(String n){}}
    static class Logger{static Logger tag(String n){return new Logger();}void debug(String s,Object...a){}}
    static class Player{}static class Direction{}enum SpriteType{Item}static class LinkedSprite{LinkedSprite(SpriteType s,String n){}}
    static class Tile{String name;int id;Tile(String s){name=s.toUpperCase(Locale.ROOT);id=names.indexOf(name);} MATCH }
    static class Tiles{static String getName(String n){return n;}}
    static class Level{Tile value;int data,depth;int getData(int x,int y){return data;}Tile getTile(int x,int y){return value;}
       void setTile(int x,int y,Tile t,int d){value=t;data=d;}}
    static class AdvancementElement{static class AdvancementTrigger{static class PlacedTileTrigger{
      static PlacedTileTrigger INSTANCE=new PlacedTileTrigger();void trigger(Object e){}
      static class PlacedTileTriggerConditionHandler{static class PlacedTileTriggerConditions{PlacedTileTriggerConditions(Object...a){}}}
    }}}
    interface Getter{int read(Tile model,Tile target,Level l,int x,int y,Player p,Direction d);}
    static class TileModel{String tile; Getter get;TileModel(String n){this(n,(m,t,l,x,y,p,d)->0);}
      TileModel(String n,Getter g){tile=n.toUpperCase(Locale.ROOT);get=g;}static Tile getTile(TileModel m){return new Tile(m.tile);}
      static int getTileData(TileModel m,Tile model,Tile target,Level l,int x,int y,Player p,Direction d){return m.get.read(model,target,l,x,y,p,d);}}
    static class Base{int count=2; STACK }
    static class TileItem extends Base{TileModel model;List<String> validTiles=new ArrayList<>();TileItem(String n,LinkedSprite s,TileModel m,String...tiles){
      model=m;for(String name:tiles)validTiles.add(name.toUpperCase(Locale.ROOT));} USE }
    public static void main(String[] args){GROUND Getter placeOverWithID=(m,target,l,x,y,p,d)->target.id;List<TileItem> items=new ArrayList<>();ENTRIES
      try(var sc=new Scanner(System.in)){while(sc.hasNextInt()){int idx=sc.nextInt(),base=sc.nextInt();var item=items.get(idx);item.count=2;var l=new Level();l.value=new Tile(names.get(base));
        boolean ok=item.interactOn(l.value,l,0,1,new Player(),new Direction());int covered=ok&&l.value.id==15?l.data:-1;
        System.out.println((ok?1:0)+" "+l.value.id+" "+item.count+" "+covered);}}}}"""
    return (src.replace(" MATCH ",method("level/tile/Tile.java","public boolean matches(int thisData, String tileInfo)"))
        .replace(" STACK ",method("item/StackableItem.java","protected boolean interactOn(boolean subClassSuccess)"))
        .replace(" USE ",method("item/TileItem.java","public boolean interactOn(Tile tile, Level level, int xt, int yt, Player player, Direction attackDir)"))
        .replace("GROUND",ground).replace("ENTRIES",entries))
