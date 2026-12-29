#pragma once
#include "coop_client.h"
namespace handheld {
using namespace play;
struct Screen {
    Game &game;
    coop::Client &network;
    localmaps::Maps &maps;
    const char *hint = nullptr;
    const char *message() const;
    void palette(const ArcSys *sys);

    int mode = 5, selection = 0;
    static constexpr int ChestPage = 3;
    bool takeFromChest = false, villageMenu = false;
    Item shownVillageItem=ITEM_COUNT;
    void chestDraw();
    void chestInput(bool, bool, bool, bool);
    bool mono = true;
    int cell = 8;
    enum { Home = 5, Slots, Multi, Near, OnlineMenu, Info, JoinCode, Pause, TestRooms, MapBackup, ConfirmBackup, ConfirmRestore, WorldSeed, DeathChoice, Temporary,
           Settings, Awards, Help, Book, Skins, ConfirmLeave };
    int origin=Home, originRow=0;
    bool quit=false;
    uint8_t skin=0;
    // Local UI event follows the gameplay bits. Never accept it over the wire.
    static constexpr unsigned SkinAward=unsigned(Award::Count);
    static constexpr unsigned AwardCount=SkinAward+1;
    bool skinConfirmed=false;
    int book=0;
    void playerSprite(unsigned index,unsigned frame,int x,int y,unsigned flip);
    void titleDraw();
    void bookDraw();
    uint8_t preferences=0;
    uint16_t unlocked=0;
    static const char *awardTitle(int row);
    void leaveWorld();
    bool hostingSlot = false, loadedWorld = false;
    int backupSlot = 0;
    bool deathChestChoice=false;
    uint64_t chosenSeed=0;
    unsigned chosenGenerator=2;
    int returnTo = OnlineMenu, codeIndex = 0;
    char code[13] = "000000000000";
    const char *detail = "";
    static const char *label(int page, int i);
    int count() const;
    void page(int n);
    void info(const char *msg, int back);
    void startConnection(int choice);
    void menuDraw();
    void menuInput(bool u, bool d, bool l, bool r);

    const ArcSprite &sprite(Tile t);
    void draw();
    void input();
};
} // namespace handheld
