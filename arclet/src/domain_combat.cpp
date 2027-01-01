#include "domain/game.h"
#include "domain/level_random.h"
#include "domain/landscape.h"
#include "domain/husbandry.h"
#include "domain/food.h"
#include "domain/daylight.h"
#include "domain/skeleton.h"
#include "domain/zombie.h"
#include "domain/slime.h"
#include "domain/creeper.h"
#include "domain/targets.h"

namespace play {
ChunkAddress::ChunkAddress(int tx, int ty) {
    // Dividing a negative tile position must round down at the seam.
    x = tx / Side - (tx % Side < 0);
    y = ty / Side - (ty % Side < 0);
    index = (ty-y*Side)*Side + (tx-x*Side);
}

void advanceDistant(Mob &m, unsigned ticks) {
    m.hurtTime = ticks < m.hurtTime ? m.hurtTime-ticks : 0;
    if (m.kind == Skeleton)
        m.kindClock = ticks < m.kindClock ? m.kindClock-ticks : 0;
}

Mob *Game::mob(int x, int y) {
    for (auto &m : s.mobs)
        if (m.hp && m.depth == s.depth && m.x == x && m.y == y)
            return &m;
    return nullptr;
}

namespace {
// An entirely off-floor, full pool must not permanently empty a new floor. Only recycle
// on successful spawning. Never discard an observed creature, or a lit Creeper's clock.
Mob *unobservedSpawnSlot(Game &game) {
    auto &s = game.s;
    for (const auto &m : s.mobs)
        if (!m.hp || m.depth == s.depth)
            return nullptr;
    for (auto &m : s.mobs) {
        if (m.kind == Creeper && m.kindClock)
            continue;
        bool observed = false;
        for (unsigned i = 0; i < 4; ++i) {
            auto a = game.body(i);
            if (a.x && *a.depth == m.depth)
                observed = true;
        }
        if (!observed)
            return &m;
    }
    return nullptr;
}
}
void advanceVitals(uint32_t turn, uint8_t &stamina, uint8_t &hunger, uint8_t &hp, uint8_t hearts) {
    if (turn % 10 == 0 && stamina < 10) ++stamina;
    if (turn % 84000 == 0 && hunger) --hunger;
    if (turn % 120 == 0 && hunger > 5 && hp < healthCeiling(hearts)) {
        rules::Combat v{int(hp), 0, 0, 0, false};
        rules::heal(v, 1, healthCeiling(hearts));
        hp = v.hp;
    }
}

// Mob.move resolves the two axes separately, at one world pixel per odd tick.
static bool animalStep(Game &g,Mob &m,int dx,int dy) {
    int x=m.x*16+8+m.offsetX()+dx, y=m.y*16+8+m.offsetY()+dy;
    if ((dx && ((x+dx*4)>>4)!=((x+dx*3)>>4)) ||
        (dy && ((y+dy*3)>>4)!=((y+dy*2)>>4))) {
        for(int j=(y-3)>>4;j<=((y+3)>>4);++j)
            for(int i=(x-4)>>4;i<=((x+4)>>4);++i)
                if(!pass(g.tile(i,j,m.depth),false))return false;
    }
    auto touches=[&](int px,int py) {
        return unsigned(x-px+8)<=16 && unsigned(y-py+6)<=12 &&
            (unsigned(x-dx-px+8)>16 || unsigned(y-dy-py+6)>12);
    };
    auto &s=g.s;
    if(touches(s.x*16+8+s.pixelX,s.y*16+8+s.pixelY))return false;
    for(auto &p:g.peers) if(p.depth && *p.depth==m.depth &&
        touches(*p.x*16+8+(p.pixelX?*p.pixelX:0),*p.y*16+8+(p.pixelY?*p.pixelY:0)))return false;
    for(auto &other:s.mobs) if(&other!=&m && other.hp && other.depth==m.depth &&
        touches(other.x*16+8+other.offsetX(),other.y*16+8+other.offsetY()))return false;
    m.x=x>>4; m.y=y>>4;
    m.slimeHeading=uint8_t(((x-8)&15)|(((y-8)&15)<<4));
    return true;
}
static void animalTick(Game &g,Mob &m,unsigned index) {
    auto &s=g.s;
    // Mob.tick consumes knockback before Mob.move tests hurtTime. For a
    // normal six-count hit the ten-tick immunity blocks all six attempts.
    m.kx-=(m.kx>0)-(m.kx<0);
    m.ky-=(m.ky>0)-(m.ky<0);
    unsigned dir=m.gait()>>4, phase=m.gait()&15;
    if((s.turn&1) && dir && !m.hurtTime) {
        int dx=int(dir%3)-1,dy=int(dir/3)-1;
        if(dir==4)dx=dy=-1; // code zero is idle, four replaces (-1,-1)
        bool moved=dx && animalStep(g,m,dx,0);
        if(dy)moved=animalStep(g,m,0,dy)||moved;
        if(!moved)dir=0;
        phase=(phase+1)&15;
    }
    // A repeatable independent tape keeps animal decisions out of the loot RNG.
    LevelRandom rng((uint64_t(s.seed)<<32) ^ (uint64_t(s.turn)*2654435761ULL) ^ (index*65537u));
    if(rng.bound(40)==0) {
        if(!dir)rng.bound(5); // PassiveMob.randomizeWalkDir(true) evaluates the idle roll first.
        int dx=rng.bound(3)-1; dx*=rng.bound(2);
        int dy=rng.bound(3)-1; dy*=rng.bound(2);
        dir=unsigned((dy+1)*3+dx+1);
        if(dir==4)dir=0;
        else if(!dir)dir=4;
    }
    m.slimeWander=uint8_t((dir<<4)|phase);
}
void Game::tick() {
    ++s.turn;
    s.effects.advance(s.hp);
    unsigned floors = 1u << s.depth;
    for (auto &peer : peers) if (peer.depth) floors |= 1u << *peer.depth;
    if (s.ground.count || s.ground.waiting) tickDrops(*this,floors);
    if (fileBacked)
        for (unsigned d=0; d<=KnightHall; ++d)
            if (floors & (1u<<d)) ++liveTicks[d];
    for (auto &m : s.mobs)
        if (m.hurtTime && (floors & (1u<<m.depth))) --m.hurtTime;
    for(auto &m:s.mobs) if(m.hp && m.passive() && m.depth==s.depth)
        animalTick(*this,m,unsigned(&m-s.mobs));
    dirty = true;
    expireRestAtDawn(*this);
    advanceVitals(s.turn, s.stamina, s.hunger, s.hp, s.hearts);
    tickCharges(*this,floors);
    tickPlots(*this);
    // Existing combat integrators consume four simulation ticks per call.
    if (s.turn % 4) return;
    s.armor.invuln=s.armor.invuln>4?s.armor.invuln-4:0;
    for(auto &peer:peers)if(peer.armor) {auto &v=peer.armor->invuln;v=v>4?v-4:0;}
    tickFishing(*this);
    tickExcavation(*this);
    if ((s.turn / 4) % 25 == 0 && s.damage) {
        int damaged = s.damage;
        rules::recover(damaged);
        s.damage = damaged;
    }
    if (s.depth!=KnightHall && (s.turn / 4) % 24 == 0) {
        Mob *recycle = fileBacked ? nullptr : unobservedSpawnSlot(*this);
        for (auto &m : s.mobs) {
            if (!fileBacked && m.hp && m.depth == s.depth &&
                ((m.x - s.x) * (int64_t(m.x) - s.x) + (m.y - s.y) * (int64_t(m.y) - s.y)) > 400) {
                int64_t closest;
                bool sharedTarget = m.kind == Slime || m.kind == Creeper;
                bool burning = m.kind == Creeper && m.kindClock;
                if (!burning && (!sharedTarget || nearestJoined(*this,m,closest)<0 || closest>400*256))
                    m.hp=0;
            }
            if (!m.hp || &m==recycle) {
                int x = s.x + int(random(s, 13)) - 6, y = s.y + int(random(s, 9)) - 4;
                if ((x != s.x || y != s.y) && traversable(x, y) && !mob(x, y)) {
                    bool hostile = canSpawnHostile(s,x,y);
                    if(!hostile && s.depth!=Surface)break;
                    uint8_t k = hostile ? pickHostile(s) : (random(s, 2) ? Pig : Cow);
                    if(k==Cow && (tile(x,y,Surface)==grass || tile(x,y,Surface)==flower) && world::mix(s.seed,x,y,0)%2==0)k=Sheep;
                    m = {int16_t(x), int16_t(y), s.depth, k, uint8_t(k == Cow ? 5 : k == Pig ? 3 : k==Sheep ? 8 : k==Skeleton ? 12 : k==Slime ? 2 : 6)};
                    if(k==Skeleton)m.kindClock=SkeletonDelay;
                    if(k==Creeper){auto r=creeperRank(m.depth);m.hp=20*r*r;}
                }
                break;
            }
        }
    }
    tickArrow(*this);
    tickSkeletons(*this);
    tickSlimes(*this);
    tickCreepers(*this);
    tickWizard(*this);
    tickKnight(*this);
    if ((s.turn / 4) % 3)
        return;
    for (auto &m : s.mobs) {
        if (!m.hp || m.depth != s.depth || m.kind==Slime || m.kind==Creeper)
            continue;
        if (m.kind==Skeleton) {moveSkeleton(*this,m);continue;}
        int dx = 0, dy = 0;
        if (m.kind == Pig || m.kind == Cow || m.kind==Sheep || m.kind==ClippedSheep) {
            grazeSheep(*this,m);
            continue;
        } else {
            int ax = s.x - m.x, ay = s.y - m.y;
            if ((ax < 0 ? -ax : ax) + (ay < 0 ? -ay : ay) == 1) {
                if((s.turn / 4)%9==0 && protectPlayer(*this,1))return;
                continue;
            }
            if (ax && (!ay || (s.turn / 4) % 2))
                dx = (ax > 0) - (ax < 0);
            else
                dy = (ay > 0) - (ay < 0);
        }
        int x = m.x + dx, y = m.y + dy;
        if ((x != s.x || y != s.y) && traversable(x, y) && !mob(x, y)) {
            m.x = x;
            m.y = y;
        }
    }
}

int Game::meleeDamage() {
    int baseRoll = random(s, 2), bonus = 0;
    Item weapon = best(rules::Claymore);
    if (weapon==ITEM_COUNT) weapon=best(rules::Sword);
    if (weapon == ITEM_COUNT)
        weapon = best(rules::Axe);
    if (weapon != ITEM_COUNT) {
        auto a = gear(weapon);
        int left = rules::maxDur(a.t, a.level) - s.wear[weapon];
        bonus =
            rules::attackBonus(a.t, a.level, left, false, true, random(s, rules::bonusBound(a.t, a.level)));
        finishWear(weapon, left);
    }
    return rules::playerDamage(baseRoll, bonus);
}

bool Game::strike(Mob &target) {
    if (!target.hp || !rewardRoom(s,4)) return false;
    damageMob(target, meleeDamage(), s.dx, s.dy);
    dirty = true;
    return true;
}
void Game::damageMob(Mob &target, int hit, int dx, int dy) {
    if (!target.hp || !rewardRoom(s,4))
        return;
    Mob *m = &target;
    rules::Combat v{m->hp, m->hurtTime, m->kx, m->ky, false};
    rules::doHurt(v, mobEntityDamage(hit), dx, dy);
    m->hp = v.hp < 0 ? 0 : v.hp;
    m->hurtTime = v.hurtTime;
    m->kx = v.kx;
    m->ky = v.ky;
    if (!m->passive() && v.hurtTime == 10 && v.kx + v.ky) {
        int mx = m->x + (v.kx > 0) - (v.kx < 0), my = m->y + (v.ky > 0) - (v.ky < 0);
        if (traversable(mx, my) && !mob(mx, my)) {
            m->x = mx;
            m->y = my;
        }
    }
    if (!m->hp && (m->kind == Pig || m->kind == Cow))
        collectAnimalLoot(s, *m, Difficulty::Normal);
    if (!m->hp && (m->kind==Sheep || m->kind==ClippedSheep))collectSheepLoot(s,*m);
    if (!m->hp && m->kind == Skeleton) collectSkeletonLoot(s);
    if (!m->hp && m->kind == Zombie) collectZombieLoot(s);
    if (!m->hp && m->kind == Creeper)
        give(s,Igunpowder,creeperLoot(m->kindClock!=0,Difficulty::Normal,{&s,[](void *ctx,unsigned n){return random(*static_cast<State*>(ctx),n);}}));
    if (!m->hp && m->kind == Slime)
        give(s, Islime, slimeDrops(Difficulty::Normal,false,{&s,[](void *ctx,unsigned n) {return random(*static_cast<State*>(ctx),n);}}));
    notice = m->hp ? Notice::Hit : Notice::Defeated;
}
} // namespace play
