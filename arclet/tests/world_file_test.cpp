// Use the real Maps, world and wire code with a fault-injecting ArcSavesApi.
#include "adapters/local_maps.h"
#include "domain/chests.h"
#include "domain/food.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <string>
#include <vector>
#include <cstring>

using namespace localmaps;
const ArcSys *arc_sys;
std::map<std::string,std::vector<uint8_t>> disk;
std::vector<uint8_t> pending;
std::string writing;
int failAfter = -1;
uint32_t expected;
int main(int argc, char **argv) {
    Session room;
    room.open(256);
    for (unsigned i=0;i<4;i++) {
        assert(room.join(i,100+i));
        room.players[i].stamina=3;
        assert(room.cmd(i,1,Right,1));
    }
    assert(room.g.s.turn==0);
    room.advance(10);
    assert(room.g.s.turn==10);
    for (auto &p:room.players) assert(p.stamina==4);
    room.leave(0);
    room.advance(10);
    assert(room.g.s.turn==20 && room.players[0].stamina==4);
    for (int i=1;i<4;i++) assert(room.players[i].stamina==5);
    ArcSavesApi api{};
    ArcSys sys{};
    sys.saves = &api;
    arc_sys = &sys;
    api.list = [](uint32_t i, ArcSaveEntry *out) {
        if (i>=disk.size()) return 0;
        auto it = disk.begin();
        std::advance(it,i);
        strcpy(out->name,it->first.c_str());
        out->size=it->second.size();
        return 1;
    };
    api.read = [](const char *key,uint32_t offset,void *dst,uint32_t n) {
        auto it=disk.find(key);
        if (it==disk.end()) return -5;
        if (offset >= it->second.size()) return 0;
        n=std::min(n,unsigned(it->second.size()-offset));
        memcpy(dst,it->second.data()+offset,n);
        return int(n);
    };
    api.begin = [](const char *key,uint32_t size) {
        assert(writing.empty());
        writing=key;
        expected=size;
        pending.clear();
        return 0;
    };
    api.append = [](const void *bytes,uint32_t n) {
        if (failAfter==0) return -4;
        if (failAfter>0) --failAfter;
        auto p=static_cast<const uint8_t*>(bytes);
        pending.insert(pending.end(),p,p+n);
        return int(n);
    };
    api.finish = [](int commit) {
        if (commit) {
            assert(expected==pending.size());
            disk[writing]=pending;
        }
        writing.clear();
        return 0;
    };
    // A held stack and two copies of the same tool used to lose their slot
    // metadata after filling a bucket in a full inventory.
    for (int n=1;n<=3;++n) {
        Maps original;
        Game player;
        int slot=100+n;
        assert(original.select(slot,player));
        auto &s=player.s;
        assert(set(s,0,1,Surface,water));
        Item item=n==3?Iwoodfishingrod:Iemptybucket;
        give(s,item,n==2?2:1);
        assert(equipSlot(s,0));
        if (n==2) {
            give(s,Iironpickaxe,2);
            s.pack.slots[1].wear=7;
            give(s,Iworkbench,25);
        }
        assert(player.useItem(item) && s.pack.sync(s.items,s.wear));
        if (n==3) assert(s.fishingLine.active && discard(s,BagSlots,false));
        assert(original.save(player));
        Maps cold;
        Game restored;
        assert(cold.select(slot,restored));
        auto &a=restored.s;
        assert(a.pack.matches(a.items,a.wear));
        if (n==1) assert(a.pack.hand.qty==1 && a.pack.hand.item==Iwaterbucket && !a.pack.count);
        if (n==2) {
            assert(a.pack.hand.qty==1 && a.pack.hand.item==Iemptybucket && a.pack.count==27);
            assert(a.ground.count==1 && a.ground.entries[0].stack.item==Iwaterbucket);
            assert(a.pack.slots[0].wear==0 && a.pack.slots[1].wear==7);
        }
        if (n==3) assert(!a.fishingLine.active && a.ground.count==1 && !a.items[Iwoodfishingrod]);
        disk.clear();
    }
    Maps m;
    Game g;
    // Keep mobs from more chunks than there are live slots, including the
    // negative seam. Rollback must preserve both the file and live pool.
    assert(m.select(2,g));
    for (auto &mob:g.s.mobs) mob={};
    for (int i=-12;i<12;i++) {
        g.s.x=i*64;
        assert(m.prepare(g));
        g.s.mobs[0]={int16_t(i*64-1),3,Surface,Skeleton,9,10,0,0,83};
    }
    assert(m.save(g));
    auto snapshot=disk.at("map_c");
    g.s.x=-12*64;
    failAfter=1;
    assert(!m.prepare(g) && disk.at("map_c")==snapshot && g.s.mobs[0].x==11*64-1);
    failAfter=-1;
    assert(m.prepare(g));
    for (int i=-12;i<12;i++) {
        g.s.x=i*64;
        assert(m.prepare(g));
        auto *mob=g.mob(g.s.x-1,3);
        assert(mob && mob->hp==9 && mob->kindClock==83 && mob->hurtTime==10);
    }
    g.s.depth=IronCave;
    assert(m.prepare(g));
    for(int i=0;i<20;i++)g.tick();
    g.s.depth=Surface;
    assert(m.prepare(g));
    assert(g.mob(g.s.x-1,3)->hurtTime==10);
    for(int i=0;i<7;i++)g.tick();
    g.s.x=-12*64;
    assert(m.prepare(g) && m.save(g) && m.select(2,g));
    auto *woken=g.mob(g.s.x-1,3);
    assert(woken && woken->hurtTime==3 && woken->kindClock==76);
    woken->hp=0;
    g.s.x=0;assert(m.prepare(g));
    g.s.x=-12*64;assert(m.prepare(g) && !g.mob(g.s.x-1,3));
    // A dense active neighbourhood must survive the wide plot codec and
    // file eviction. Idle time on a different floor leaves every age intact.
    assert(m.select(1,g));
    for (int y=-4;y<=4;y++) for (int x=-4;x<=4;x++) {
        assert(set(g.s,x,y,0,treesapling));
        auto index=g.s.count;
        g.s.plots[index-1]={uint8_t(index),1};
    }
    assert(m.save(g) && m.select(1,g));
    assert(plotAt(g.s,4,4,0)->data==1);
    g.s.depth=IronCave;
    for(int tick=0;tick<60;++tick) g.tick();
    for(auto &plot:g.s.plots) if(plot.anchor)assert(plot.data==1);
    g.s.depth=Surface;
    g.tick();
    int total=0;
    for(auto &plot:g.s.plots) if(plot.anchor)total+=plot.data;
    assert(total==81+10);
    disk.erase("map_b");
    TileWindow regions[4];
    assert(m.select(1,g));
    for (int i=0;i<MAX_EDITS-16;++i) assert(set(g.s,i,4,0,floorplank));
    assert(m.save(g) && m.select(1,g) && m.records && !g.s.count);
    room=m.stage;
    assert(room.join(0,100) && m.put(room,regions));
    assert(regions[0].cells[regions[0].index(3,4,0)]==floorplank);
    assert(m.select(0,g));
    for (int i=0;i<1200;++i) {
        g.s.x=i-600;
        assert(m.prepare(g));
        assert(set(g.s,g.s.x,1,0,i%2?floorplank:wallplank));
        if (i%10==0) {
            assert(placeChest(g,g.s.x,-1));
            for(auto &c:g.s.chests) if(c.anchor && g.s.edits[c.anchor-1].x==g.s.x)
                c.slots[0]={Iwood,uint16_t(i+1),0};
        }
        if (i%3==0) {
            assert(set(g.s,g.s.x,2,0,farmland));
            bool added=false;
            for(auto &p:g.s.plots) if(!p.anchor) {
                p={uint8_t(g.s.count),uint16_t(i%8)};
                added=true;
                break;
            }
            assert(added);
        }
    }
    assert(m.save(g));
    g.s.x=598;
    assert(m.prepare(g) && m.save(g));
    auto original=disk.at("map_a");
    // Four disjoint player regions, including a re-bound radio seat.
    room=m.stage;
    for (int i=0;i<4;i++) {
        assert(room.join((i+1)%4,100+i));
        room.players[i].x=-550+i*310;
        room.players[i].dy=-1;
    }
    assert(m.put(room,regions));
    Publisher pub;
    std::vector<std::vector<uint8_t>> packets;
    do {
        uint8_t bytes[230];
        int n=pub.next(room,bytes);
        assert(n>0 && n<=230);
        packets.emplace_back(bytes,bytes+n);
    } while(pub.page);
    for (unsigned seat=0;seat<4;++seat) {
        Subscriber sub;
        TileWindow visible;
        for (auto i=packets.rbegin();i!=packets.rend();++i) {
            assert(sub.recv(i->data(),i->size(),&visible,seat)==(i+1==packets.rend()));
            assert(!sub.recv(i->data(),i->size(),&visible,seat));
        }
        Game client;
        assert(sub.view.forSeat(seat,client.s));
        client.window=&visible;
        assert(client.s.x==room.players[room.seatMap[seat]].x);
        assert(client.tile(client.s.x+7,1,0)==floorplank);
        assert(client.tile(client.s.x+8,1,0)==wallplank);
        assert(client.s.dy==-1);
        auto *ch=facingChest(client.s);
        assert(ch && countInChest(*ch,Iwood)==unsigned(client.s.x+601));
    }
    disk["map_a"]=original;
    assert(m.select(0,g));
    assert(original.size()>MAX_IMAGE*3);
    assert(m.checkpoint(0));
    failAfter=3;
    assert(!m.save(g) && writing.empty() && original==disk.at("map_a"));
    failAfter=-1;
    Maps reopened;
    Game fresh;
    assert(reopened.select(0,fresh));
    for(int i=1199;i>=0;--i) {
        fresh.s.x=i-600;
        assert(reopened.prepare(fresh));
        assert(fresh.tile(fresh.s.x,1,0)==(i%2?floorplank:wallplank));
        if(i%10==0){
            fresh.s.dy=-1;
            auto chest=facingChest(fresh.s);
            assert(chest && countInChest(*chest,Iwood)==unsigned(i+1));
        }
        if(i%3==0) {
            auto *p=plotAt(fresh.s,fresh.s.x,2,0);
            assert(p && p->data==i%8);
        }
    }
    assert(set(fresh.s,-600,1,0,grass));
    assert(reopened.save(fresh) && m.select(0,g));
    assert(g.tile(-600,1,0)==grass);
    disk["map_a"].back()^=1;
    assert(!m.select(0,g) && !m.save(g));
    assert(m.restore(0) && disk.at("map_a")==original && m.select(0,g));
    disk["restore_b"]=disk.at("restore_a");
    assert(!m.restore(1));
    if(argc==2){
        auto *file=fopen(argv[1],"wb");
        assert(file && fwrite(original.data(),1,original.size(),file)==original.size());
        fclose(file);
    }
    printf("PASS %zu-byte world, 1200 edits, 120 chests, 400 plots, failed write and rollback\n",original.size());
}
