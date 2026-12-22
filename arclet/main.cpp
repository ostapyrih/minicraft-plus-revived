// GPL-3.0. All rasterization and UI primitives belong to Arclet SDK.
#include <arclet/arclet.h>
#include <arclet/game_ui.h>
#include <stdio.h>
#include "art.h"
#include "game.h"
namespace {
using namespace play;
using namespace world;
Game game;
State loaded;
struct Screen {
 int mode=0,selection=0;
 static const ArcSprite& sprite(Tile t){
   static const ArcSprite* const a[]={&art::grass,&art::dirt,&art::water,&art::rock,&art::tree,&art::sand,&art::stairsdown,&art::ironore,&art::goldore,&art::gemore,&art::lava,&art::ashed,&art::lapis,&art::lavastone,&art::hardrock,&art::flower,&art::cactus,&art::cloud,&art::cloudcactus,&art::fall,&art::obsidian,&art::obsidianwall,&art::rawobsidian,&art::stairsup,&art::workbench,&art::floorplank,&art::wallplank,&art::door,&art::fence,&art::torch,&art::floorplank};static_assert(sizeof(a)/sizeof(*a)==TILE_COUNT);return *a[unsigned(t)];
 }
 void draw(){
  const auto&s=game.s;arc::clear(0);
  if(!mode){
   for(int row=0;row<7;row++)for(int col=0;col<16;col++){
    int x=s.x+col-8,y=s.y+row-3;auto t=game.tile(x,y,s.depth);
    auto&sp=sprite(t);arc::draw(sp,t==water||t==lava?(s.turn/4)%sp.frames:0,col*8,row*8);
   }
   for(auto&m:s.mobs){if(m.hp&&m.depth==s.depth){int x=(m.x-s.x+8)*8,y=(m.y-s.y+3)*8;
    if(x>=0&&x<128&&y>=0&&y<56)arc::draw(m.kind==0?art::pig:m.kind==1?art::zombie:art::slime,0,x,y);}}
   unsigned fr=s.dy>0?0:s.dy<0?1:2+(s.steps&1);unsigned flip=(s.dx<0||(!s.dx&&(s.steps&1)))?ARC_FLIP_X:0;
   arc::draw(art::hero,fr,64,24,flip);
   arc::game_ui::Painter ui(arc::sys());char hud[36];snprintf(hud,sizeof hud,"HP:%u  L:%d  W:%u",unsigned(s.hp),-int(s.depth),unsigned(s.items[Iwood]));ui.label({1,57,126,7},hud);
  }else{
   arc::game_ui::Painter ui(arc::sys());ui.label({0,0,128,8},mode==1?"CRAFT    > BAG":"BAG    < CRAFT");int n=mode==1?NR:int(ITEM_COUNT);int first=selection<2?0:selection-2;if(first+4>n)first=n-4;
   for(int j=first;j<first+4;j++){char line[45];if(mode==1){const auto&r=recipes[j];snprintf(line,sizeof line,"%s%s",names[r.out],craftable(s,r)&&(!r.station||game.station())?" +":"");}
    else snprintf(line,sizeof line,"%s %u",names[j],unsigned(s.items[j]));
    ui.button({1,10+(j-first)*9,126,9},line,j==selection);}
   ui.label({1,48,127,7},game.msg);ui.softkeys({0,56,128,8},"A:use","B:back");
  }
  arc::endFrame();
 }
 void input(){
  bool u=arc::repeat(ARC_BTN_UP),d=arc::repeat(ARC_BTN_DOWN),l=arc::repeat(ARC_BTN_LEFT),r=arc::repeat(ARC_BTN_RIGHT);
  if(arc::pressed(ARC_BTN_B)){mode=mode?0:1;selection=0;game.msg="A choose  <> tabs";return;}
  if(mode){
   if(l||r){mode=mode==1?2:1;selection=0;return;}
   int n=mode==1?NR:int(ITEM_COUNT);if(u||d)selection=(selection+(d?1:-1)+n)%n;
   if(arc::pressed(ARC_BTN_A)){
    if(mode==1)game.make(selection);else if(!game.useItem(Item(selection)))game.msg="Cannot use here";
   }
  }else{
   if(l||r||u||d){game.move(l?-1:r?1:0,(l||r)?0:u?-1:1);}
   if(arc::pressed(ARC_BTN_A))game.action();
  }
 }
};
}
extern "C" int game_main(const ArcSys*sys){
 if(arc::openCanvas(128,64,128,64)!=0)return -1;
 arc::frameRate(20);Screen screen;game.start();
 if(arc::saveRead("world1",loaded)&&valid(loaded)){game.s=loaded;game.cache.clear();game.dirty=false;}
 unsigned idle=0;
 while(arc::running()){arc::nextFrame();screen.input();screen.draw();
 if(game.dirty&&++idle>=20){if(arc::saveWrite("world1",game.s))game.dirty=false;else game.msg="Save failed";idle=0;}}
 if(game.dirty&&!arc::saveWrite("world1",game.s))return -2;
 return 0;
}
