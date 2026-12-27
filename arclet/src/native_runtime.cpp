#include "adapters/runtime.h"
#include "achievements.h"
#include "adapters/screen.h"
namespace {
play::Game game;
coop::Client network;
localmaps::Maps maps;
void publishAwards(uint16_t flags) {
    using namespace achievements;
    static constexpr arc::Achievement entries[] = {
        a_woodcutter, a_planks, a_benchmarking, a_doors, a_upgrade, a_boat, a_plant_seed,
        a_bow, a_fish, a_find_gem, a_lowest_caves, a_obsidian_dungeon, a_airwizard, a_obsidianknight
    };
    static_assert(sizeof(entries)/sizeof(*entries)==unsigned(play::Award::Count));
    static uint16_t delivered=0;
    for (unsigned i=0;i<unsigned(play::Award::Count);++i) {
        unsigned bit=1u<<i;
        if ((flags & bit) && !(delivered & bit) && entries[i].unlock()>=0) delivered|=bit;
    }
}
} // namespace
int handheld::run(const ArcSys *sys) {
    sys->core->log("[minicraft] opening canvas");
    bool mono = arc::monoPanel();
    if (arc::openCanvas(mono ? 128 : 160, mono ? 64 : 120, mono ? 128 : 160, mono ? 64 : 120,
                        1u << (mono ? ARC_CANVAS_INDEX4 : ARC_CANVAS_INDEX8)) != 0)
        return -1;

    arc::frameRate(20);
    Screen screen{game, network, maps};
    screen.mono = mono;
    screen.cell = mono ? 8 : 16;
    screen.palette(sys);
    game.start();
    network.maps = &maps;
    game.dirty = false;
    play::WorldClock clock;
    uint32_t previous = sys->core->millis();
    unsigned idle = 0;
    bool firstFrame = true;
    while (arc::running()) {
        arc::nextFrame();
        uint32_t now = sys->core->millis(), elapsed = now - previous;
        previous = now;
        if (screen.mode == 0 && network.step == coop::Client::Solo) {
            if (!maps.prepare(game)) {
                screen.info("World file error", handheld::Screen::Pause);
                continue;
            }
            for (unsigned n = clock.elapse(elapsed); n; --n) game.tick();
        }
        network.poll(game);
        if (network.step == coop::Client::Failed)
            screen.mode = 4;
        else if (screen.mode == 4 && network.playing)
            screen.mode = 0;
        else if (screen.mode == 4 && network.step == coop::Client::Solo)
            screen.page(Screen::Home);
        screen.input();
        if (network.step==coop::Client::Solo) publishAwards(game.earned[0]);
        else if (network.playing && network.state && network.link.slot<4) {
            auto &sub=network.state->sub;
            unsigned actor=sub.view.map[network.link.slot];
            if (actor<4) publishAwards(sub.earned[actor]);
        }
        screen.draw();
        if (firstFrame) {
            sys->core->log("[minicraft] first frame drawn");
            firstFrame = false;
        }
        if (network.step == coop::Client::Solo && maps.slot >= 0 && game.dirty && ++idle >= 200) {
            if (maps.save(game))
                game.dirty = false;
            else
                screen.hint = "Save failed";
            idle = 0;
        }
    }
    if (network.step == coop::Client::Solo && maps.slot >= 0 && game.dirty && !maps.save(game))
        return -2;
    return 0;
}
