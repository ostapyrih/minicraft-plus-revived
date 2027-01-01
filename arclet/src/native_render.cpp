#include "domain/slime.h"
#include "domain/husbandry.h"
#include "domain/construction.h"
#include "domain/initial_surface.h"
#include "domain/tree_canopy.h"
#include "adapters/screen.h"
#include "domain/daylight.h"
#include "generated/art.h"
#include "generated/menuart.h"
#include "generated/colorart.h"
#include <arclet/game_ui.h>

namespace handheld {
const char *Screen::message() const {
    if (hint)
        return hint;
    switch (game.notice) {
    case Notice::LineCast: return "Cast; A: wait";
    case Notice::LineOut: return "Fishing...";
    case Notice::LineEnded: return "Nothing bit";
    case Notice::RodBroken: return "Rod broke";
    case Notice::FishEscaped: return "Fishnorris got away";
    case Notice::FishLanded: return names[game.resultItem];
    case Notice::NeedShore: return "Face water on land";
    case Notice::TooEarlyToSleep:return "Too early to rest";
    case Notice::RestCancelled:return "Rest cancelled";
    case Notice::WaitingForSleep:return "Waiting for party";
    case Notice::WokeAtDawn:return "Dawn. Spawn saved";
    case Notice::NeedEnchanter:return "Need enchanter";
    case Notice::SummonAtCenter:return "Use in boss hall";
    case Notice::ExistingKnight:return "Knight still here";
    case Notice::StatueSummoned:return "Statue returned";
    case Notice::BowReady:
        return "Bow: A to shoot";
    case Notice::BowStowed:
        return "Bow stowed";
    case Notice::NoArrows:
        return "Need arrows";
    case Notice::ArrowFired:
        return "Arrow fired";
    case Notice::BowBlocked:
        return "Arrow blocked";
    case Notice::NeedLoom:return "Need loom";
    case Notice::Sheared:return "Sheared wool";
    case Notice::HealthLimit: return "HP already at max";
    case Notice::KnightHallEntry:return "Obsidian Hall";
    case Notice::StatueTapped:return "The statue stirs";
    case Notice::StatueTouched:return "The statue shakes";
    case Notice::KnightAwake:return "Knight awoken";
    case Notice::KnightHit:return "Knight hit";
    case Notice::KnightBeaten:return "Knight defeated";
    case Notice::NeedOven:
        return "Need oven";
    case Notice::AteFood:
        return "Ate food";
    case Notice::AteApple:
        return "Ate apple";
    case Notice::BCrafting:
        return "B: crafting";
    case Notice::Chopping:
        return "Chopping";
    case Notice::Ready:
        return "D-pad move  A use  B bag";
    case Notice::Defeated:
        return "Defeated";
    case Notice::FaceATreeOrRock:
        return "Face a tree or rock";
    case Notice::GotStone:
        return "Got stone";
    case Notice::GotWood:
        return "Got wood";
    case Notice::Hit:
        return "Hit";
    case Notice::MinedOre:
        return "Mined ore";
    case Notice::Mining:
        return "Mining";
    case Notice::NeedAnvil:
        return "Need anvil";
    case Notice::NeedFurnace:
        return "Need furnace";
    case Notice::NeedMaterials:
        return "Need materials";
    case Notice::NeedPickaxe:
        return "Need pickaxe";
    case Notice::NeedWorkbench:
        return "Need workbench";
    case Notice::NoRecipe:
        return "No recipe";
    case Notice::RecoveringStamina:
        return "Recovering stamina";
    case Notice::Respawned:
        return "Respawned";
    case Notice::Surface:
        return "Surface";
    case Notice::DungeonLocked:
        return "Beat Air Wizard";
    case Notice::EnteredDungeon:
        return "Dungeon";
    case Notice::Tilled: return "Tilled soil";
    case Notice::Planted: return "Planted";
    case Notice::Harvested: return "Harvested";
    case Notice::WizardHit:
        return "Wizard hit";
    case Notice::WizardBeaten:
        return "Air Wizard defeated";
    case Notice::ReachedSky:
        return "Sky";
    case Notice::NeedGemPick:
        return "Need gem pickaxe";
    case Notice::Underground:
        return "Underground";
    case Notice::Used:
        return "Used";
    case Notice::WorldEditLimit:
        return "World edit limit";
    case Notice::Crafted:
        return names[game.resultItem];
    }
    return "";
}

namespace {
bool readMenu(unsigned offset,void *buf,unsigned size) {
    auto res=arc::sys().resources;
    return res && res->read(offset,buf,size)==int(size);
}
}

void Screen::titleDraw() {
    using namespace arc::game_ui;
    Painter ui(arc::sys());
    int w=arc::width(),h=arc::height();
    // Read strips from flash, keeping the complete sheet off the task stack.
    uint8_t strip[240];
    for (int y=0;y<16;y+=2) {
        if (!readMenu(120*y,strip,sizeof strip)) {
            ui.label({0,3,w,8},"Minicraft+",Text::Body,ARC_ALIGN_CENTER);
            break;
        }
        for (int i=0;i<240;++i) {
            unsigned c=strip[i];
            if (mono ? c==menuart::highlight : c!=0)
                arc::pixel((w-120)/2+i%120,(mono?0:12)+y+i/120,mono?7:c);
        }
    }
    const int first=mono && selection>=4 ? 2 : 0;
    for (int i=first;i<first+(mono?4:6);++i) {
        char line[28];
        snprintf(line,sizeof line,i==selection?"> %s <":"%s",label(Home,i));
        ui.label({0,(mono?17:36)+(i-first)*(mono?9:11),w,8},line,Text::Body,
                 ARC_ALIGN_CENTER,mono||i!=selection?7:menuart::highlight);
    }
    ui.softkeys({0,h-8,w,8},"<Slots","> Multiplayer");
}

void Screen::bookDraw() {
    arc::game_ui::Painter ui(arc::sys());
    const auto &entry=menuart::books[book<4 ? book+(mono?0:4) : book+4+(mono?0:2)];
    int w=arc::width(),h=arc::height(),rows=mono?5:11;
    char lines[11][26],count[24];
    snprintf(count,sizeof count,"%d/%u",selection+1,entry.pages);
    ui.label({1,0,w-38,8},book<4 ? label(Help,book) : (book==4 ? "Book" : "Antidious"));
    ui.label({w-37,0,37,8},count);
    if (readMenu(entry.offset+selection*rows*26,lines,rows*26)) {
        for (int i=0;i<rows;++i) {
            lines[i][25]=0;
            ui.label({2,10+9*i,w-4,8},lines[i]);
        }
    } else ui.label({1,15,w-2,8},"Book unavailable");
    ui.softkeys({0,h-8,w,8},"<> Page","B:back");
}

void Screen::playerSprite(unsigned index,unsigned frame,int x,int y,unsigned flip) {
    if (!index) {
        arc::draw(mono ? art::hero : colorart::hero,frame,x,y,flip);
        return;
    }
    unsigned pose=index*4+frame;
    if (mono) {
        for (int j=0;j<8;++j) {
            unsigned mask=menuart::masks[pose*8+j];
            for (int i=0;i<8;++i)
                arc::pixel(x+(flip?7-i:i),y+j,(mask&(128>>i))?7:0);
        }
        return;
    }
    static uint8_t pixels[256];
    static unsigned cached=0;
    if (pose!=cached) {
        cached=0;
        if (!readMenu(1920+pose*256,pixels,sizeof pixels)) {
            arc::draw(colorart::hero,frame,x,y,flip);
            return;
        }
        cached=pose;
    }
    for (int i=0;i<256;++i)
        if (pixels[i]) arc::pixel(x+(flip?15-i%16:i%16),y+i/16,pixels[i]);
}

void Screen::palette(const ArcSys *sys) {
    static_assert(sizeof(colorart::palette)/2<=menuart::base-16);
    if (!mono) sys->gfx->palette(menuart::base,sizeof(menuart::colors)/2,menuart::colors);
    if (!mono)
        sys->gfx->palette(16, sizeof(colorart::palette) / sizeof(*colorart::palette), colorart::palette);
}

const char *Screen::label(int page, int i) {
    static const char *home[] = {"Play", "Options", "Skins", "Achievements", "Help", "Quit"};
    static const char *multi[] = {"Online", "Nearby (ESP-NOW)"};
    static const char *near[] = {"Host a local map", "Join a nearby game"};
    static const char *online[] = {"My online worlds", "Create online world", "Join an invitation",
                                   "Temporary practice"};
    static const char *tests[] = {"Create private room", "Join by room code", "Resume last room"};
    static const char *pause[] = {"Return to Game", "Options", "Achievements", "Save Game", "Main Menu"};
    switch (page) {
    case Home:
        return home[i];
    case Help: {
        static const char *names[]={"Instructions","Storyline Guide","About","Credits"};
        return names[i];
    }
    case Skins: {
        static const char *names[]={"Paul","Paul with cape","Familiar boy","Familiar girl"};
        return names[i];
    }
    case Multi:
        return multi[i];
    case Near:
        return near[i];
    case OnlineMenu:
        return online[i];
    case MapBackup:return i?"Restore checkpoint":"Make checkpoint";
    case TestRooms:
        return tests[i];
    case Pause:
        return pause[i];
    default:
        return "";
    }
}

void Screen::menuDraw() {
    arc::game_ui::Painter ui(arc::sys());
    int W = arc::width(), H = arc::height();
    if (mode>=PlayMenu) { worldDraw(); return; }
    if (mode==Controls) {
        const char *keys[]={"D-pad: walk",preferences&16?"B: use / attack":"A: use / attack",
            preferences&16?"A: crafting":"B: crafting","Craft > Inventory","Craft < Pause"};
        ui.label({1,1,W-2,8},"Controls");
        for (int i=0;i<5;++i) ui.label({1,11+i*(mono?9:16),W-2,8},keys[i]);
        ui.softkeys({0,H-8,W,8},"","B:back");
        return;
    }
    if (mode==Home) { titleDraw(); return; }
    if (mode==Book) { bookDraw(); return; }
    if (mode==Skins) {
        ui.label({1,1,W-2,8},"Skins");
        playerSprite(selection,0,W-2*cell,0,0);
        for (int i=0;i<4;++i)
            ui.button({1,(mono?12:21)+i*(mono?10:17),W-2,mono?10:17},label(Skins,i),selection==i);
        ui.softkeys({0,H-8,W,8},"A:select","B:cancel");
        return;
    }
    if (mode==ConfirmLeave) {
        ui.label({1,1,W-2,8},network.playing?"Leave session?":"Exit to main menu?");
        if (!network.playing) {
            ui.label({1,11,W-2,8},"All unsaved progress");
            ui.label({1,20,W-2,8},"will be lost");
        }
        ui.button({1,H-33,W-2,11},"Cancel",!selection);
        ui.button({1,H-21,W-2,11},network.playing?"Leave session":"Quit without saving",selection);
        ui.softkeys({0,H-8,W,8},"A:select","B:back");
        return;
    }
    if (mode==Awards) {
        char line[32];
        snprintf(line,sizeof line,"ACHIEVEMENTS %d/%d",selection+1,count());
        ui.label({1,1,W-2,8},line);
        const char *name=awardTitle(selection);
        int width=mono?20:25;
        int n=__builtin_strlen(name), split=n;
        if (n>width) {
            split=width;
            while (split>0 && name[split]!=' ') --split;
            if (!split) split=width;
        }
        snprintf(line,sizeof line,"%.*s",split,name);
        ui.label({2,H/2-15,W-4,8},line);
        if (split<n) ui.label({2,H/2-6,W-4,8},name+split+(name[split]==' '));
        ui.button({2,H/2+5,W-4,12},(unlocked & (1u<<selection))?"Earned here":"Not recorded here",true);
        ui.softkeys({0,H-8,W,8},"Up/down","B:back");
        return;
    }
    if (mode == Temporary) {
        ui.label({1, 1, W - 2, 7}, "SAVES UNAVAILABLE");
        ui.label({1, 17, W - 2, 8}, "Play without saving?");
        ui.softkeys({0, H - 8, W, 8}, "A:play", "B:back");
        return;
    }
    const char *title = mode == Settings ? "OPTIONS"
                        : mode == Help ? "HELP"
                        : mode == Info && returnTo==Pause ? "PAUSED"
                        : mode == Info && returnTo==Settings ? "OPTIONS"
                        : mode == Home         ? "MINICRAFT+"
                        : mode == DeathChoice ? "ON DEATH"
                        : mode == WorldSeed  ? (chosenGenerator==3 ? "V3: VILLAGES" : "V2: SEEDED WORLD")
                        : mode == Slots      ? "LOCAL WORLDS"
                        : mode == Multi      ? "MULTIPLAYER"
                        : mode == Near       ? "NEARBY"
                        : mode == OnlineMenu ? "ONLINE"
                        : mode == JoinCode   ? "INVITE ROOM CODE"
                        : mode == TestRooms  ? "TEMPORARY PRACTICE"
                        : mode == MapBackup || mode == ConfirmBackup || mode == ConfirmRestore || (mode == Info && returnTo == MapBackup) ? "LOCAL CHECKPOINT"
                        : mode == Pause      ? "PAUSED"
                                             : "ONLINE WORLDS";
    ui.label({1, 1, W - 2, 7}, title);
    if(mode==ConfirmBackup || mode==ConfirmRestore){
        ui.label({1,17,W-1,8},mode==ConfirmRestore?"Replace this world?":"Replace checkpoint?");
        ui.softkeys({0,H-8,W,8},"A:confirm","B:cancel");return;
    }
    if (mode == Info) {
        ui.label({1, 17, W - 1, 8}, detail);
        ui.softkeys({0, H - 8, W, 8}, "", "B:back");
        return;
    }
    if(mode==DeathChoice){
        ui.label({1,14,W-2,7},selection==0?"> Keep inventory":"  Keep inventory");
        ui.label({1,24,W-2,7},selection==1?"> Drop a chest":"  Drop a chest");
        ui.label({1,37,W-2,7},"Anyone may recover it");
        ui.softkeys({0,H-8,W,8},"A:select","B:cancel map");return;
    }
    if(mode==WorldSeed){
        const char*digits="0123456789ABCDEF"; char seed[17],caret[17];
        for(unsigned i=0;i<16;++i){seed[i]=digits[(chosenSeed>>(60-4*i))&15u];caret[i]=int(i)==codeIndex?'^':' ';}
        seed[16]=caret[16]=0;
        ui.label({1,14,W-2,8},seed); ui.label({1,23,W-2,8},caret);
        ui.label({1,35,W-2,8},"<> digit  ^v value");
        ui.label({1,45,W-2,7},deathChestChoice?"Death: drop kit":"Death: keep kit");
        ui.softkeys({0,H-8,W,8},"A:create","B:rules/back");return;
    }
    if (mode == JoinCode) {
        ui.label({2, 16, W - 4, 9}, code);
        char caret[16];
        for (int i = 0; i < codeIndex; i++)
            caret[i] = ' ';
        caret[codeIndex] = '^';
        caret[codeIndex + 1] = 0;
        ui.label({2, 26, W - 4, 9}, caret);
        ui.label({2, 38, W - 4, 8}, "<> digit  ^v value");
        ui.softkeys({0, H - 8, W, 8}, "A:join", "B:back");
        return;
    }
    const bool showRoom = mode == Pause && network.playing && network.wasOnline;
    int rows = mono ? (showRoom || mode==Slots ? 3 : 4) : 5;
    int first=selection<rows ? 0 : selection-rows+1;
    if (count()>rows) {
        char counter[26];
        snprintf(counter,sizeof counter,"%d/%d",selection+1,count());
        ui.label({W-25,1,25,8},counter);
    }
    for (int i = first; i < count() && i < first + rows; i++) {
        char txt[30];
        if (mode==Settings)
            snprintf(txt,sizeof txt,"%s",
                     i==0 ? (preferences&1?"Coordinates on":"Coordinates off") :
                     i==1 ? (preferences&2?"Save every 30s":"Save every 10s") :
                     i==2 ? (preferences&4?"Sound off":"Sound on") :
                     i==3 ? (preferences&8?"Autosave off":"Autosave on") :
                     i==4 ? (preferences&16?"Use B / Craft A":"Use A / Craft B") : "Controls");
        else if (mode == Pause && i==4 && network.playing)
            snprintf(txt,sizeof txt,"Leave session");
        else if (mode==Slots && i==3)
            snprintf(txt,sizeof txt,"All saved worlds");
        else if (mode == Slots)
            snprintf(txt, sizeof txt, "Local %d: %s", i + 1, maps.exists(i) ? "Continue" : "Create");
        else if (mode == Pause && i == 4 && maps.slot < 0 && network.step == coop::Client::Solo)
            snprintf(txt, sizeof txt, "Leave without saving");
        else
            snprintf(txt, sizeof txt, "%s", label(mode, i));
        ui.button({1, 12 + (i - first) * (mono ? 10 : 17), W - 2, mono ? 10 : 17}, txt, i == selection);
    }
    if(mode==Slots && selection<3 && (!maps.exists(selection) || !hostingSlot))ui.label({1,H-15,W-1,7},!maps.exists(selection)?(maps.hasCheckpoint(selection)?"< Seed  > Restore":"< V2   Villages V3 >"):"> Checkpoint");
    if (mode == TestRooms)
        ui.label({1, H - 15, W - 1, 7}, "No online save");
    if (showRoom)
        ui.label({1, H - 15, W - 1, 7}, network.room);
    ui.softkeys({0, H - 8, W, 8}, "A:select", mode == Home ? "" : "B:back");
}

const ArcSprite &Screen::sprite(Tile t) {
    static const ArcSprite *const a[] = {
        &art::grass,      &art::dirt,         &art::water,       &art::rock,        &art::tree,
        &art::sand,       &art::stairsdown,   &art::ironore,     &art::goldore,     &art::gemore,
        &art::lava,       &art::ashed,        &art::lapis,       &art::lavastone,   &art::hardrock,
        &art::flower,     &art::cactus,       &art::cloud,       &art::cloudcactus, &art::fall,
        &art::obsidian,   &art::obsidianwall, &art::rawobsidian, &art::stairsup,    &art::workbench,
        &art::floorplank, &art::wallplank,    &art::door,        &art::fence,       &art::torch,
        &art::floorplank, &art::furnace,      &art::anvil,       &art::oven,        &art::chest, &art::ornateobsidian, &art::obsidiandoor, &art::openobsidiandoor, &art::farmland, &art::wheat0, &art::loom, &art::enchanter,&art::white_bed,&art::hole,&art::potato0,&art::lantern,&art::iron_lantern,&art::gold_lantern,&art::sapling, &art::dyevat};
    static const ArcSprite *const colors[] = {
        &colorart::grass,     &colorart::dirt,         &colorart::water,       &colorart::rock,
        &colorart::tree,      &colorart::sand,         &colorart::stairsdown,  &colorart::ironore,
        &colorart::goldore,   &colorart::gemore,       &colorart::lava,        &colorart::ashed,
        &colorart::lapis,     &colorart::lavastone,    &colorart::hardrock,    &colorart::flower,
        &colorart::cactus,    &colorart::cloud,        &colorart::cloudcactus, &colorart::fall,
        &colorart::obsidian,  &colorart::obsidianwall, &colorart::rawobsidian, &colorart::stairsup,
        &colorart::workbench, &colorart::floorplank,   &colorart::wallplank,   &colorart::door,
        &colorart::fence,     &colorart::torch,        &colorart::floorplank,  &colorart::furnace,
        &colorart::anvil,     &colorart::oven,         &colorart::chest, &colorart::ornateobsidian, &colorart::obsidiandoor, &colorart::openobsidiandoor, &colorart::farmland, &colorart::wheat0, &colorart::loom, &colorart::enchanter,&colorart::white_bed,&colorart::hole,&colorart::potato0,&colorart::lantern,&colorart::iron_lantern,&colorart::gold_lantern,&colorart::sapling, &colorart::dyevat};
    static_assert(sizeof(colors) == sizeof(a));
    static_assert(sizeof(a) / sizeof(*a) == legacyempty);
    if (t>=legacyempty) t=grass;
    return *(mono ? a[unsigned(t)] : colors[unsigned(t)]);
}

void Screen::draw() {
    const auto &s = game.s;
    iconColors(mode==1 || mode==2 || dropChoice>=0);
    arc::clear(0);
    int W = arc::width(), H = arc::height(), cols = W / cell, rows = (H - 8) / cell, cx = cols / 2,
        cy = rows / 2;
    if(network.assignment && network.host && network.step==coop::Client::Nearby){
        arc::game_ui::Painter ui(arc::sys());char line[48],detail[48];int peer=int(network.assignment+1);
        if(network.confirmProfile)snprintf(line,sizeof line,"Give %c to P%d?",int('A'+network.choice-1),peer);
        else snprintf(line,sizeof line,"Assign seat P%d",peer);
        ui.label({1,1,W-2,7},line);ui.label({1,15,W-2,7},network.guestDetail(detail));
        ui.label({1,29,W-2,7},network.confirmProfile?"Gives saved progress":"Ask guest their seat");
        ui.label({1,41,W-2,7},network.confirmProfile?"Check who has P#":"Up/down: choose");
        ui.softkeys({0,H-8,W,8},network.confirmProfile?"A:give":"A:select",network.confirmProfile?"B:back":"B:deny");
    } else if (mode == ChestPage) {
        chestDraw();
    } else if (mode >= Home) {
        menuDraw();
    } else if (mode == 4) {
        arc::game_ui::Painter ui(arc::sys());
        ui.label({1, 1, W - 2, 7}, "CO-OP CONNECTION");
        ui.label({1, 16, W - 1, 7}, network.status());
        char line[35];
        if (network.step == coop::Client::Nearby) {
            snprintf(line, sizeof line, "Room %08x  P:%x R:%x",
                     unsigned(network.link.state == ARC_LOCAL_SEARCH ? network.link.rooms[network.pick]
                                                                     : network.link.room),
                     network.link.players, network.link.ready);
            ui.label({1, 29, W - 1, 7}, line);
            if(!network.host && (network.link.state==ARC_LOCAL_LOBBY || network.link.state==ARC_LOCAL_PLAYING) && network.link.slot<4){
                snprintf(line,sizeof line,"Your seat: P%u",unsigned(network.link.slot+1));
                ui.label({1,42,W-1,7},line);
            }
        } else
            ui.label({1, 29, W - 1, 7}, network.room);
        ui.softkeys({0, H - 8, W, 8}, "A:select", "B:back");
    } else if (dropChoice>=0) {
        itemDraw();
    } else if (!mode) {
        const bool night = s.depth==Surface && dayAt(s.turn).phase==DayPhase::Night;
        const bool dark = (s.depth!=Surface&&s.depth!=Sky)||night;
        const int ox = s.pixelX * cell / 16, oy = s.pixelY * cell / 16;
        const int left = ox < 0 ? -1 : 0, top = oy < 0 ? -1 : 0;
        const int right = cols + (ox > 0), bottom = rows + (oy > 0);
        arc::sys().gfx->clip(0, 0, W, rows * cell);
        LightWindow light{int(s.x)-cx+left,int(s.y)-cy+top,right-left,bottom-top,{}};
        if(dark){
            auto lit=[&](int radius){return s.effects.ticks[Effects::Light]?radius*3/2:radius;};
            light.add(s.x,s.y,lit(carriedRadius(lampRadius(s.heldLamp))));
            if(network.playing)for(unsigned j=0;j<4;j++){
                auto ix=network.remoteView().map[j];if(j==network.link.slot||ix>=4)continue;
                auto &p=network.remoteView().players[ix];if(p.depth==s.depth)light.add(p.x,p.y,lit(carriedRadius(lampRadius(p.heldLamp))));
            }
            for(unsigned i=0;i<s.lamps.count;i++){auto &a=s.lamps.entries[i];if(a.depth==s.depth)light.add(a.x,a.y,lit(lampRadius(a.kind)));}
            for(unsigned i=0;i<s.count;i++){auto &e=s.edits[i];if(e.depth==s.depth&&e.tile==torch)light.add(e.x,e.y,lit(5));}
        }
        // A one-cell border handles trees just beyond a scrolling viewport.
        // Cache only species across frames. Recheck occupancy after every edit.
        static uint8_t species[12][20];
        static uint64_t previousSeed;
        static int previousX,previousY;
        const auto seed=s.fullSeed();
        // A rolling cache keeps overlap when the camera crosses a tile.
        // Invalidate only the newly exposed rows and columns.
        const int shiftX=s.x-previousX, shiftY=s.y-previousY;
        if (previousSeed!=seed || shiftX<=-20 || shiftX>=20 || shiftY<=-12 || shiftY>=12)
            __builtin_memset(species,0,sizeof species);
        else if(shiftX || shiftY) {
            for(int j=0;j<12;++j) for(int i=0;i<20;++i) {
                if(unsigned(i+shiftX)<20 && unsigned(j+shiftY)<12) continue;
                species[(s.y+j+32772)%12][(s.x+i+32780)%20]=0;
            }
        }
        previousSeed=seed; previousX=s.x; previousY=s.y;
        const auto noiseSeed=initial::layerSeed(seed,-3);
        auto kindAt=[&](int col,int row) {
            int x=s.x+col-cx+64,y=s.y+row-cy+64;
            if (unsigned(row+2)>=12 || unsigned(col+2)>=20)
                return world::treeType(noiseSeed,x,y);
            auto &cached=species[(s.y+row+2+32772)%12][(s.x+col+2+32780)%20];
            if (!cached) cached=1+world::treeType(noiseSeed,x,y);
            return unsigned(cached-1);
        };
        static Tile view[12][20];
        const bool cacheView=right-left<=18 && bottom-top<=10;
        auto visibleTile=[&](int col,int row) {
            if (cacheView && col>=left && col<right && row>=top && row<bottom)
                return view[row-top][col-left];
            return game.tile(s.x+col-cx,s.y+row-cy,s.depth);
        };
        if (cacheView)
            for (int row=top;row<bottom;++row)
                for (int col=left;col<right;++col)
                    view[row-top][col-left]=game.tile(s.x+col-cx,s.y+row-cy,s.depth);
        for (int row = top; row < bottom; row++)
            for (int col = left; col < right; col++) {
                int x = s.x + col - cx, y = s.y + row - cy;
                auto t = visibleTile(col,row);
                if(dark&&t==lava)light.add(x,y,6);
                if (t==grass || t==treesapling || t==tree || t==flower) {
                    const unsigned variant = (unsigned(x)*0x9e3779b9u + unsigned(y)*0x729a1b3du) >> 30;
                    int px=col*cell-ox,py=row*cell-oy;
                    arc::draw(sprite(grass),mono?variant:0,px,py);
                    if (t==flower) arc::draw(sprite(flower),0,px,py);
                    if (t==treesapling)
                        arc::draw(mono?art::sapling:colorart::sapling,0,px,py);
                    if (t==tree) {
                        auto kind=kindAt(col,row);
                        auto same=[&](int dx,int dy) {
                            return visibleTile(col+dx,row+dy)==tree && kindAt(col+dx,row+dy)==kind;
                        };
                        const bool sides[]={same(-1,0),same(1,0),same(0,-1),same(0,1)};
                        for (unsigned q=0;q<4;++q) {
                            int i=q&1,j=q>>1;
                            bool v=sides[2+j],h=sides[i];
                            auto f=world::treeFrame(kind,q,v,h,v && h && same(2*i-1,2*j-1));
                            arc::draw(mono?art::canopy:colorart::canopy,f,px+i*cell/2,py+j*cell/2);
                        }
                    }
                    continue;
                }
                if (t==stairsdown || t==stairsup || t==cactus || t==cloudcactus ||
                    t==ironore || t==goldore || t==gemore || t==lapis) {
                    const Tile base=t==cactus?sand:(t==cloudcactus ||
                        ((t==stairsdown || t==stairsup) && s.depth==Sky))?cloud:dirt;
                    arc::draw(sprite(base),0,col*cell-ox,row*cell-oy);
                }
                if (t>=openstonegate) {
                    const int sx=col*cell-ox,sy=row*cell-oy;
                    const Tile base=t==cactustile?sand:flowerTile(t)||bedTile(t)||t==tnttile?grass:dirt;
                    arc::draw(sprite(base),0,sx,sy);
                    if(t==blasttile || t==blastcentertile) {
                        arc::line(sx,sy,sx+cell-1,sy+cell-1,7);
                        arc::line(sx+cell-1,sy,sx,sy+cell-1,7);
                    } else if (t!=openstonegate) {
                        placedSprite(t,sx,sy);
                        if(t==tnttile) {
                            auto p=plotAt(s,x,y,s.depth);
                            if(p && p->data && (p->data/6)%2) arc::line(sx,sy,sx+cell-1,sy,7);
                        }
                    }
                    continue;
                }
                auto &sp = sprite(t);
                if(isCrop(t) || t==farmland) {
                    const auto *plot=plotAt(s,x,y,s.depth);
                    const int data=plot?plot->data:0;
                    arc::draw((data&7) ? (mono?art::moistsoil:colorart::moistsoil) : (mono?art::farmland:colorart::farmland),0,col*cell-ox,row*cell-oy);
                    if(isCrop(t)){
                        static const ArcSprite* const a[]={&art::wheat0,&art::wheat1,&art::wheat2,&art::wheat3,&art::wheat4,&art::wheat5};
                        static const ArcSprite* const c[]={&colorart::wheat0,&colorart::wheat1,&colorart::wheat2,&colorart::wheat3,&colorart::wheat4,&colorart::wheat5};
                        static const ArcSprite* const pa[]={&art::potato0,&art::potato1,&art::potato2,&art::potato3,&art::potato4,&art::potato5};
                        static const ArcSprite* const pc[]={&colorart::potato0,&colorart::potato1,&colorart::potato2,&colorart::potato3,&colorart::potato4,&colorart::potato5};
                        auto stages=t==potatocrop?(mono?pa:pc):(mono?a:c);
                        arc::draw(*stages[((data>>3)&7)*5/7],0,col*cell-ox,row*cell-oy);
                    }
                    continue;
                }
                unsigned frame = t == water || t == lava ? (s.turn / 4) % sp.frames : 0;
                if (mono && t == water)
                    frame = (frame + ((unsigned(x)*13u ^ unsigned(y)*7u) >> 2)) & 7;
                arc::draw(sp, frame, col * cell - ox, row * cell - oy);
            }
        if(s.recoverOnDeath)for(const auto &marker:s.graves.markers)if(marker.open&&marker.at.depth==s.depth){
            int x=(marker.at.x-s.x+cx)*cell-ox,y=(marker.at.y-s.y+cy)*cell-oy;
            if(x>-cell&&x<W&&y>-cell&&y<rows*cell){
                arc::draw(mono?art::chest:colorart::chest,0,x,y);
                arc::line(x+2,y+cell-2,x+cell-3,y+cell-2,7);
            }
        }
        for (auto &m : s.mobs) {
            if (m.hp && m.depth == s.depth) {
                int x = (m.x - s.x + cx) * cell - ox + ((m.offsetX()*cell)>>4);
                int y = (m.y - s.y + cy) * cell - oy + ((m.offsetY()*cell)>>4);
                unsigned dir=m.gait()>>4, phase=(m.gait()>>3)&1;
                // Direction.getDirection gives vertical movement priority on diagonals.
                bool horizontal=dir==3 || dir==5;
                unsigned pose=horizontal ? 2+phase : unsigned((dir && dir<3) || dir==4);
                unsigned mirror=(dir==3 || (!horizontal && phase)) ? ARC_FLIP_X : 0;
                if (x > -cell && x < W && y > -cell && y < rows * cell) {
                    arc::draw(mono ? (m.kind == 0   ? art::pig
                                      : m.kind == 1 ? art::zombie
                                      : m.kind == Creeper ? art::creeper : m.kind == 6 ? art::skeleton : m.kind >= 4 ? art::sheep : m.kind == 3 ? art::cow
                                                    : art::slime)
                                   : (m.kind == 0   ? colorart::pig
                                      : m.kind == 1 ? colorart::zombie
                                      : m.kind == Creeper ? colorart::creeper : m.kind == 6 ? colorart::skeleton : m.kind >= 4 ? colorart::sheep : m.kind == 3 ? colorart::cow
                                                    : colorart::slime),
                              m.kind==Creeper ? (m.kindClock ? (m.kindClock/4)%2 : 0) : m.passive() ? (m.kind==ClippedSheep ? 4 : 0)+pose : isLeaping(m) ? 1 : 0, x, y, mirror);
                    if (m.kind==4 && m.kindClock) fabric(fleece(m),x,y,m.kindClock);
                }
            }
        }
        if(s.depth==KnightHall&&s.knight.phase!=KnightPhase::Beaten){
            const auto&k=s.knight;int x=(k.x-s.x+cx)*cell-ox,y=(k.y-s.y+cy)*cell-oy;
            if(x>-cell&&y>-cell&&x<W&&y<rows*cell){
                if(k.phase==KnightPhase::Statue)arc::draw(mono?art::knight_statue:colorart::knight_statue,0,x,y);
                else {const auto&sp=mono?(k.hp<=2500?art::obsidian_knight_broken:art::obsidian_knight_armored):
                    (k.hp<=2500?colorart::obsidian_knight_broken:colorart::obsidian_knight_armored);
                    arc::draw(sp,s.turn/4%sp.frames,x,y);arc::line(x,y,x+(cell-1)*k.hp/KnightHealth,y,7);}
            }
            for(const auto&p:k.fire)if(p.life){int xx=(p.x-s.x*256)*cell/256+cx*cell-ox,yy=(p.y-s.y*256)*cell/256+cy*cell-oy;
                if(xx>=0&&yy>=0&&xx<W&&yy<rows*cell)arc::rect(xx,yy,2,2,7);}
        }
        if (s.depth == Sky && s.wizard.phase == WizardPhase::Active) {
            const auto &w=s.wizard;
            int x=(w.x-s.x+cx)*cell-ox,y=(w.y-s.y+cy)*cell-oy;
            if(x>-cell && y>-cell && x<W && y<rows*cell) {
                arc::draw(mono ? art::air_wizard : colorart::air_wizard, (s.turn/4)%4, x,y);
                arc::line(x,y,x+(w.hp*(cell-1))/WizardHealth,y,7);
            }
            for(const auto &p:w.sparks) if(p.life) {
                int px=(p.x-(s.x-cx)*256)*cell/256-ox,py=(p.y-(s.y-cy)*256)*cell/256-oy;
                if(px>=0 && py>=0 && px<W-1 && py<rows*cell-1) arc::rect(px,py,2,2,7);
            }
        }
        auto drawArrow = [&](const ArrowFlight &p) {
            if (!p.life || p.depth != s.depth)
                return;
            int x = (p.x - (s.x - cx) * 16) * cell / 16 - ox, y = (p.y - (s.y - cy) * 16) * cell / 16 - oy;
            if (x < 1 || y < 1 || x >= W - 1 || y >= rows * cell - 1)
                return;
            arc::line(x, y, x - 2 * p.dx, y - 2 * p.dy, 7);
        };
        for(const auto&p:s.enemyShots)drawArrow(p);
        drawArrow(s.archery.shot);
        if (network.playing) {
            for (unsigned seat = 0; seat < 4; seat++) {
                if (seat == network.link.slot || network.remoteView().map[seat] >= 4)
                    continue;
                const auto &peer = network.remoteView().players[network.remoteView().map[seat]];
                drawArrow(peer.archery.shot);
                if (peer.depth != s.depth)
                    continue;
                int x = (peer.x - s.x + cx) * cell - ox, y = (peer.y - s.y + cy) * cell - oy;
                x += peer.pixelX * cell / 16;
                y += peer.pixelY * cell / 16;
                if (x > -cell && x < W && y > -cell && y < rows * cell) {
                    unsigned phase = (peer.steps >> 3) & 1;
                    arc::draw(mono ? art::hero : colorart::hero, peer.dy > 0 ? 0 : peer.dy < 0 ? 1 : 2 + phase, x, y,
                              peer.dx < 0 || (!peer.dx && phase) ? ARC_FLIP_X : 0);
                    arc::rect(x, y, cell, cell, 7);
                }
            }
        }
        unsigned fr = s.dy > 0 ? 0 : s.dy < 0 ? 1 : 2 + ((s.steps >> 3) & 1);
        unsigned flip = (s.dx < 0 || (!s.dx && ((s.steps >> 3) & 1))) ? ARC_FLIP_X : 0;
        playerSprite(skin,fr,cx*cell,cy*cell,flip);
        if(s.effects.shirt!=Iregclothes) fabric(s.effects.shirt,cx*cell,cy*cell,unsigned(s.effects.shirt));
        if (swingTicks && s.turn-swingStart<swingTicks) swingDraw(cx*cell,cy*cell);
        if (s.ground.count) groundDraw(cx,cy,ox,oy);
        if(dark)for(int y=top;y<bottom;y++)for(int x=left;x<right;x++)if(!light.sees(x-left,y-top))
            for(int j=1;j<cell;j+=3)arc::line(x*cell-ox,y*cell+j-oy,(x+1)*cell-1-ox,y*cell+j-oy,0);
        arc::sys().gfx->clip(0, 0, W, H);
        arc::game_ui::Painter ui(arc::sys());
        char hud[36];
        snprintf(hud, sizeof hud, "HP:%u  L:%d  W:%u", unsigned(s.hp), elevation(s.depth),
                 unsigned(s.items[Iwood]));
        if(s.hearts)snprintf(hud,sizeof hud,"HP:%u/%u L:%d",unsigned(s.hp),healthCeiling(s.hearts),elevation(s.depth));
        if(s.armor.rank)snprintf(hud,sizeof hud,"HP:%u AR:%u L:%d",unsigned(s.hp),unsigned(s.armor.points),elevation(s.depth));
        if(s.depth==Surface)snprintf(hud,sizeof hud,"HP:%u/%u %s %lu",unsigned(s.hp),healthCeiling(s.hearts),dayLabel(dayAt(s.turn).phase),1ul+s.turn/TurnsPerDay);
        if (preferences&1)
            snprintf(hud,sizeof hud,"HP%u %d,%d",unsigned(s.hp),int(s.x),int(s.y));
        if(s.depth==Dungeon && s.x==(s.seed&1?4:12)&&s.y==(s.seed&1?-6:2)&&game.tile(s.x,s.y,Dungeon)==openobsidiandoor)
            snprintf(hud,sizeof hud,"Face north; A: hall");
        if(s.depth==KnightHall&&s.x==0&&s.y==3)snprintf(hud,sizeof hud,"Face south; A: exit");
        if(s.heldLamp!=Lamp::None)snprintf(hud,sizeof hud,"HP:%u Lamp  A:place",unsigned(s.hp));
        if (s.archery.equipped)
            snprintf(hud, sizeof hud, "Bow: A   Arrows:%u", unsigned(s.items[Iarrow]));
        if(s.fishingLine.active)snprintf(hud,sizeof hud,"Fishing %u: A wait",unsigned(s.fishingLine.ticks));
        else if(game.notice==Notice::FishLanded)snprintf(hud,sizeof hud,"Caught: %s",names[game.resultItem]);
        if(s.bedVotes && network.playing && network.link.slot<4){
            unsigned ready=0,total=0;
            for(auto ix:network.remoteView().map)if(ix<4){++total;if(s.bedVotes&(1u<<ix))++ready;}
            auto ix=network.remoteView().map[network.link.slot];bool me=ix<4 && (s.bedVotes&(1u<<ix));
            snprintf(hud,sizeof hud,me?"Bed %u/%u A:cancel":"Bed %u/%u: use bed",ready,total);
        } else if(bedTile(game.tile(s.targetX(),s.targetY(),s.depth))){
            const auto time=dayAt(s.turn);auto allow=bedPermission(false,time.ticks,time.pastFirst);
            if(allow.allowed) snprintf(hud,sizeof hud,"Bed: A to sleep");
            else snprintf(hud,sizeof hud,"Bed: wait %u turns",unsigned((allow.remainingSeconds+2)/3));
        }
        equipped=s.pack.hand.qty?s.pack.hand.item:ITEM_COUNT;
        if (equipped!=ITEM_COUNT)
            snprintf(hud,sizeof hud,">%s x%u",names[equipped],unsigned(s.pack.hand.qty));
        if (equipped==Iwateringcan) snprintf(hud,sizeof hud,"Water %u/1800",unsigned(s.pack.hand.wear));
        if(equipped==ITEM_COUNT && !s.bedVotes && !s.fishingLine.active) {
            static const char *const labels[]={"Speed","Light","Swim","Energy","Regen","Lava","Haste"};
            for(unsigned k=0;k<Effects::Count;++k) {
                unsigned i=(k+s.turn/90)%Effects::Count;
                if(s.effects.ticks[i]) {
                    snprintf(hud,sizeof hud,"HP:%u %s %us",unsigned(s.hp),labels[i],(s.effects.ticks[i]+59u)/60u);
                    break;
                }
            }
        }
        ui.label({1, H - 7, W - 2, 7}, hud);
    } else {
        itemDraw();
    }
    arc::endFrame();
}
} // namespace handheld
