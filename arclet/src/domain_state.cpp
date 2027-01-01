#include "domain/game.h"
#include "domain/slime.h"
#include "domain/creeper.h"
#include "domain/chests.h"
#include "domain/food.h"
#include "domain/level_features.h"
#include "domain/state.h"

struct StatePlacement {};
inline void *operator new(__SIZE_TYPE__,void *address,StatePlacement) noexcept {return address;}
namespace play {
TargetBody Game::body(unsigned index) {
    if (index >= 4)
        return {};
    if (index == activeActor)
        return {&s.x, &s.y, &s.depth, &s.hp, &s.armor, &s.home, &s.fishingLine,s.items,s.wear,&s.archery,&s.heldLamp,&s.pixelX,&s.pixelY,&s.pack};
    return peers[index];
}

bool valid(const State &s) {
    if (s.pixelX < -8 || s.pixelX > 7 || s.pixelY < -8 || s.pixelY > 7) return false;
    if(!s.effects.valid() || !recovery::valid(s.graves))return false;
    if(!s.recoverOnDeath)for(const auto &m:s.graves.markers)if(m.open)return false;
    if (!validLamps(s.lamps) || s.heldLamp>Lamp::Gold || (s.generator!=1 && !seeded(s.generator)) || (s.generator==1 && s.seedHigh) || !validHome(s.home) || s.bedVotes>15 || s.version != 3 || s.layout > 1 || !fishing::validLine(s.fishingLine) || !validArchery(s.archery) || !validArmor(s.armor) ||
        s.count > MAX_EDITS || !validLayer(s.depth) || !validVitality(s.hearts, s.hp) || s.hunger > 10 ||
        s.stamina > 10 || (s.dx * s.dx + s.dy * s.dy) != 1)
        return false;
    for (unsigned i = 0; i < s.count; i++)
        if (!validLayer(s.edits[i].depth) || (s.edits[i].tile==legacyempty || s.edits[i].tile >= TILE_COUNT || (s.edits[i].tile >= woodlamp && s.edits[i].tile <= goldlamp)))
            return false;
    for (int i = 0; i < ITEM_COUNT; i++)
        if (s.wear[i] && (!s.items[i] || s.wear[i] >= wearLimit(Item(i))))
            return false;
    for (auto &m : s.mobs)
        if (!validLayer(m.depth) || m.kind > Creeper || m.hp > (m.kind==Creeper ? 20*creeperRank(m.depth)*creeperRank(m.depth):20) || !validMobClock(m))
            return false;
    for(const auto &p:s.enemyShots) if(p.life && (!validArchery({0,p}) || p.level!=1))return false;
    return validVillageState(s) && validPatches(s.patches) && validChests(s) && validWizard(s.wizard) && validPlots(s) && validKnight(s.knight) && (s.knight.phase==KnightPhase::Statue || s.wizard.defeated());
}

int findEdit(const State &s, int x, int y, int d) {
    for (int i = s.count; i--;)
        if (s.edits[i].x == x && s.edits[i].y == y && s.edits[i].depth == d)
            return i;
    return -1;
}

bool set(State &s, int x, int y, int d, Tile t) {
    int i = findEdit(s, x, y, d);
    if (i >= 0 && s.edits[i].tile == chesttile && t != chesttile)
        return false; // never discard stored items
    if (i>=0 && hasPlot(s.edits[i].tile) && s.edits[i].tile!=t) return false;
    if (i < 0) {
        if (s.count >= MAX_EDITS)
            return false;
        i = s.count++;
    }
    s.edits[i] = {int16_t(x), int16_t(y), uint8_t(d), t};
    return true;
}

unsigned random(State &s, unsigned bound) {
    uint32_t a = s.rng;
    a ^= a << 13;
    a ^= a >> 17;
    a ^= a << 5;
    s.rng = a;
    return a % bound;
}

bool Game::startSeeded(uint64_t seed,unsigned generator) {
    if(!seeded(generator))return false;
    start(uint32_t(seed));
    s.generator=generator;
    s.seedHigh=uint32_t(seed>>32);
    s.rng=(s.seed ^ s.seedHigh)|1u;
    return true;
}

void Game::start(uint32_t seed) {
    for (auto &flags : earned) flags=0;
    window = sharedWindows = nullptr;
    fileBacked = false;
    for (auto &ticks : liveTicks) ticks = 0;
    activeActor=0;for(auto &p:peers)p={};
    otherHallPlayers=false;
    // Construct in place. A second full State would exhaust Mono DRAM.
    new (&s,StatePlacement{}) State{};
    s.version = 3;
    s.seed = seed;
    s.rng = seed | 1;
    s.hp = 10;
    s.stamina = s.hunger = 10;
    s.dy = 1;
    cache.clear();
    s.layout=1; // keep all changed-tile capacity for the player
    s.mobs[0] = {-2, 0, 0, 0, 3};
    dirty = true;
}
} // namespace play
