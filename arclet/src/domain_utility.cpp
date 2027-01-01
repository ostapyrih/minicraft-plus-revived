#include "domain/game.h"
#include "domain/construction.h"
#include "domain/targets.h"

namespace play {
bool waterGround(Game &g,int x,int y) {
    auto &s=g.s;
    if(!s.pack.sync(s.items,s.wear)) return false;
    Tile t=g.tile(x,y,s.depth);
    auto &waterLeft=s.wear[Iwateringcan];
    if(t==water) waterLeft=1800;
    else if(!waterLeft) return false;
    else {
        --waterLeft;
        if(isCrop(t)) {
            for(auto &p:s.plots) if(p.anchor) {
                auto &e=s.edits[p.anchor-1];
                if(e.x==x && e.y==y && e.depth==s.depth && fertilization(p.data)<150)
                    p.data+=128;
            }
        } else if(t==grass || t==dirt) {
            if(t==grass && random(s,60)==0) set(s,x,y,s.depth,flower);
            bool found=false;
            for(int j=y-1;j<=y+1 && !found;++j) for(int i=x-1;i<=x+1;++i) {
                if(g.tile(i,j,s.depth)!=(t==grass?dirt:grass)) continue;
                if(random(s,t==grass?15:10)==0)
                    set(s,t==grass?i:x,t==grass?j:y,s.depth,grass);
                found=true;
                break;
            }
        }
    }
    s.pack.sync(s.items,s.wear);
    g.dirty=true;
    return true;
}

bool plantCharge(Game &g,int x,int y) {
    auto &s=g.s;
    Tile t=g.tile(x,y,s.depth);
    if(!pass(t,false) || hasPlot(t) || constructionOccupied(g,x,y) || t==stairsup || t==stairsdown)
        return false;
    for(auto &p:s.plots) if(!p.anchor) {
        if(!set(s,x,y,s.depth,tnttile)) return false;
        p={uint8_t(findEdit(s,x,y,s.depth)+1),0};
        --s.items[Itnt];
        g.dirty=true;
        return true;
    }
    return false;
}
bool ignite(Game &g,int x,int y) {
    auto &s=g.s;
    int index=findEdit(s,x,y,s.depth);
    if(index<0 || s.edits[index].tile!=tnttile) return false;
    for(auto &p:s.plots) if(p.anchor==index+1 && !p.data) {
        p.data=90;
        g.dirty=true;
        return true;
    }
    return false;
}
int blastDamage(int dx,int dy) {
    if(dx<-32 || dy<-32 || dx>32 || dy>32) return 0;
    int square=dx*dx+dy*dy;
    // Java truncates the signed falloff before adding one, even just beyond radius 32.
    float distance=square?32.f:0.f;
    if(square) for(int i=0;i<10;++i) distance=(distance+square/distance)*0.5f;
    int damage=int(75*(1-distance/32))+1;
    return damage>0?damage:0;
}
static void detonate(Game &g,Edit &at) {
    auto &s=g.s;
    for(unsigned i=0;i<4;i++) {
        auto body=g.body(i);
        if(!body.x || *body.depth!=at.depth) continue;
        int n=blastDamage((*body.x-at.x)*16+(body.pixelX?*body.pixelX:0),
                          (*body.y-at.y)*16+(body.pixelY?*body.pixelY:0));
        if(n) contactDamage(g,i,n);
    }
    for(auto &m:s.mobs) if(m.hp && m.depth==at.depth && !m.hurtTime) {
        int n=blastDamage((m.x-at.x)*16+m.offsetX(),(m.y-at.y)*16+m.offsetY());
        if(n) {m.hp=m.hp>n?m.hp-n:0;m.hurtTime=10;}
    }
    for(int y=at.y-1;y<=at.y+1;++y) for(int x=at.x-1;x<=at.x+1;++x) {
        if(x==at.x && y==at.y) continue;
        Tile t=g.tile(x,y,at.depth);
        switch(t) {
        case stairsup: case stairsdown: case hardrock: case obsidiandoor: case openobsidiandoor:
        case obsidian: case obsidianwall: case rawobsidian: case ornateobsidian:
        case chesttile: case tnttile: case blasttile: case blastcentertile: continue;
        default: break;
        }
        if(bedTile(t) || lampAt(s.lamps,x,y,at.depth)>=0) continue;
        int index=findEdit(s,x,y,at.depth);
        if(index>=0 && hasPlot(t)) {
            for(auto &p:s.plots) if(p.anchor==index+1) p={};
            s.edits[index].tile=blasttile;
        } else set(s,x,y,at.depth,blasttile);
    }
    at.tile=blastcentertile;
}
void tickCharges(Game &g,unsigned floors) {
    auto &s=g.s;
    // Decrement existing timers before chaining so order in the plot list
    // cannot shorten a secondary fuse.
    for(auto &p:s.plots) if(p.anchor && p.data) {
        auto &e=s.edits[p.anchor-1];
        if(!(floors&(1u<<e.depth))) continue;
        if(e.tile==tnttile) {
            if(!--p.data) {
                detonate(g,e);
                p.data=19;
            }
        } else if(e.tile==blastcentertile && !--p.data) {
            for(unsigned k=0;k<s.count;++k) {
                auto &v=s.edits[k];
                if(v.depth==e.depth && v.tile==blasttile && unsigned(v.x-e.x+1)<3 && unsigned(v.y-e.y+1)<3)
                    v.tile=e.depth==Sky?infinitefall:hole;
            }
            e.tile=e.depth==Sky?infinitefall:hole;
            p={};
        }
    }
    for(auto &p:s.plots) if(p.anchor && p.data==19) {
        auto &e=s.edits[p.anchor-1];
        if(e.tile!=blastcentertile || !(floors&(1u<<e.depth))) continue;
        for(auto &q:s.plots) if(q.anchor && !q.data) {
            auto &near=s.edits[q.anchor-1];
            if(near.tile==tnttile && near.depth==e.depth &&
               unsigned(near.x-e.x+2)<5 && unsigned(near.y-e.y+2)<5) q.data=30;
        }
    }
}
}
