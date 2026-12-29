#include "adapters/screen.h"
#include <arclet/game_ui.h>

namespace handheld {
namespace {
localmaps::Key titleKey(int slot) { return localmaps::Key("title",slot); }
void defaultName(int slot,char (&out)[37]) {
    if (slot<26) snprintf(out,sizeof out,"World %c",'A'+slot);
    else snprintf(out,sizeof out,"World %u",unsigned(slot)+1);
}
constexpr char letters[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-!\"#%/()=+,";
constexpr int columns=10, keys=3+sizeof(letters)-1;
void title(int slot,char (&out)[37]) {
    if (!arc::saveRead(titleKey(slot),out) || !*out)
        defaultName(slot,out);
    out[36]=0;
}
int freeSlot(localmaps::Maps &maps) {
    for (int i=0;i<INT32_MAX;++i)
        if (!maps.exists(i) && !maps.hasCheckpoint(i)) return i;
    return -1;
}
bool unique(const char *name,int exclude) {
    if (!*name) return false;
    ArcSaveEntry entry{};
    for (unsigned index=0;;++index) {
        int result=arc::sys().saves->list(index,&entry);
        if (result<=0) return result==0;
        int slot=localmaps::slotNumber(entry.name);
        if (slot<0 || slot==exclude) continue;
        char other[37];
        title(slot,other);
        auto fold=[](char c){ return c>='A' && c<='Z' ? c+32 : int(c); };
        int j=0;
        while (name[j] && fold(name[j])==fold(other[j])) ++j;
        if (!name[j] && !other[j]) return false;
    }
}

// Only the visible rows occupy RAM. Never enumerate flash on idle frames.
int available(int first=0,int *slots=nullptr) {
    ArcSaveEntry entry{};
    int n=0;
    for (unsigned i=0;;++i) {
        int result=arc::sys().saves->list(i,&entry);
        if (result<=0) return result<0?-1:n;
        int slot=localmaps::slotNumber(entry.name);
        if (slot<0) continue;
        if (slots && n>=first && n-first<6) slots[n-first]=slot;
        ++n;
    }
}
}

void Screen::refreshWorlds() {
    int first=selection<(mono?4:6)?0:selection-(mono?3:5);
    if (first==firstShown) return;
    firstShown=first;
    worldCount=available(first,shown);
    if (worldCount<0) info("Cannot list worlds",Home);
    else if (!worldCount || selection>=worldCount) page(hostingSlot?Slots:Home);
    else for (int i=0;i<(mono?4:6) && first+i<worldCount;++i)
        title(shown[i],shownNames[i]);
}

void Screen::openPlay() {
    hostingSlot=false;
    ArcSaveEntry entry{};
    if (arc::sys().saves->list(0,&entry)<0) { page(Temporary); return; }
    int count=available();
    if (count<0) info("Cannot list worlds",Home);
    else if (count) page(PlayMenu);
    else newWorld();
}

void Screen::newWorld() {
    worldSlot=freeSlot(maps);
    if (worldSlot<0) { info("No free slot",Home); return; }
    defaultName(worldSlot,worldName);
    seedText[0]=0;
    chosenGenerator=2;
    deathChestChoice=false;
    page(Generate);
}

bool Screen::worldInput(bool u,bool d,bool l,bool r,bool a,bool b) {
    if (mode<PlayMenu) return false;
    if (mode==Keyboard) {
        bool seed=editFrom==Generate && editRow==1;
        if (l || r) selection=(selection+keys+(r?1:-1))%keys;
        if (u) selection=selection<columns ? selection+((keys-1-selection)/columns)*columns : selection-columns;
        if (d) selection=selection+columns>=keys ? selection%columns : selection+columns;
        if (b) { page(editFrom); selection=editRow; return true; }
        if (!a) return true;
        unsigned n=__builtin_strlen(edit);
        if (selection==1) { if (n) edit[n-1]=0; return true; }
        if (selection>=2) {
            char c=selection==2?' ':letters[selection-3];
            if (n<(seed?20u:36u) && !(seed && c==' ') && !(!seed && c=='/')) {
                edit[n]=c; edit[n+1]=0;
            }
            return true;
        }
        if (editFrom==1 || editFrom==2) {
            page(editFrom);
            selection=editRow;
            for (int i=0;i<rows.count;++i) {
                int id=rows.ids[i];
                auto name=names[mode==1?int(recipes[id].out):id];
                for (auto start=name;*start;++start) {
                    unsigned j=0;
                    while (edit[j] && start[j]) {
                        char c=edit[j];
                        if (c>='A' && c<='Z') c+='a'-'A';
                        char t=start[j];
                        if (t>='A' && t<='Z') t+='a'-'A';
                        if (c!=t) break;
                        ++j;
                    }
                    if (!edit[j]) { selection=i; return true; }
                }
            }
            return true;
        }
        if (editFrom==Generate) {
            if (seed) __builtin_memcpy(seedText,edit,sizeof seedText);
            else __builtin_memcpy(worldName,edit,sizeof worldName);
            page(Generate); selection=editRow;
        } else {
            bool copying=editRow==1;
            int dest=copying ? freeSlot(maps) : worldSlot;
            if (dest<0 || !unique(edit,copying?-1:worldSlot)) {
                info(dest<0?"No free slot":"Invalid or used name",Manage);
                return true;
            }
            if (copying && !maps.duplicate(worldSlot,dest)) { info("Copy failed",Manage); return true; }
            if (!arc::saveWrite(titleKey(dest),edit)) {
                info(copying?"Copy kept, no name":"Rename failed",Worlds);
                return true;
            }
            page(Worlds);
        }
        return true;
    }
    int n=mode==Worlds?worldCount:mode==Generate?7:mode==Manage?4:2;
    if (!n) { page(Home); return true; }
    if (u || d) {
        selection=(selection+n+(u?-1:1))%n;
        if (mode==Worlds) { refreshWorlds(); return true; }
    }
    if (b) {
        if (mode==Worlds && hostingSlot) page(Slots);
        else if (mode==Generate || mode==Worlds) {
            if (available()) page(PlayMenu); else page(Home);
        } else page(mode==DeleteWorld?Manage:mode==Manage?Worlds:Home);
        return true;
    }
    if (mode==Generate && (a||l||r)) {
        unsigned code=preset(chosenGenerator),type=code%4,theme=code/4;
        bool villages=withVillages(chosenGenerator);
        if (selection==2) { chosenGenerator=generatorId(type,(theme+(l?4:1))%5,villages); return true; }
        if (selection==3) { chosenGenerator=generatorId((type+(l?3:1))%4,theme,villages); return true; }
        if (selection==4) { chosenGenerator=generatorId(type,theme,!villages); return true; }
        if (selection==5) { deathChestChoice=!deathChestChoice; return true; }
    }
    if (!a && !(mode==Worlds && r && !hostingSlot)) return true;
    if (mode==PlayMenu) {
        if (selection) newWorld(); else page(Worlds);
    } else if (mode==Worlds) {
        worldSlot=shown[selection-firstShown];
        if (r && !hostingSlot) page(Manage);
        else if (!maps.select(worldSlot,game)) info("Save unreadable",Worlds);
        else { loadedWorld=true; equipped=ITEM_COUNT; if (hostingSlot) startConnection(0); else page(0); }
    } else if (mode==DeleteWorld) {
        if (!selection) page(Manage);
        else if (!maps.erase(worldSlot)) info("Delete failed",Worlds);
        else {
            arc::sys().saves->remove(titleKey(worldSlot));
            game.dirty=false; loadedWorld=false;
            page(available()?Worlds:Home);
        }
    } else if (mode==Manage && selection==2) page(DeleteWorld);
    else if (mode==Manage && selection==3) { backupSlot=worldSlot; managingCheckpoint=true; page(MapBackup); }
    else if (mode==Generate && selection==6) {
        auto result=parseSeed(seedText,chosenSeed);
        if (result==SeedResult::Invalid) { info("Invalid seed",Generate); return true; }
        if (result==SeedResult::Random) {
            auto rng=arc::sys().core->random32;
            chosenSeed=uint64_t(rng())<<32;
            chosenSeed|=rng();
        }
        if (!unique(worldName,-1)) { info("Invalid or used name",Generate); return true; }
        if (!maps.createSeeded(worldSlot,chosenSeed,game,chosenGenerator,deathChestChoice)) {
            info("World not created",Home); return true;
        }
        equipped=ITEM_COUNT;
        loadedWorld=true; game.dirty=false;
        if (!arc::saveWrite(titleKey(worldSlot),worldName)) info("Saved without name",0);
        else page(0);
    } else {
        editFrom=mode; editRow=selection;
        if (mode==Manage) title(worldSlot,edit);
        else __builtin_strcpy(edit,selection?seedText:worldName);
        page(Keyboard);
    }
    return true;
}

void Screen::worldDraw() {
    arc::game_ui::Painter ui(arc::sys());
    int w=arc::width(),h=arc::height();
    if (mode==Keyboard) {
        int length=int(__builtin_strlen(edit)),max=mono?20:25;
        ui.label({1,0,w-2,8},!length && (editFrom==1 || editFrom==2)?"Search":edit+(length>max?length-max:0));
        int rows=mono?4:8,first=selection/columns>=rows?selection/columns-rows+1:0;
        for (int i=first*columns;i<keys && i<(first+rows)*columns;++i) {
            char glyph[2]={i==0?'#':i==1?'<':i==2?'_':letters[i-3],0};
            ui.button({i%columns*(w/columns),10+(i/columns-first)*(mono?11:12),w/columns,10},glyph,i==selection);
        }
        ui.softkeys({0,h-8,w,8},"# OK  < Del","B:back");
        return;
    }
    int n=mode==Worlds?worldCount:mode==Generate?7:mode==Manage?4:2;
    const char *header=mode==Worlds?"Load World":mode==PlayMenu?"Play":mode==Generate?"World Gen Options":
                       mode==Manage?"Manage World":"Delete + checkpoint?";
    ui.label({1,0,w-2,8},header);
    static constexpr const char *themes[]={"Normal","Forest","Desert","Plain","Hell"};
    static constexpr const char *types[]={"Island","Box","Mountain","Irregular"};
    int visible=mono?4:6;
    int first=selection>=visible ? selection-visible+1 : 0;
    for (int i=first;i<n && i<first+visible;++i) {
        char line[52]{};
        const char *text=line;
        if (mode==Worlds) {
            text=shownNames[i-firstShown];
        } else if (mode==PlayMenu) text=i?"New World":"Load World";
        else if (mode==DeleteWorld) text=i?"Delete World":"Cancel";
        else if (mode==Manage) text=i==0?"Rename":i==1?"Copy":i==2?"Delete":"Checkpoint";
        else if (!i) snprintf(line,sizeof line,"Name %s",worldName);
        else if (i==1) snprintf(line,sizeof line,"Seed %s",*seedText?seedText:"Random");
        else if (i==2) snprintf(line,sizeof line,"Theme %s",themes[preset(chosenGenerator)/4]);
        else if (i==3) snprintf(line,sizeof line,"Type %s",types[preset(chosenGenerator)%4]);
        else if (i==4) text=withVillages(chosenGenerator)?"Villages On":"Villages Off";
        else if (i==5) text=deathChestChoice?"Death chest":"Keep inventory";
        else text="Create World";
        ui.button({1,10+(i-first)*(mono?11:17),w-2,mono?10:16},text,i==selection);
    }
    ui.softkeys({0,h-8,w,8},mode==Worlds?(hostingSlot?"A:host":"A:load > Edit"):mode==Generate?"A:edit  Up:last":"A:select","B:back");
}
} // namespace handheld
