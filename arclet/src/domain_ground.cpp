#include "domain/game.h"
#include "domain/level_random.h"
namespace play {
namespace {
// Marsaglia polar transform used by Random.nextGaussian. The native and
// freestanding WASM targets share this implementation without a libm import.
double polarScale(double r) {
    double x=r;
    int power=0;
    while (x<0.7071067811865476) { x*=2; ++power; }
    double v=(x-1)/(x+1),term=v,sum=v;
    for (int j=3;j<=25;j+=2) { term*=v*v; sum+=term/j; }
    double a=(power*0.6931471805599453-2*sum)*2/r;
    double root=1;
    while (root*root<a/4) root*=2;
    while (root*root>a*4) root*=0.5;
    for (int i=0;i<7;i++) root=(root+a/root)*0.5;
    return root;
}
double polarPair(LevelRandom &rng,double &u,double &v) {
    double r;
    do {
        u=2*rng.nextDouble()-1;
        v=2*rng.nextDouble()-1;
        r=u*u+v*v;
    } while (r>=1 || !r);
    return r;
}
}
void GroundItem::initDuration() {
    LevelRandom rng(seed);
    double u,v;
    polarPair(rng,u,v);
    rng.bound(1<<24);
    duration=rng.bound(70);
}

static DropPose trajectory(const GroundItem &d, DropPose *previous) {
    LevelRandom rng(d.seed);
    double u,v;
    double scale=polarScale(polarPair(rng,u,v));
    double vx=u*scale*0.3,vy=v*scale*0.2,vz=rng.bound(1<<24)*(0.7/16777216.)+1;
    double x=(d.x+64)*16+(d.offset&15),y=(d.y+64)*16+(d.offset>>4),z=2;
    for (unsigned i=0;i<d.age;i++) {
        if (previous && i+1==d.age) *previous={int(x)-1024,int(y)-1024,int(z)};
        x+=vx; y+=vy; z+=vz;
        if (z<0) {
            z=0; vz*=-0.5; vx*=0.6; vy*=0.6;
            if (x+vx==x && y+vy==y && vz<0.15) {
                if (previous && i+1<d.age) *previous={int(x)-1024,int(y)-1024,0};
                break;
            }
        }
        vz-=0.15;
    }
    return {int(x)-1024,int(y)-1024,int(z)};
}

DropPose dropPose(const GroundItem &d) {
    return trajectory(d,nullptr);
}

bool dropAt(State &s,Stack stack) {
    return spawnDrop(s,stack,s.x,s.y,s.depth,s.pixelX,s.pixelY);
}
bool spawnDrop(State &s,Stack stack,int tx,int ty,int depth,int px,int py) {
    if (!stack.qty || s.ground.count>=GroundSlots) return false;
    if (!s.rng) s.rng=1;
    int x,y;
    do {
        x=px+8+int(random(s,11))-5;
        y=py+8+int(random(s,11))-5;
    } while (unsigned(x)>15 || unsigned(y)>15);
    auto &d=s.ground.entries[s.ground.count++];
    d={stack,int16_t(tx),int16_t(ty),uint16_t(random(s,65520)),0,uint8_t(depth),uint8_t(x+16*y)};
    d.initDuration();
    return true;
}

namespace {
bool overlap(int dx,int dy) {
    return unsigned(dx+6)<=12 && unsigned(dy+5)<=10;
}
void pickup(TargetBody b,GroundItem &d) {
    if (!b.pack || !b.hp || !*b.hp || !b.pack->sync(b.items,b.wear)) return;
    auto id=d.stack.item;
    unsigned left=b.pack->add(id,d.stack.qty,d.stack.wear,true);
    b.items[id]+=d.stack.qty-left;
    b.wear[id]=b.pack->wearOf(id);
    d.stack.qty=left;
}
}
// Entity.moveByEntityHitBoxChecks excludes entities that were already inside.
void touchDrops(Game &g,int oldX,int oldY) {
    auto &s=g.s;
    auto &ground=s.ground;
    unsigned keep=0;
    for(unsigned i=0;i<ground.count;i++) {
        auto &d=ground.entries[i];
        if(d.depth==s.depth && d.age>30) {
            auto pos=dropPose(d);
            if(!overlap(oldX-pos.x,oldY-pos.y) &&
               overlap(s.x*16+8+s.pixelX-pos.x,s.y*16+8+s.pixelY-pos.y))
                pickup(g.body(g.activeActor),d);
        }
        if(d.stack.qty) ground.entries[keep++]=d;
    }
    ground.count=keep;
}

bool Ground::queue(Item item,unsigned amount,int x,int y,int depth) {
    for (unsigned i=0;i<waiting;i++) {
        auto &q=pending[i];
        if (q.item==item && q.x==x && q.y==y && q.depth==depth && amount<=65535u-q.amount) {
            q.amount+=amount;
            return true;
        }
    }
    if (waiting>=PendingSlots || amount>65535) return false;
    pending[waiting++]={int16_t(x),int16_t(y),uint16_t(amount),item,uint8_t(depth)};
    return true;
}

void tickDrops(Game &g,unsigned floors) {
    auto &ground=g.s.ground;
    unsigned keep=0;
    for (unsigned i=0;i<ground.count;i++) {
        auto &d=ground.entries[i];
        if (floors&(1u<<d.depth)) {
            if (++d.age>=d.lifetime()) continue;
            // The free trajectory plus an integer translation retains Java's
            // fractional velocity after an axis has been stopped by a tile.
            DropPose prev{};
            auto pos=trajectory(d,&prev);
            auto move=[&](int from,int to,int across,bool horizontal) {
                int step=to>from?1:-1;
                while (from!=to) {
                    int edge=from+step*2;
                    if ((edge>>4)!=((edge+step)>>4)) {
                        int t=(edge+step)>>4;
                        for(int k=(across-2)>>4;k<=((across+2)>>4);k++)
                            if (!pass(g.tile(horizontal?t:k,horizontal?k:t,d.depth),false)) return from;
                    }
                    from+=step;
                }
                return from;
            };
            int nx=move(prev.x,pos.x,prev.y,true),ny=move(prev.y,pos.y,nx,false);
            if (nx!=pos.x || ny!=pos.y) {
                int x=d.x*16+(d.offset&15)+nx-pos.x;
                int y=d.y*16+(d.offset>>4)+ny-pos.y;
                d.x=x>>4; d.y=y>>4;
                d.offset=(x&15)|((y&15)<<4);
                pos.x=nx; pos.y=ny;
            }
            if (d.age>30) {
                for (unsigned j=0;j<4 && d.stack.qty;j++) {
                    auto b=g.body(j);
                    if (!b.pack || !b.hp || !*b.hp || *b.depth!=d.depth) continue;
                    int x=*b.x*16+8+*b.pixelX,y=*b.y*16+8+*b.pixelY;
                    if (overlap(x-prev.x,y-prev.y)) continue;
                    if (overlap(x-pos.x,y-prev.y) || overlap(x-pos.x,y-pos.y)) pickup(b,d);
                }
            }
        }
        if (d.stack.qty) ground.entries[keep++]=d;
    }
    ground.count=keep;
    unsigned waiting=0;
    for (unsigned i=0;i<ground.waiting;i++) {
        auto q=ground.pending[i];
        while (q.amount && ground.count<GroundSlots && (floors&(1u<<q.depth))) {
            spawnDrop(g.s,{q.item,1,0},q.x,q.y,q.depth);
            --q.amount;
        }
        if (q.amount) ground.pending[waiting++]=q;
    }
    ground.waiting=waiting;
}
}
