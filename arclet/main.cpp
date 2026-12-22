// GPL-3.0. All rasterization and UI primitives belong to Arclet SDK.
#include <arclet/arclet.h>
#include <arclet/game_ui.h>
#include <stdio.h>
#include "art.h"
#include "colorart.h"
#include "legacy_save.h"
namespace {
using namespace play;
using namespace world;
Game game;
union LoadBuffer { State current; V1State old; };
LoadBuffer loaded;
struct Screen {
 int mode=0,selection=0;
 bool mono=true;int cell=8;
 const ArcSprite& sprite(Tile t){
   static const ArcSprite* const a[]={&art::grass,&art::dirt,&art::water,&art::rock,&art::tree,&art::sand,&art::stairsdown,&art::ironore,&art::goldore,&art::gemore,&art::lava,&art::ashed,&art::lapis,&art::lavastone,&art::hardrock,&art::flower,&art::cactus,&art::cloud,&art::cloudcactus,&art::fall,&art::obsidian,&art::obsidianwall,&art::rawobsidian,&art::stairsup,&art::workbench,&art::floorplank,&art::wallplank,&art::door,&art::fence,&art::torch,&art::floorplank};   static const ArcSprite* const colors[]={&colorart::grass,&colorart::dirt,&colorart::water,&colorart::rock,&colorart::tree,&colorart::sand,&colorart::stairsdown,&colorart::ironore,&colorart::goldore,&colorart::gemore,&colorart::lava,&colorart::ashed,&colorart::lapis,&colorart::lavastone,&colorart::hardrock,&colorart::flower,&colorart::cactus,&colorart::cloud,&colorart::cloudcactus,&colorart::fall,&colorart::obsidian,&colorart::obsidianwall,&colorart::rawobsidian,&colorart::stairsup,&colorart::workbench,&colorart::floorplank,&colorart::wallplank,&colorart::door,&colorart::fence,&colorart::torch,&colorart::floorplank};static_assert(sizeof(colors)==sizeof(a));static_assert(sizeof(a)/sizeof(*a)==TILE_COUNT);return *(mono?a[unsigned(t)]:colors[unsigned(t)]);
 }
 void draw(){
  const auto&s=game.s;arc::clear(0);int W=arc::width(),H=arc::height(),cols=W/cell,rows=(H-8)/cell,cx=cols/2,cy=rows/2;
  if(!mode){
   for(int row=0;row<rows;row++)for(int col=0;col<cols;col++){
    int x=s.x+col-cx,y=s.y+row-cy;auto t=game.tile(x,y,s.depth);
    auto&sp=sprite(t);arc::draw(sp,t==water||t==lava?(s.turn/4)%sp.frames:0,col*cell,row*cell);
   }
   for(auto&m:s.mobs){if(m.hp&&m.depth==s.depth){int x=(m.x-s.x+cx)*cell,y=(m.y-s.y+cy)*cell;
    if(x>=0&&x<W&&y>=0&&y<rows*cell)arc::draw(mono?(m.kind==0?art::pig:m.kind==1?art::zombie:art::slime):(m.kind==0?colorart::pig:m.kind==1?colorart::zombie:colorart::slime),0,x,y);}}
   unsigned fr=s.dy>0?0:s.dy<0?1:2+(s.steps&1);unsigned flip=(s.dx<0||(!s.dx&&(s.steps&1)))?ARC_FLIP_X:0;
   arc::draw(mono?art::hero:colorart::hero,fr,cx*cell,cy*cell,flip);
   arc::game_ui::Painter ui(arc::sys());char hud[36];snprintf(hud,sizeof hud,"HP:%u  L:%d  W:%u",unsigned(s.hp),-int(s.depth),unsigned(s.items[Iwood]));ui.label({1,H-7,W-2,7},hud);
  }else{
   arc::game_ui::Painter ui(arc::sys());ui.label({0,0,W,8},mode==1?"CRAFT    > BAG":"BAG    < CRAFT");int n=mode==1?NR:int(ITEM_COUNT);int first=selection<2?0:selection-2;if(first+4>n)first=n-4;
   for(int j=first;j<first+4;j++){char line[45];if(mode==1){const auto&r=recipes[j];snprintf(line,sizeof line,"%s%s",names[r.out],craftable(s,r)&&(!r.station||game.station())?" +":"");}
    else snprintf(line,sizeof line,"%s %u",names[j],unsigned(s.items[j]));
    ui.button({1,10+(j-first)*(mono?9:17),W-2,mono?9:17},line,j==selection);}
   ui.label({1,H-16,W-1,7},game.msg);ui.softkeys({0,H-8,W,8},"A:use","B:back");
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
 bool mono=arc::monoPanel();
 if(arc::openCanvas(mono?128:160,mono?64:120,mono?128:160,mono?64:120,1u<<(mono?ARC_CANVAS_INDEX4:ARC_CANVAS_INDEX8))!=0)return -1;
 if(!mono)sys->gfx->palette(16,sizeof(colorart::palette)/sizeof(*colorart::palette),colorart::palette);
 arc::frameRate(20);Screen screen;screen.mono=mono;screen.cell=mono?8:16;game.start();
 if(arc::saveRead("world2",loaded.current)&&valid(loaded.current)){game.s=loaded.current;game.cache.clear();game.dirty=false;}
 else if(arc::saveRead("world1",loaded.old)){State candidate{};if(migrate(loaded.old,candidate)){game.s=candidate;game.cache.clear();game.dirty=true;}}
 unsigned idle=0;
 while(arc::running()){arc::nextFrame();screen.input();screen.draw();
 if(game.dirty&&++idle>=20){if(arc::saveWrite("world2",game.s))game.dirty=false;else game.msg="Save failed";idle=0;}}
 if(game.dirty&&!arc::saveWrite("world2",game.s))return -2;
 return 0;
}
