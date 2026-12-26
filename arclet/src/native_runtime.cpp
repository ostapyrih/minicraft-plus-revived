#include "adapters/runtime.h"
#include "adapters/screen.h"
namespace {
play::Game game;
coop::Client network;
localmaps::Maps maps;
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
