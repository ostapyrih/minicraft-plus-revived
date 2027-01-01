#pragma once
#include "coop_client.h"
#include "../domain/menu_model.h"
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
    uint32_t swingStart=0;
    int8_t swingX=0,swingY=0;
    uint8_t swingTicks=0;
    Item swingItem=ITEM_COUNT;
    void swingDraw(int x,int y);
    static constexpr int ChestPage = 3;
    bool takeFromChest = false, villageMenu = false;
    Item shownVillageItem=ITEM_COUNT;
    void chestDraw();
    void chestInput(bool, bool, bool, bool);
    bool mono = true;
    int cell = 8;
    enum { Home = 5, Slots, Multi, Near, OnlineMenu, Info, JoinCode, Pause, TestRooms, MapBackup, ConfirmBackup, ConfirmRestore, WorldSeed, DeathChoice, Temporary,
           Settings, Awards, Help, Book, Skins, ConfirmLeave, Controls, PlayMenu, Worlds, Generate, Manage, DeleteWorld, Keyboard };
    char worldName[37]{}, seedText[21]{}, edit[37]{};
    int shown[6]{},worldCount=0,firstShown=-1;
    char shownNames[6][37]{};
    bool managingCheckpoint=false;
    void refreshWorlds();
    int editFrom=0, editRow=0, worldSlot=0;
    bool worldInput(bool up,bool down,bool left,bool right,bool accept,bool back);
    void worldDraw();
    void openPlay();
    void newWorld();
    MenuRows rows{};
    bool awaitingItems=false,dropHeld=false,iconPalette=false;
    int dropChoice=-1;
    Stack dropping{};
    void placedSprite(Tile,int,int);
    void fabric(Item,int,int,unsigned);
    void icon(Item,int,int,bool world=false);
    void groundDraw(int,int,int,int);
    void iconColors(bool);
    void dropInput(bool,bool);
    Item equipped=ITEM_COUNT;
    void openItems(int tab);
    void itemDraw();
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
