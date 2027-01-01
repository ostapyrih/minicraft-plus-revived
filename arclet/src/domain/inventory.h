#pragma once
#include "../generated/recipes.h"

namespace play {
struct State;
struct Game;
constexpr unsigned BagSlots=27, StackMax=100;
struct Stack {
    Item item{};
    uint8_t qty=0;
    uint16_t wear=0;
};
unsigned stackLimit(Item item);
struct Pack {
    Stack slots[BagSlots]{},hand{};
    uint8_t count=0;
    unsigned add(Item item,unsigned qty,unsigned wear=0,bool pickup=false);
    Stack take(unsigned index,bool one);
    unsigned remove(Item item,unsigned qty,bool heldFirst);
    unsigned total(Item item) const;
    unsigned wearOf(Item item) const;
    bool matches(const uint16_t *items,const uint16_t *wear) const;
    bool sync(const uint16_t *items,const uint16_t *wear);
};
// A throw is deterministic from the serialized start position, launch seed and age.
struct GroundItem {
    Stack stack{};
    int16_t x=0,y=0;
    uint16_t seed=0,age=0;
    uint8_t depth=0,offset=0;
    uint8_t duration=0;
    bool resting=false; // x/y and offset hold the final pose after the last bounce.
    void initDuration();
    unsigned lifetime() const { return 600+duration; }
};
struct DropPose { int x,y,z; };
DropPose dropPose(const GroundItem &);
constexpr unsigned GroundSlots=192;
// Keep automatic loot at its source until a live entity slot is free.
// Only fresh (unworn) products enter this queue.
struct PendingDrop {
    int16_t x,y;
    uint16_t amount;
    Item item;
    uint8_t depth;
};
constexpr unsigned PendingSlots=32;
struct Ground {
    PendingDrop pending[PendingSlots]{};
    uint8_t waiting=0;
    bool queue(Item item,unsigned amount,int x,int y,int depth);
    bool room(unsigned groups) const {
        return groups<=GroundSlots-count+PendingSlots-waiting;
    }
    GroundItem entries[GroundSlots]{};
    uint8_t count=0;
};
bool equipSlot(State &,unsigned index);
bool stow(State &);
bool discard(State &,unsigned index,bool one);
void touchDrops(Game &,int oldX,int oldY);
void tickDrops(Game &,unsigned floors);
bool dropAt(State &,Stack);
bool spawnDrop(State &,Stack,int x,int y,int depth,int px=0,int py=0);
}
