#pragma once
#include "recovery.h"
#include "world.h"
#include "lantern.h"
#include "fishing.h"
#include "wizard.h"
#include "knight.h"
#include "armor.h"
#include "sleep.h"
#include "archery.h"
#include "terrain_deltas.h"
#include "health.h"
#include "village_containers.h"
#include "farming.h"
#include "../generated/recipes.h"
#include "interaction.h"
#include "inventory.h"
#include "tool_rules.h"
namespace play {
using namespace world;
// Resident working set. Saved world cells are streamed separately.
constexpr int MAX_EDITS = 192, MAX_MOBS = 16, NR = int(sizeof(recipes) / sizeof(Recipe));
struct Gear {
    rules::Tool t;
    int level;
};
Gear gear(Item i);
int wearLimit(Item);
struct Edit {
    int16_t x, y;
    uint8_t depth;
    Tile tile;
};
enum Creature : uint8_t { Pig = 0, Zombie = 1, Slime = 2, Cow = 3, Sheep=4, ClippedSheep=5, Skeleton=6, Creeper=7 };
struct Mob {
    int16_t x, y;
    uint8_t depth, kind, hp, hurtTime;
    int8_t kx, ky;
    uint8_t kindClock=0; // Skeleton: shot delay. Slime: encoded jump phase (0 is resting).
    // Shared two-byte movement record. Slimes use heading and wander time.
    // Passive mobs store signed tile offsets, then direction and stride phase.
    uint8_t slimeHeading=0, slimeWander=0;
    bool passive() const { return kind==Pig || kind==Cow || kind==Sheep || kind==ClippedSheep; }
    int offsetX() const { return passive() ? int((slimeHeading & 15)^8)-8 : 0; }
    int offsetY() const { return passive() ? int((slimeHeading >> 4)^8)-8 : 0; }
    bool touchesPlayer(int px,int py) const {
        return unsigned(x*16+8+offsetX()-px+8)<=16 && unsigned(y*16+8+offsetY()-py+6)<=12;
    }
    unsigned gait() const { return passive() ? slimeWander : 0; }
};
constexpr unsigned MAX_CHESTS = 5, CHEST_SLOTS = 27;
struct ChestStack {
    Item item{};
    uint16_t quantity = 0, wear = 0;
};
struct Chest {
    uint8_t anchor = 0;
    ChestStack slots[CHEST_SLOTS]{};
};
struct Effects {
    enum Kind { Speed, Light, Swim, Energy, Regen, Lava, Haste, Count };
    uint16_t ticks[Count]{};
    Item shirt=Iregclothes;
    uint8_t regenTick=0;
    bool active() const;
    bool valid() const;
    void advance(uint8_t &hp);
    unsigned remaining(Item) const;
};
struct State {
    Effects effects{};
    uint32_t version, seed, turn, rng;
    uint32_t seedHigh=0;
    uint8_t generator=1; // v1 is permanent for pre-v21 saves. Separate from starter-layout version.
    uint64_t fullSeed() const { return (uint64_t(seedHigh)<<32)|seed; }
    recovery::Ledger graves{};bool recoverOnDeath=false;
    HomeTile home{};
    Lamps lamps{};
    Lamp heldLamp=Lamp::None;
    uint8_t bedVotes=0;
    Armor armor{};
    Archery archery{};
    fishing::Line fishingLine{};
    uint8_t hearts=0;
    uint8_t layout=0; // 0 = existing explicit landmark edits, 1 = immutable seed-derived starter tiles
    int16_t x, y;
    int8_t dx, dy;
    uint8_t depth, hp;
    uint16_t items[ITEM_COUNT], wear[ITEM_COUNT], count;
    Pack pack{};
    Ground ground{};
    Edit edits[MAX_EDITS];
    TerrainPatches patches{};
    Chest chests[MAX_CHESTS]{};
    world::village::VillageLedger villages{};
    Mob mobs[MAX_MOBS];
    ArrowFlight enemyShots[2]{};
    Wizard wizard{};
    Knight knight{};
    Plot plots[MAX_PLOTS]{};
    int16_t hitX, hitY;
    int8_t pixelX = 0, pixelY = 0; // Relative to tile centre, -8 through +7.
    uint8_t hitD, damage, steps, hunger, stamina;

    // Player.getInteractionTile projects from (x, y-2), not the tile centre.
    int targetX() const { return x+((8+pixelX+12*dx)>>4); }
    int targetY() const { return y+((6+pixelY+12*dy)>>4); }
    bool inReach(int px,int py,int range=20) const {
        int ax=x*16+8+pixelX, ay=y*16+6+pixelY;
        int x0=ax+4*dx, x1=ax+range*dx+8*dy;
        int y0=ay+4*dy, y1=ay+range*dy+8*dx;
        return px+4>=(x0<x1?x0:x1) && px-4<=(x0>x1?x0:x1) &&
               py+3>=(y0<y1?y0:y1) && py-3<=(y0>y1?y0:y1);
    }
};
// In-memory bound; save and wire formats are explicit, not this struct layout.
static_assert(sizeof(State) <= 4096 + 4*(ITEM_COUNT-101) + sizeof(Pack) + sizeof(Ground), "small persistent state");
bool valid(const State &s);
bool craftable(const State &s, const Recipe &r);
bool craft(State &s, const Recipe &r);
bool rewardRoom(State &,unsigned stacks);
void give(State &s, Item i, int n);
int findEdit(const State &s, int x, int y, int d);
bool set(State &s, int x, int y, int d, Tile t);
unsigned random(State &s, unsigned bound);
} // namespace play
