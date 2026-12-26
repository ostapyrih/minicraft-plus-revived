// Use the real Maps, world and wire code with a fault-injecting ArcSavesApi.
#include "adapters/local_maps.h"
#include "domain/chests.h"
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
    Maps m;
    Game g;
    assert(m.select(1,g));
    for (int i=0;i<MAX_EDITS-16;++i) assert(set(g.s,i,4,0,floorplank));
    assert(m.save(g) && m.select(1,g) && m.records && !g.s.count);
    room=m.stage;
    assert(m.expand(room) && room.g.s.count==MAX_EDITS-16);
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
    auto original=disk.at("map_a");
    room=m.stage;
    assert(!m.expand(room) && disk.at("map_a")==original);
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
