// GPL-3.0. Shared single-writer rules, independent of screen, transport, or radio.
#pragma once
#include "../domain/game.h"
namespace coop {
using namespace play;
constexpr unsigned MAX_PLAYERS = 4, GENERATOR = 1;
enum Action : unsigned char { Left = 1, Right, Up, Down, Use, Craft, Place, Deposit, Withdraw, Stow, DropHeld, DropHeldOne, EquipSlot=32, DropOne=64, DropStack=96 };
struct Actor {
    int16_t x = 0, y = 0;
    int8_t dx = 0, dy = 1;
    int8_t pixelX = 0, pixelY = 0; // Relative to tile centre, -8 through +7.
    uint8_t depth = 0, hp = 10, steps = 0, hunger = 10, stamina = 10;
    uint16_t items[ITEM_COUNT]{}, wear[ITEM_COUNT]{};
    Pack pack{};
    Effects effects{};
    HomeTile home{};
    Armor armor{};
    Archery archery{};
    fishing::Line fishingLine{};
    Lamp heldLamp=Lamp::None;
    uint8_t hearts=0;
    uint32_t ack = 0;
    void read(const State &s);
    void apply(State &s) const;
    bool valid() const;
};
struct Session {
    play::Game g{};
    TileWindow *regions = nullptr;
    Actor players[4]{};
    uint64_t ids[4]{};
    uint8_t seatMap[4] = {255, 255, 255, 255};
    uint32_t rev = 0;
    void open(uint32_t seed);
    void advance(unsigned ticks);
    void bind(unsigned seat);
    bool join(unsigned seat, uint64_t id);
    void leave(unsigned seat);
    bool cmd(unsigned seat, uint32_t seq, Action key, unsigned arg = 0);
};
} // namespace coop
