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

DropPose dropPose(const GroundItem &d) {
    LevelRandom rng(d.seed);
    double u,v;
    double scale=polarScale(polarPair(rng,u,v));
    double vx=u*scale*0.3,vy=v*scale*0.2,vz=rng.bound(1<<24)*(0.7/16777216.)+1;
    double x=(d.x+64)*16+(d.offset&15),y=(d.y+64)*16+(d.offset>>4),z=2;
    for (unsigned i=0;i<d.age;i++) {
        x+=vx; y+=vy; z+=vz;
        if (z<0) {
            z=0; vz*=-0.5; vx*=0.6; vy*=0.6;
            if (x+vx==x && y+vy==y && vz<0.15) break;
        }
        vz-=0.15;
    }
    return {int(x)-1024,int(y)-1024,int(z)};
}

bool dropAt(State &s,Stack stack) {
    if (!stack.qty || s.ground.count>=GroundSlots) return false;
    if (!s.rng) s.rng=1;
    int x,y;
    do {
        x=s.pixelX+8+int(random(s,11))-5;
        y=s.pixelY+8+int(random(s,11))-5;
    } while (unsigned(x)>15 || unsigned(y)>15);
    auto &d=s.ground.entries[s.ground.count++];
    d={stack,s.x,s.y,uint16_t(random(s,65520)),0,s.depth,uint8_t(x+16*y)};
    d.initDuration();
    return true;
}

void tickDrops(Game &g,unsigned floors) {
    auto &ground=g.s.ground;
    unsigned keep=0;
    for (unsigned i=0;i<ground.count;i++) {
        auto &d=ground.entries[i];
        if (floors&(1u<<d.depth)) {
            if (++d.age>=d.lifetime()) continue;
            if (d.age>30) {
                DropPose pos{};
                bool computed=false;
                for (unsigned j=0;j<4 && d.stack.qty;j++) {
                    auto b=g.body(j);
                    if (!b.pack || !b.hp || !*b.hp || *b.depth!=d.depth) continue;
                    int x=*b.x*16+8+*b.pixelX,y=*b.y*16+8+*b.pixelY;
                    if (!computed) { pos=dropPose(d); computed=true; }
                    if (unsigned(x-pos.x+6)>12 || unsigned(y-pos.y+5)>10) continue;
                    const auto id=d.stack.item;
                    if (!b.pack->sync(b.items,b.wear)) continue;
                    unsigned left=b.pack->add(id,d.stack.qty,d.stack.wear,true);
                    b.items[id]+=d.stack.qty-left;
                    b.wear[id]=b.pack->wearOf(id);
                    d.stack.qty=left;
                }
            }
        }
        if (d.stack.qty) ground.entries[keep++]=d;
    }
    ground.count=keep;
}
}
