#include "adapters/screen.h"
#include "generated/menuart.h"
#include "storage/online_catalog.h"

namespace handheld {
int Screen::count() const {
    switch (mode) {
    case Home: return 6;
    case Settings: return 6;
    case Skins:
    case Help: return 4;
    case Pause: return 5;
    case Awards: return int(AwardCount);
    case Slots: return hostingSlot ? 4 : 3;
    case TestRooms:
        return 3;
    case OnlineMenu:
        return 4;
    default:
        return 2;
    }
}

void Screen::page(int n) {
    mode = n;
    swingTicks=0;
    selection = 0;
    if (n==Worlds) { firstShown=-1; refreshWorlds(); }
}

void Screen::info(const char *msg, int back) {
    detail = msg;
    returnTo = back;
    page(Info);
}

void Screen::startConnection(int choice) {
    network.begin(game, choice);
    if (network.step == coop::Client::Solo)
        info(network.status(), Home);
    else
        mode = 4;
}

void Screen::leaveWorld() {
    if (network.step != coop::Client::Solo) {
        network.stop(game);
        page(network.step == coop::Client::Solo ? Home : 4);
    } else {
        game.dirty = false;
        loadedWorld = false;
        page(Home);
    }
}

void Screen::menuInput(bool u, bool d, bool l, bool r) {
    bool a = arc::pressed(ARC_BTN_A), b = arc::pressed(ARC_BTN_B);
    if (worldInput(u,d,l,r,a,b)) return;
    if (mode==Controls) {
        if (b || a) { page(Settings); selection=5; }
        return;
    }
    if (mode==Home && l) {
        hostingSlot=false;
        ArcSaveEntry entry{};
        page(arc::sys().saves->list(0,&entry)<0 ? Temporary : Slots);
        return;
    }
    if (mode==Home && r) { page(Multi); return; }
    if (mode==ConfirmLeave) {
        if (u || d) selection=1-selection;
        if (b || (a && !selection)) { page(Pause); selection=4; }
        else if (a) leaveWorld();
        return;
    }
    if (mode==Book) {
        const auto &entry=menuart::books[book<4 ? book+(mono?0:4) : book+4+(mono?0:2)];
        if (b && book>=4) page(0);
        else if (b) { page(Help); selection=book; }
        else if (l && selection) --selection;
        else if (r && unsigned(selection+1)<entry.pages) ++selection;
        return;
    }
    if (mode==Skins) {
        if (u || d) selection=(selection+(d?1:3))%4;
        if (a && !b) {
            skin=uint8_t(selection);
            skinConfirmed=true;
            if (!arc::saveWrite("skin",skin)) { info("Session skin only",Home); return; }
        }
        if (a || b) { page(Home); selection=2; }
        return;
    }
    if (mode==Settings || mode==Awards || mode==Help) {
        if (b) { page(origin); selection=originRow; return; }
        if (u || d) selection=(selection+count()+(d?1:-1))%count();
        if (mode==Settings && (a || l || r)) {
            if (selection==5) { page(Controls); return; }
            preferences ^= 1u<<selection;
            if (!arc::saveWrite("preferences",preferences)) info("Session setting only",Settings);
        } else if (mode==Help && a) { book=selection; page(Book); }
        return;
    }
    if (mode == Temporary) {
        if (b) page(Home);
        else if (a) {
            maps.slot = -1;
            game.start(0x100u);
            game.dirty = false;
            loadedWorld = true; equipped=ITEM_COUNT;
            page(0);
        }
        return;
    }
    if (mode == Info) {
        if (b || a)
            page(returnTo);
        return;
    }
    if (mode==Slots && hostingSlot && (selection==3 || maps.exists(selection)) && r) { page(Worlds); return; }
    if(mode==Slots && selection<3 && (l || (r && !maps.hasCheckpoint(selection))) && !maps.exists(selection)){
        chosenGenerator=r?3:2;
        backupSlot=selection; chosenSeed=0x100u+uint32_t(selection)*0x10001u;
        codeIndex=15;deathChestChoice=false;page(WorldSeed);return;
    }
    if(mode==DeathChoice){
        if(b){page(Slots);selection=backupSlot;return;}
        if(u||d)selection=1-selection;
        if(a){deathChestChoice=selection==1;page(WorldSeed);}
        return;
    }
    if(mode==WorldSeed){
        if(b){page(DeathChoice);selection=deathChestChoice?1:0;return;}
        if(l||r)codeIndex=(codeIndex+(r?1:15))%16;
        unsigned shift=(15-unsigned(codeIndex))*4;
        if(u||d){uint64_t mask=uint64_t(15)<<shift;
            unsigned digit=unsigned((chosenSeed>>shift)&15u);
            chosenSeed=(chosenSeed&~mask)|(uint64_t((digit+(u?1:15))%16)<<shift);}
        if(a){
            if(!maps.createSeeded(backupSlot,chosenSeed,game,chosenGenerator,deathChestChoice)){info("World not created",Slots);return;}
            loadedWorld=true;equipped=ITEM_COUNT;game.dirty=false;
            if(hostingSlot)startConnection(0);else page(0);
        }
        return;
    }
    if(mode==Slots && r && !hostingSlot){
        managingCheckpoint=false;backupSlot=selection;page(MapBackup);return;
    }
    if(mode==MapBackup){
        if(b){
            if (managingCheckpoint) { page(Manage); selection=3; }
            else { page(Slots); selection=backupSlot; }
            return;
        }
        if(u||d)selection=1-selection;
        if(a){
            if(!selection){
                if(!maps.exists(backupSlot))info("No saved world",MapBackup);
                else if(maps.hasCheckpoint(backupSlot))page(ConfirmBackup);
                else info(maps.checkpoint(backupSlot)?"Checkpoint saved":"Save unreadable",MapBackup);
            } else if(!maps.hasCheckpoint(backupSlot))info("No checkpoint",MapBackup);
            else page(ConfirmRestore);
        }
        return;
    }
    if(mode==ConfirmRestore || mode==ConfirmBackup){
        if(b){page(MapBackup);return;}
        if(a){
            const bool recovering=mode==ConfirmRestore;
            const bool ok=recovering?maps.restore(backupSlot):maps.checkpoint(backupSlot);
            if(ok && recovering){game.dirty=false;maps.slot=-1;loadedWorld=false;}
            info(ok?(recovering?"World restored":"Checkpoint saved"):"Failed; kept old",MapBackup);
        }
        return;
    }
    if (mode == JoinCode) {
        if (b) {
            page(OnlineMenu);
            return;
        }
        if (l || r)
            codeIndex = (codeIndex + (r ? 1 : 11)) % 12;
        if (u || d) {
            static const char sym[] = "0123456789abcdef";
            int j = 0;
            while (j < 16 && sym[j] != code[codeIndex])
                ++j;
            code[codeIndex] = sym[(j + (u ? 1 : 15)) % 16];
        }
        if (a) {
            network.inviteCode(code);
            startConnection(3);
        }
        return;
    }
    if (b) {
        if (mode == Pause) {
            page(0);
            return;
        }
        if (mode == Slots)
            page(hostingSlot ? Near : Home);
        else if (mode == Near || mode == OnlineMenu)
            page(Multi);
        else if (mode == TestRooms)
            page(OnlineMenu);
        else
            page(Home);
        return;
    }
    if (u || d)
        selection = (selection + (d ? 1 : -1) + count()) % count();
    if (!a)
        return;
    switch (mode) {
    case Home:
        if (selection==5) quit=true;
        else if (selection) {
            origin=Home;
            originRow=selection;
            page(selection==1 ? Settings : selection==2 ? Skins : selection==3 ? Awards : Help);
            if (mode==Skins) selection=skin;
        } else {
            openPlay();
        }
        break;
    case Multi:
        page(selection ? Near : OnlineMenu);
        break;
    case Near:
        if (selection)
            startConnection(1);
        else {
            hostingSlot = true;
            ArcSaveEntry entry{};
            if (arc::sys().saves->list(0, &entry) < 0)
                info("Install to host", Near);
            else
                page(Slots);
        }
        break;
    case Slots:
        if (hostingSlot && selection==3) { page(Worlds); break; }
        if (!maps.select(selection, game)) {
            info("Save unreadable", Slots);
            break;
        }
        loadedWorld = true; equipped=ITEM_COUNT;
        if (game.dirty && !maps.save(game)) {
            info("Save failed", Slots);
            break;
        }
        game.dirty = false;
        if (hostingSlot)
            startConnection(0);
        else
            page(0);
        break;
    case OnlineMenu:
        if (selection < 2) {
            persistent::Page result{};
            auto catalog = persistent::productionCatalog();
            persistent::ListedWorld spec{};
            const auto state = selection ? catalog.make("New world", 0x100, 0, spec) : catalog.list(result);
            if (state == persistent::Status::Unavailable)
                info("Cloud not connected", OnlineMenu);
            else
                info("Catalog not ready", OnlineMenu);
        } else if (selection == 2) {
            codeIndex = 0;
            page(JoinCode);
        } else
            page(TestRooms);
        break;
    case TestRooms:
        if (selection == 1) {
            codeIndex = 0;
            page(JoinCode);
        } else
            startConnection(selection == 0 ? 2 : 4);
        break;
    case Pause:
        if (!selection) {
            page(0);
            break;
        }
        if (selection==4) page(ConfirmLeave);
        else if (selection==3) {
            if (network.step!=coop::Client::Solo) info("Host saves the world",Pause);
            else if (maps.slot<0) info("Temporary world",Pause);
            else if (!maps.save(game)) info("Save failed",Pause);
            else { game.dirty=false; page(0); }
        } else {
            origin=Pause;
            originRow=selection;
            page(selection==1 ? Settings : Awards);
        }
        break;
    }
}
} // namespace handheld
