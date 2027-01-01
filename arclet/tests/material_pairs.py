"""Java FloorTile and WoolTile with a recording level and survival player."""
from native_build import source_args,SRC
from pathlib import Path
import tempfile,subprocess,re,sys
sys.path.insert(0,str(SRC.parent/'tools'))
from mechanics import method,J
def interact(name):
    code=method('level/tile/'+name+'.java','public boolean interact(')
    return re.sub(r'AdvancementElement\..*?;','',code,flags=re.S)
src="""class Cases {
enum ToolType{Pickaxe,Axe,Shears}
enum Material{Stone,Wood,Obsidian,LavaStone;ToolType getRequiredTool(){return this==Wood?ToolType.Axe:ToolType.Pickaxe;}}
static class Direction{}
static class Item{String name;}
static class ToolItem extends Item{ToolType type;int level,wear;boolean payDurability(){wear++;return true;}}
static class Items{static Item get(String s){Item i=new Item();i.name=s;return i;}}
static class Tiles{static String get(String s){return s;}}
static class Sound{static void play(String s){}}
static class Level{int depth;String tile="-",drop="-";
 int getData(int x,int y){return 0;}
 void setTile(int x,int y,String t){tile=t;}
 void dropItem(int x,int y,Item i){drop=i.name.toLowerCase().replace(" ","");}}
static class Player{int stamina=10;boolean payStamina(int cost){stamina-=Math.max(0,cost);return true;}}
static class Floor{Material type;FLOOR}
enum Ornament{ORNATE_WOOD,ORNATE_STONE,ORNATE_OBSIDIAN,LAVA_STONE}
static class Decor{Material mType; Ornament thisType; DECOR}
static class Raw{Material type; RAW}
static class Wool{String name="Red Wool";WOOL}
public static void main(String[] args){
 for(int i=0;i<7;i++)for(int depth=0;depth<=1;depth++)for(int tier=0;tier<5;tier++){
  Player p=new Player();Level l=new Level();l.depth=depth;ToolItem tool=new ToolItem();
  Floor f=new Floor();f.type=i==2?Material.Wood:i==3?Material.Obsidian:Material.Stone;
  tool.level=i==4?0:tier;tool.type=i==4?ToolType.Shears:f.type.getRequiredTool();
  Decor o=new Decor();o.mType=f.type;o.thisType=i==1?Ornament.ORNATE_STONE:i==2?Ornament.ORNATE_WOOD:Ornament.ORNATE_OBSIDIAN;
  Raw r=new Raw();r.type=Material.Obsidian;
  if(i>=5)f.type=Material.Obsidian;
  boolean used=(i==1 || i==2 || i==5)?o.interact(l,0,1,p,tool,null):i==3?r.interact(l,0,1,p,tool,null):i==4?new Wool().interact(l,0,1,p,tool,null):f.interact(l,0,1,p,tool,null);
  System.out.println((used?1:0)+" "+p.stamina+" "+tool.wear+" "+l.tile+" "+l.drop);
 }
}
}""".replace('FLOOR',interact('FloorTile')).replace('WOOL',interact('WoolTile')).replace('DECOR',interact('DecorTile')).replace('RAW',interact('MaterialTile'))
cpp=r'''#include "domain/game.h"
#include <cstdio>
using namespace play;
int main(){
 Tile tiles[]={stonebricktile,ornatestonetile,ornatewoodtile,rawobsidian,redwooltile,ornateobsidian,obsidian};
 for(int i=0;i<7;i++)for(int d=0;d<2;d++)for(int tier=0;tier<5;tier++){
  Game g{};g.start(256);
  auto &s=g.s;
  s.depth=d?Sky:Surface;
  set(s,0,1,s.depth,tiles[i]);
  Item id=Ishears;
  if(i!=4)for(int j=0;j<ITEM_COUNT;j++)if(gear(Item(j)).t==(i==2?rules::Axe:rules::Pickaxe) && gear(Item(j)).level==tier)id=Item(j);
  give(s,id,1);equipSlot(s,0);
  bool ok=g.useItem(id);
  Tile t=g.tile(0,1,s.depth);
  printf("%d %d %d %s %s\n",ok,s.stamina,s.wear[id],t==cloud?"Cloud":t==hole?"Hole":"-",s.ground.count?names[s.ground.entries[0].stack.item]:"-");
 }
}'''
with tempfile.TemporaryDirectory() as work:
    p=Path(work)
    (p/'Cases.java').write_text(src)
    (p/'port.cpp').write_text(cpp)
    subprocess.run(['c++','-std=c++17','-O1',*source_args(),'port.cpp','-o','port'],cwd=p,check=True)
    ref=subprocess.check_output(['java','Cases.java'],cwd=p,text=True).splitlines()
    native=subprocess.check_output(['./port'],cwd=p,text=True).splitlines()
    assert len(ref)==len(native)==70
    for i,(a,b) in enumerate(zip(ref,native)): assert a==b,(i,a,b)
    print("PASS 70 material interactions, tool wear, stamina, drops and substrate")
