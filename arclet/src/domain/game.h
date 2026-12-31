#pragma once
#include "state.h"
#include "landmarks.h"
namespace play {
enum class Notice {
    LineCast, LineOut, LineEnded, RodBroken, FishEscaped, FishLanded, NeedShore,
    TooEarlyToSleep, RestCancelled, WaitingForSleep, WokeAtDawn,
    KnightHallEntry,
    StatueTapped,
    StatueTouched,
    KnightAwake,
    KnightHit,
    KnightBeaten,
    BowReady,
    BowStowed,
    NoArrows,
    ArrowFired,
    BowBlocked,
    NeedEnchanter,
    SummonAtCenter,
    ExistingKnight,
    StatueSummoned,
    Sheared,
    NeedLoom,
    HealthLimit,
    AteApple,
    BCrafting,
    Chopping,
    Ready,
    Defeated,
    FaceATreeOrRock,
    GotStone,
    GotWood,
    Hit,
    MinedOre,
    Mining,
    NeedAnvil,
    NeedOven,
    AteFood,
    NeedFurnace,
    NeedMaterials,
    NeedPickaxe,
    NeedWorkbench,
    NoRecipe,
    RecoveringStamina,
    Respawned,
    Surface,
    Underground,
    ReachedSky,
    WizardHit,
    WizardBeaten,
    Tilled,
    Planted,
    Harvested,
    DungeonLocked,
    EnteredDungeon,
    NeedGemPick,
    Used,
    WorldEditLimit,
    Crafted
};
// Transient borrowed positions of joined players for the duration of one authoritative command.
struct TargetBody {
    int16_t *x=nullptr,*y=nullptr;
    uint8_t *depth=nullptr,*hp=nullptr;
    Armor *armor=nullptr;
    HomeTile *home=nullptr;
    fishing::Line *line=nullptr;
    uint16_t *items=nullptr,*wear=nullptr;Archery *archery=nullptr;Lamp *heldLamp=nullptr;
    int8_t *pixelX=nullptr, *pixelY=nullptr;
    Pack *pack=nullptr;
};

struct Game;
bool useFishingRod(Game &,Item);
void tickFishing(Game &);
void advanceVitals(uint32_t turn, uint8_t &stamina, uint8_t &hunger, uint8_t &hp, uint8_t hearts);
// Rational accumulator: no truncation drift at 20 Hz, 10 Hz or irregular frames.
struct WorldClock {
    unsigned fraction = 0;
    unsigned elapse(unsigned ms) {
        unsigned units = fraction + (ms % 1000) * 60;
        fraction = units % 1000;
        return ms / 1000 * 60 + units / 1000;
    }
};
struct ChunkAddress {
    static constexpr int Side = 64;
    int x, y, index;
    ChunkAddress(int tx, int ty);
};
void advanceDistant(Mob &, unsigned ticks);

struct TileWindow {
    static constexpr int Width = 24, Height = 16;
    int16_t left = 0, top = 0;
    int depth = -1;
    Tile cells[Width * Height];
    int index(int x, int y, int d) const {
        return depth == d && unsigned(x-left) < Width && unsigned(y-top) < Height
                   ? x-left + Width*(y-top) : -1;
    }
};
// These bit positions travel only in live session frames. The SDK owns the
// persistent profile ledger, so opening somebody else's map awards nothing.
enum class Award : uint8_t {
    woodcutter, planks, benchmarking, doors, upgrade, boat, plant_seed,
    bow, fish, find_gem, lowest_caves, obsidian_dungeon, airwizard, obsidianknight, Count
};
struct Game {
    uint16_t earned[4]{};
    void award(Award a) { earned[activeActor] |= 1u << unsigned(a); }
    const TileWindow *window = nullptr;
    const TileWindow *sharedWindows = nullptr;
    bool fileBacked = false;
    // Uncommitted live time on each floor. Sleep skips do not count.
    uint32_t liveTicks[KnightHall+1]{};
    unsigned activeActor=0;
    TargetBody peers[4]{};
    TargetBody body(unsigned index);
    State s{};
    Cache cache{};
    StarterLayout starter{};
    Notice notice = Notice::Ready;
    Item resultItem = Iwood;
    // Scoped to one explicit equipment action, never persisted across actors.
    Item selectedTool = ITEM_COUNT;
    bool dirty = false;
    bool otherHallPlayers=false; // Authority context for last player leaving the encounter.
    void start(uint32_t seed = 0x100);
    bool startSeeded(uint64_t seed, unsigned generator=2);
    Tile tile(int x, int y, int d);
    bool station(unsigned type = 1);
    Item best(rules::Tool kind) const;
    void finishWear(Item i, int remain);
    Mob *mob(int x, int y);
    bool traversable(int x, int y);
    void tick();
    bool move(int dx, int dy); // legacy whole-tile command
    bool walk(int dx, int dy); // one simulation pixel
    bool make(unsigned i);
    bool useItem(Item item);
    bool takeStairs(Tile t, int x, int y);
    bool action();
    int meleeDamage();
    bool strike(Mob &target);
    void damageMob(Mob &, int damage, int dx, int dy);
    bool harvest(Tile t, int x, int y, int d);
};
} // namespace play
