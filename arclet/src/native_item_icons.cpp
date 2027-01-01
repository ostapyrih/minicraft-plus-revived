#include "adapters/screen.h"
#include "generated/itemart.h"
#include <arclet/arclet.h>

namespace handheld {
namespace {
static_assert(sizeof(itemart::masks)==ITEM_COUNT*8 && sizeof(itemart::pixels)==ITEM_COUNT*64);
// During gameplay the terrain, title and skins retain their palette ranges.
// Only the free tail is changed for items on the floor.
uint16_t indices[34];
unsigned used;
unsigned groundInk(uint16_t pixel) {
    for (unsigned i=0;i<used;i++) if (indices[i]==pixel) return 222+i;
    if (used==sizeof indices/sizeof indices[0]) {
        unsigned nearest=0,best=~0u;
        auto rgb=pixel;
        for (unsigned i=0;i<used;i++) {
            auto other=indices[i];
            int r=(rgb>>11)-(other>>11),g=((rgb>>5)&63)-((other>>5)&63),b=(rgb&31)-(other&31);
            unsigned distance=4*r*r+g*g+4*b*b;
            if (distance<best) { best=distance; nearest=i; }
        }
        return 222+nearest;
    }
    indices[used]=pixel;
    arc::sys().gfx->palette(222+used,1,&indices[used]);
    return 222+used++;
}
}

// Player.render uses two mirrored halves from hud.png, columns 3 and 4.
void Screen::swingDraw(int x,int y) {
    constexpr uint8_t masks[2][8]={{0,3,15,31,56,64,0,0},{0,32,16,24,28,12,14,14}};
    const int scale=mono?2:1;
    const int left=x+(swingX ? (swingX<0 ? -4 : 12) : 0)/scale;
    const int top=y+(swingY ? (swingY<0 ? -4 : 12) : 0)/scale;
    for(int row=0;row<8;++row) for(int col=0;col<8;++col) {
        if(!(masks[swingX!=0][row]&(128>>col)))continue;
        int i=swingX<0 ? 7-col : col;
        int j=swingY>0 ? 7-row : row;
        arc::pixel(left+i/scale,top+j/scale,7);
        arc::pixel(left+(swingX ? i : 15-i)/scale,top+(swingX ? 15-j : j)/scale,7);
    }
    if(swingItem!=ITEM_COUNT)
        icon(swingItem,x+cell/2-4+swingX*cell/2,y+cell/2-4+swingY*cell/2,true);
}

void Screen::iconColors(bool inventory) {
    used=0;
    if (mono || inventory==iconPalette) return;
    iconPalette=inventory;
    if (!inventory) palette(&arc::sys());
}
void Screen::icon(Item id,int x,int y,bool world) {
    unsigned base=16;
    if (!mono && !world) {
        base+=12*used++;
        arc::sys().gfx->palette(base,12,&itemart::palette[id*12]);
    }
    for (int j=0;j<8;j++) {
        unsigned mask=itemart::masks[id*8+j];
        for (int i=0;i<8;i++) {
            if (mono) {
                if (mask&(128>>i)) arc::pixel(x+i,y+j,7);
            } else {
                auto p=itemart::pixels[id*64+j*8+i];
                if (p) arc::pixel(x+i,y+j,world?groundInk(itemart::palette[id*12+p-1]):base+p-1);
            }
        }
    }
}
void Screen::placedSprite(Tile tile,int x,int y) {
    static_assert(sizeof(itemart::placedMasks)==8*(blasttile-stonebricktile));
    unsigned index=tile-stonebricktile;
    if(index>=blasttile-stonebricktile) return;
    if(mono) {
        for(int j=0;j<8;++j) {
            unsigned mask=itemart::placedMasks[index*8+j];
            for(int i=0;i<8;++i) arc::pixel(x+i,y+j,(mask&(128>>i))?7:0);
        }
        return;
    }
    for(unsigned j=0;j<256;++j) {
        auto p=itemart::placedPixels+160*index+(5*j)/8;
        unsigned color=((p[0] | p[1]<<8) >> ((5*j)%8)) & 31;
        if(color) arc::pixel(x+int(j%16),y+int(j/16),groundInk(itemart::placedColors[index*32+color]));
    }
}
void Screen::fabric(Item id,int x,int y,unsigned pattern) {
    // A stitched band leaves the head and directional animation unobscured.
    unsigned ink=mono?7:groundInk(itemart::palette[id*12]);
    int w=cell/2;
    for(int j=0;j<cell/4;++j) for(int i=0;i<w;++i)
        arc::pixel(x+cell/4+i,y+cell/2+j,mono && ((pattern>>(i%4))&1)==unsigned(j%2)?0:ink);
}
void Screen::groundDraw(int cx,int cy,int ox,int oy) {
    const auto &s=game.s;
    for (unsigned i=0;i<s.ground.count;i++) {
        auto &d=s.ground.entries[i];
        if (d.depth!=s.depth || (d.age+120u>=d.lifetime() && !(d.age/6%2))) continue;
        auto p=dropPose(d);
        int x=(cx-s.x)*cell-ox+p.x*cell/16-4;
        int y=(cy-s.y)*cell-oy+p.y*cell/16-4;
        if (x<=-8 || y<=-8 || x>=arc::width() || y>=arc::height()+16) continue;
        arc::line(x+1,y+5,x+6,y+5,0);
        y-=p.z*cell/16;
        if (mono) {
            const auto *mask=itemart::masks+d.stack.item*8;
            for (int j=0;j<8;j++) {
                unsigned halo=(mask[j]<<1)|(mask[j]>>1)|(j?mask[j-1]:0)|(j<7?mask[j+1]:0);
                for (int k=0;k<8;k++) if (halo&(128>>k)) arc::pixel(x+k,y+j,0);
            }
        }
        icon(d.stack.item,x,y,true);
    }
}
}
