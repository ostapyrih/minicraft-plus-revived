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
struct Mob {
    int16_t x, y;
    uint8_t depth, kind, hp, hurtTime;
    int8_t kx, ky;
    uint8_t kindClock=0; // Skeleton: shot delay. Slime: encoded jump phase (0 is resting).
    uint8_t slimeHeading=0, slimeWander=0;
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
