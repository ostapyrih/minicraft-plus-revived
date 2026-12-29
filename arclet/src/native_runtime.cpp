#include "adapters/runtime.h"
#include "achievements.h"
#include "adapters/screen.h"
namespace {
play::Game game;
coop::Client network;
localmaps::Maps maps;
using namespace achievements;
static constexpr arc::Achievement entries[] = {
    a_woodcutter, a_planks, a_benchmarking, a_doors, a_upgrade, a_boat, a_plant_seed,
    a_bow, a_fish, a_find_gem, a_lowest_caves, a_obsidian_dungeon, a_airwizard, a_obsidianknight, a_skin
};
static_assert(sizeof(entries)/sizeof(*entries)==handheld::Screen::AwardCount);
void publishAwards(uint16_t flags, handheld::Screen &screen) {
    static_assert(handheld::Screen::AwardCount<=16);
    if (screen.skinConfirmed) flags |= 1u<<handheld::Screen::SkinAward;
    static uint16_t delivered=0;
    auto before=screen.unlocked;
    for (unsigned i=0;i<handheld::Screen::AwardCount;++i) {
        unsigned bit=1u<<i;
        if ((flags & bit) && !(delivered & bit) && entries[i].unlock()>=0) delivered|=bit;
    }
    screen.unlocked |= delivered;
    if (before!=screen.unlocked) arc::saveWrite("award_history",screen.unlocked);
}
} // namespace
const char *handheld::Screen::awardTitle(int row) { return entries[row].title; }
int handheld::run(const ArcSys *sys) {
    sys->core->log("[minicraft] opening canvas");
    bool mono = arc::monoPanel();
    if (arc::openCanvas(mono ? 128 : 160, mono ? 64 : 120, mono ? 128 : 160, mono ? 64 : 120,
                        1u << (mono ? ARC_CANVAS_INDEX4 : ARC_CANVAS_INDEX8)) != 0)
        return -1;

    arc::frameRate(20);
    Screen screen{game, network, maps};
    uint8_t settings=0;
    uint8_t skin=0;
    if (arc::saveRead("skin",skin) && skin<4) screen.skin=skin;
    uint16_t awards=0;
    if (arc::saveRead("preferences",settings) && settings<32) screen.preferences=settings;
    if (arc::saveRead("award_history",awards) && awards<(1u<<handheld::Screen::AwardCount))
        screen.unlocked=awards;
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
        int previousMode=screen.mode, previousRow=screen.selection;
        screen.input();
        if (!(screen.preferences&4) && (screen.mode!=previousMode || screen.selection!=previousRow))
            arc::note(0,ARC_WAVE_TRIANGLE,screen.mode!=previousMode?720:480,3,24);
        if (screen.quit) break;
        if (network.step==coop::Client::Solo) publishAwards(game.earned[0],screen);
        else if (network.playing && network.state && network.link.slot<4) {
            auto &sub=network.state->sub;
            unsigned actor=sub.view.map[network.link.slot];
            if (actor<4) publishAwards(sub.earned[actor],screen);
        }
        screen.draw();
        if (firstFrame) {
            sys->core->log("[minicraft] first frame drawn");
            firstFrame = false;
        }
        if (network.step == coop::Client::Solo && screen.mode==0 && !(screen.preferences&8) && maps.slot >= 0 && game.dirty && ++idle >= ((screen.preferences&2) ? 600u : 200u)) {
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
