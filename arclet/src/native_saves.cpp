#include "domain/initial_region.h"
#include <stdio.h>
#include "adapters/local_maps.h"
#include "storage/local_roster.h"
#include "domain/chests.h"
#include "domain/slime.h"
#include "domain/creeper.h"

namespace localmaps {
Key::Key(const char *prefix,int slot) {
    if (slot<0) return;
    if (slot<26) snprintf(text,sizeof text,"%s_%c",prefix,'a'+slot);
    else snprintf(text,sizeof text,"%s_z%d",prefix,slot);
}

int slotNumber(const char *key) {
    if (__builtin_strncmp(key,"map_",4) || key[4]<'a' || key[4]>'z') return -1;
    if (!key[5]) return key[4]-'a';
    if (key[4]!='z' || key[5]=='0') return -1;
    int slot=0;
    for (const char *p=key+5;*p;++p) {
        if (*p<'0' || *p>'9' || slot>(INT32_MAX-(*p-'0'))/10) return -1;
        slot=slot*10+(*p-'0');
    }
    return slot>=26 ? slot : -1;
}

namespace {
Key restoreName(int slot) { return Key("restore",slot); }
int lookup(const char *key, unsigned &length) {
    if (!key || !*key) return -1;
    ArcSaveEntry entry{};
    for (unsigned i = 0;; ++i) {
        int result = arc::sys().saves->list(i, &entry);
        if (result <= 0) return result;
        if (!__builtin_strcmp(entry.name, key)) {
            length = entry.size;
            return 1;
        }
    }
}

// One atomic named file. A bounded session header is followed by a variable
// stream of terrain records, then CRC32 over all preceding bytes.
unsigned crc(unsigned value, const uint8_t *data, unsigned size) {
    while (size--) {
        value ^= *data++;
        for (int i = 0; i < 8; ++i)
            value = (value >> 1) ^ (0xedb88320u & (0u - (value & 1u)));
    }
    return value;
}
struct Writer {
    unsigned used = 0, sum = ~0u;
    bool measuring = true;
    // Once the header is sent, reuse its memory for batched cell writes.
    uint8_t *batch = nullptr;
    unsigned queued = 0;
    bool flush() {
        if (queued && arc::sys().saves->append(batch,queued) != int(queued)) return false;
        queued = 0;
        return true;
    }
    bool add(const uint8_t *data, unsigned n) {
        if (n > UINT32_MAX - used) return false;
        used += n;
        if (measuring) return true;
        sum = crc(sum, data, n);
        if (!batch) return arc::sys().saves->append(data,n) == int(n);
        if (n > MAX_IMAGE || (queued+n > MAX_IMAGE && !flush())) return false;
        __builtin_memcpy(batch+queued,data,n);
        queued += n;
        return true;
    }
    bool finish(bool good) {
        uint8_t end[4];
        Write w{end, 4};
        w.u32(~sum);
        good = good && flush() && arc::sys().saves->append(end, 4) == 4;
        return arc::sys().saves->finish(good) == 0 && good;
    }
};
unsigned slotCrc(const char *key) {
    // Preserve the original checksum for A-C. Extended slots bind the
    // checksum to every suffix byte, shared by the primary and checkpoint.
    while (*key && *key!='_') ++key;
    if (!*key) return ~0u;
    unsigned sum=~0u ^ unsigned(*++key);
    while (*++key) sum=crc(sum,reinterpret_cast<const uint8_t*>(key),1);
    return sum;
}
bool verified(const char *key, unsigned length, uint8_t *buffer) {
    if (length < 8) return false;
    auto *api = arc::sys().saves;
    unsigned sum = slotCrc(key), end = length - 4;
    for (unsigned i = 0; i < end;) {
        unsigned n = end-i > MAX_IMAGE ? unsigned(MAX_IMAGE) : end-i;
        if (api->read(key, i, buffer, n) != int(n)) return false;
        sum = crc(sum, buffer, n);
        i += n;
    }
    Read r{buffer, 4};
    return api->read(key, end, buffer, 4) == 4 && r.u32() == ~sum;
}

// Record length, x/y, layer, top tile, substrate (or TILE_COUNT), then
// optional plot data or the occupied chest slots. Never dump a C++ struct.
constexpr unsigned CellBytes = 9 + 5 * CHEST_SLOTS;
bool emitCells(Writer &w, const State &s) {
    uint8_t cell[CellBytes];
    for (int i = 0; i < s.count; ++i) {
        auto &e = s.edits[i];
        if (findEdit(s,e.x,e.y,e.depth) != i) continue;
        Write b{cell, int(sizeof cell)};
        b.u8(0); b.u16(e.x); b.u16(e.y); b.u8(e.depth); b.u8(e.tile);
        Tile base = TILE_COUNT;
        for (int j = i-1; j >= 0; --j) {
            auto &a = s.edits[j];
            if (a.x == e.x && a.y == e.y && a.depth == e.depth) { base = a.tile; break; }
        }
        b.u8(base);
        if (e.tile == chesttile) {
            for (const auto &ch : s.chests) if (ch.anchor == i+1) {
                for (auto &st : ch.slots) if (st.quantity) {
                    b.u8(st.item); b.u16(st.quantity); b.u16(st.wear);
                }
            }
        } else if (hasPlot(e.tile)) {
            for (auto &p : s.plots) if (p.anchor == i+1) b.u16(p.data);
        }
        cell[0] = b.n;
        if (!b.ok || !w.add(cell,b.n)) return false;
    }
    return true;
}

bool hydrate(State &s, Read &r, Edit e, Tile base) {
    if (s.count + 1 + (base != TILE_COUNT) > MAX_EDITS) return false;
    if (base != TILE_COUNT) s.edits[s.count++] = {e.x,e.y,e.depth,base};
    s.edits[s.count++] = e;
    if (hasPlot(e.tile)) {
        for (auto &p : s.plots) if (!p.anchor) {
            p = {uint8_t(s.count), uint16_t(r.u16())};
            return r.ok && r.pos == r.n;
        }
        return false;
    }
    if (e.tile == chesttile) {
        for (auto &ch : s.chests) if (!ch.anchor) {
            ch = {};
            ch.anchor = s.count;
            for (auto &st : ch.slots) {
                if (r.pos == r.n) break;
                st.item = Item(r.u8()); st.quantity = r.u16(); st.wear = r.u16();
                if (!st.quantity || unsigned(st.item) >= ITEM_COUNT) return false;
            }
            return r.ok && r.pos == r.n;
        }
        return false;
    }
    return r.pos == r.n;
}

// A mob record is addressed by signed chunk, floor and local tile index.
// 255 cannot alias a cell floor. No game structs or pointers go to disk.
constexpr unsigned MobTag = 255, MobBytes = 17;
bool writeMob(Writer &w, const Mob &m) {
    ChunkAddress key(m.x,m.y);
    uint8_t bytes[MobBytes];
    Write b{bytes,MobBytes};
    b.u8(MobBytes); b.u16(key.x); b.u16(key.y); b.u8(MobTag);
    b.u8(m.depth); b.u16(key.index);
    b.u8(m.kind); b.u8(m.hp); b.u8(m.hurtTime); b.u8(m.kx); b.u8(m.ky);
    b.u8(m.kindClock); b.u8(m.slimeHeading); b.u8(m.slimeWander);
    return b.ok && b.n == MobBytes && w.add(bytes,b.n);
}

struct Paging {
    Game &world;
    const Session *room;
    State &next;
    unsigned available = 0;
    bool nearby(const Mob &m) const {
        auto close = [&](const auto &a) {
            return a.depth == m.depth && unsigned(m.x-a.x+16)<=32 && unsigned(m.y-a.y+16)<=32;
        };
        if (!room) return close(world.s);
        for (auto index : room->seatMap)
            if (index < 4 && close(room->players[index])) return true;
        return false;
    }
    bool evict(const Mob &m) const {
        return m.hp && !(m.kind == Creeper && m.kindClock) && !nearby(m);
    }
    // Both passes use identical admission order. Only the sizing pass builds
    // the new hot pool, so aborting an append cannot modify the running game.
    bool start(Writer &out) {
        available = 0;
        for (unsigned i=0;i<MAX_MOBS;++i) {
            auto &m=world.s.mobs[i];
            if (evict(m)) {
                if (!writeMob(out,m)) return false;
                if (out.measuring) next.mobs[i]={};
                ++available;
            } else if (!m.hp) ++available;
        }
        return true;
    }
    bool merge(Writer &out, Read &r) {
        int cx=int16_t(r.u16()), cy=int16_t(r.u16());
        if (r.u8()!=MobTag) return false;
        Mob m{};
        m.depth=r.u8();
        int at=r.u16();
        int x=cx*64+at%64, y=cy*64+at/64;
        if (at>=4096 || x < -32000 || x>32000 || y < -32000 || y>32000 || !validLayer(m.depth)) return false;
        m.x=x; m.y=y; m.kind=r.u8(); m.hp=r.u8(); m.hurtTime=r.u8();
        m.kx=int8_t(r.u8()); m.ky=int8_t(r.u8()); m.kindClock=r.u8();
        m.slimeHeading=r.u8(); m.slimeWander=r.u8();
        if (!r.ok || r.pos!=r.n || !m.hp || m.kind>Creeper || !validMobClock(m) ||
            m.hp>(m.kind==Creeper ? 20*creeperRank(m.depth)*creeperRank(m.depth) : 20)) return false;
        advanceDistant(m,world.liveTicks[m.depth]);
        if (!available || !nearby(m)) return writeMob(out,m);
        --available;
        if (!out.measuring) return true;
        for (auto &slot : next.mobs) if (!slot.hp) { slot=m; return true; }
        return false;
    }
};

// Retain the immutable old file until finish(1). Loaded cells shadow disk by
// location, so a changed cell is written exactly once even after many saves.
bool stream(Maps &m, const State &hot, Writer *out, State *near, Session *room = nullptr, Paging *paging = nullptr) {
    if (!m.records) return true;
    unsigned end = m.length - 4;
    uint8_t block[512];
    for (unsigned offset = m.records; offset < end;) {
        unsigned n = end-offset < sizeof block ? end-offset : sizeof block;
        if (arc::sys().saves->read(name(m.slot), offset, block, n) != int(n)) return false;
        unsigned start = 0;
        while (start < n) {
            unsigned size = block[start];
            if (size < 8 || size > CellBytes || size > end-offset) return false;
            if (size > n-start) break;
            Read r{block+start, int(size), 1};
            if (block[start+5] == MobTag) {
                if (size != MobBytes || (out && (!paging || !paging->merge(*out,r)))) return false;
                start += size;
                offset += size;
                continue;
            }
            Edit e{int16_t(r.u16()),int16_t(r.u16()),uint8_t(r.u8()),Tile(r.u8())};
            Tile base = Tile(r.u8());
            if (base==legacyempty) base=TILE_COUNT;
            if (!validLayer(e.depth) || e.tile >= TILE_COUNT || base > TILE_COUNT) return false;
            if (findEdit(hot,e.x,e.y,e.depth) < 0) {
                if (out && !out->add(block+start,size)) return false;
                if (near) {
                    bool interact=false;
                    auto visit = [&](TileWindow &window, const auto &actor) {
                        int at=window.index(e.x,e.y,e.depth);
                        if (at<0) return;
                        window.cells[at]=e.tile;
                        // One detailed chest per peer. The other chests remain
                        // visible and solid through the tile window.
                        if (room && e.tile==chesttile) {
                            if (e.x==actor.x+actor.dx && e.y==actor.y+actor.dy) interact=true;
                            return;
                        }
                        int dx=e.x-actor.x, dy=e.y-actor.y;
                        if (dx<0) dx=-dx;
                        if (dy<0) dy=-dy;
                        int range=hasPlot(e.tile) ? 4 : 2;
                        if (e.tile==chesttile ? dx+dy<=1 : dx<=range && dy<=range) interact=true;
                    };
                    if (room) {
                        for (auto index : room->seatMap)
                            if (index<4) visit(room->regions[index],room->players[index]);
                    } else visit(m.window,*near);
                    if (interact && !hydrate(*near,r,e,base)) return false;
                }
            }
            start += size;
            offset += size;
        }
    }
    return true;
}
bool pressure(const State &s) {
    unsigned used = 0, farms = 0;
    for (auto &ch : s.chests) used += !!ch.anchor;
    for (auto &p : s.plots) farms += !!p.anchor;
    return s.count >= MAX_EDITS - 16 || used >= MAX_CHESTS || farms >= MAX_PLOTS - 1;
}
}
bool Maps::contains(const char *key) const {
    unsigned n;
    return lookup(key,n) == 1;
}
bool Maps::exists(int n) const { return contains(name(n)); }
bool Maps::hasCheckpoint(int n) const { return contains(restoreName(n)); }

bool Maps::loadCells(Game &g) {
    activeDepth = -1;
    if (!records) { g.window = nullptr; return true; }
    window.left = g.s.x - TileWindow::Width/2;
    window.top = g.s.y - TileWindow::Height/2;
    window.depth = g.s.depth;
    for (auto &t : window.cells) t = TILE_COUNT;
    stage.g.s = g.s;
    if (!stream(*this,g.s,nullptr,&stage.g.s) || !valid(stage.g.s)) return false;
    g.s = stage.g.s;
    activeX = g.s.x; activeY = g.s.y; activeDepth = g.s.depth;
    g.window = &window;
    return true;
}
bool Maps::select(int n, Game &g) {
    auto *bytes=world::initial::saveScratch();
    if (n < 0) return false;
    damaged = false;
    length = records = 0;
    slot = n;
    g.start(0x100u + uint32_t(n)*0x10001u);
    g.fileBacked = true;
    stage.open(g.s.seed);
    int found = lookup(name(n),length);
    if (!found) return loadCells(g);
    auto *api = arc::sys().saves;
    if (found > 0 && verified(name(n),length,bytes) && api->read(name(n),0,bytes,2)==2) {
        unsigned size = bytes[0] + 256u*bytes[1];
        if (size <= MAX_IMAGE && size+6 <= length && api->read(name(n),2,bytes,size)==int(size) &&
            decodeIntoSession(bytes,size,stage)) {
            stage.g.s.bedVotes = 0;
            for (auto index : stage.seatMap)
                if (index < 4) stage.ids[index] = localroster::key(index);
            g.s = stage.g.s;
            g.dirty = false;
            records = size+6 == length ? 0 : size+2;
            if (loadCells(g)) return true;
        }
    }
    damaged = true;
    slot = -1;
    return false;
}
bool Maps::createSeeded(int n, uint64_t seed, Game &g, unsigned generator, bool deathChest) {
    if (!world::seeded(generator) || !select(n,g) || length) return false;
    if (!g.startSeeded(seed,generator)) return false;
    g.fileBacked = true;
    g.s.recoverOnDeath = deathChest;
    return save(g);
}
bool Maps::commit(Game &game, const Session *room) {
    auto *bytes=world::initial::saveScratch();
    const auto &source = game.s;
    if (slot < 0 || damaged || !valid(source)) return false;
    const auto *api = arc::sys().saves;
    const Key key = name(slot);
    if (length && !verified(key,length,bytes)) return false;
    stage.g.s.bedVotes = 0;
    localroster::markDiskRoster(stage);
    Paging paging{game,room,stage.g.s};
    bool spill = records || pressure(source);
    for (auto &m : source.mobs) if (paging.evict(m)) spill = true;
    Writer w;
    auto writeRecords = [&]() {
        return paging.start(w) && emitCells(w,source) && stream(*this,source,&w,nullptr,nullptr,&paging);
    };
    int header = spill ? 0 : encode(stage,bytes,MAX_IMAGE);
    if (!header) {
        spill = true;
        auto &s = stage.g.s;
        s.count = 0;
        for (auto &p : s.plots) p = {};
        for (auto &ch : s.chests) ch = {};
        if (!writeRecords()) return false;
        header = encode(stage,bytes,MAX_IMAGE);
        if (!header) return false;
    }
    unsigned prefix = unsigned(header)+2;
    if (w.used > UINT32_MAX-prefix-4) return false;
    unsigned total = prefix+w.used+4;
    if (api->begin(key,total) != 0) return false;
    uint8_t size[2] = {uint8_t(header),uint8_t(header>>8)};
    w.sum = slotCrc(key);
    w.measuring = false;
    w.used = 0;
    bool ok = w.add(size,2) && w.add(bytes,header);
    w.batch = bytes;
    if (ok && spill) ok = writeRecords();
    if (!w.finish(ok && w.used == total-4)) return false;
    for (unsigned i=0;i<MAX_MOBS;++i) game.s.mobs[i]=stage.g.s.mobs[i];
    for (auto &ticks : game.liveTicks) ticks=0;
    length = total;
    records = total == prefix+4 ? 0 : prefix;
    return true;
}
// The just-committed header is the source of the empty working set. Read
// the union of active neighbourhoods once, even when four players overlap.
bool Maps::loadRoom(Session &room, TileWindow *regions) {
    room.regions = records ? regions : nullptr;
    room.g.window = nullptr;
    room.g.sharedWindows = room.regions;
    for (unsigned i=0;i<4;++i) regions[i].depth=-1;
    if (!records) return true;
    for (auto index : room.seatMap) if (index<4) {
        auto &v=regions[index];
        auto &a=room.players[index];
        v.left=a.x-TileWindow::Width/2;
        v.top=a.y-TileWindow::Height/2;
        v.depth=a.depth;
        for (auto &tile : v.cells) tile=TILE_COUNT;
    }
    auto &next=stage.g.s;
    if (!stream(*this,next,nullptr,&next,&room) || !valid(next)) return false;
    next.bedVotes=room.g.s.bedVotes;
    room.g.s=next;
    return true;
}

bool Maps::put(Session &s, TileWindow *regions) {
    stage = s;
    return commit(s.g,&s) && loadRoom(s,regions);
}
bool Maps::save(Game &g) {
    stage.g.s = g.s;
    stage.players[0].read(g.s);
    return commit(g,nullptr);
}

bool Maps::prepare(Game &g) {
    if (slot < 0) return true;
    bool moved = activeDepth!=g.s.depth || activeX!=g.s.x || activeY!=g.s.y;
    bool page = false;
    if (moved) {
        Paging paging{g,nullptr,stage.g.s};
        for (auto &m : g.s.mobs) if (paging.evict(m)) page = true;
        if (records && (activeDepth!=g.s.depth || (activeX>>3)!=(g.s.x>>3) ||
                        (activeY>>3)!=(g.s.y>>3))) page = true;
    }
    if (!page && !pressure(g.s)) {
        if (!records || !moved) return true;
        // Reuse cached terrain while the viewport stays inside its margin.
        bool miss = window.depth != g.s.depth || g.s.x-window.left < 9 ||
            g.s.x-window.left > TileWindow::Width-10 || g.s.y-window.top < 5 ||
            g.s.y-window.top > TileWindow::Height-6;
        for (int dy=-4; !miss && dy<=4; ++dy) for (int dx=-4; dx<=4; ++dx) {
            int x=g.s.x+dx, y=g.s.y+dy, at=window.index(x,y,g.s.depth);
            if (at < 0 || window.cells[at]==TILE_COUNT || findEdit(g.s,x,y,g.s.depth)>=0) continue;
            auto tile=window.cells[at];
            if (tile==chesttile ? dx*dx+dy*dy<=1 : hasPlot(tile) || (dx>=-2 && dx<=2 && dy>=-2 && dy<=2))
                miss = true;
        }
        if (!miss) { activeX=g.s.x; activeY=g.s.y; return true; }
        if (loadCells(g)) return true;
    }
    // Reserve room for the entire next interaction neighbourhood before
    // accepting input. Never evict unsaved data on a failed commit.
    if (!save(g)) return false;
    g.s = stage.g.s;
    g.dirty = false;
    if (!loadCells(g)) { damaged = true; return false; }
    return true;
}
bool Maps::copy(const char *from, const char *to) {
    auto *bytes=world::initial::saveScratch();
    unsigned len;
    if (lookup(from,len)!=1 || !verified(from,len,bytes)) return false;
    auto *api = arc::sys().saves;
    if (api->begin(to,len)!=0) return false;
    for (unsigned offset = 0; offset < len;) {
        unsigned n = len-offset > MAX_IMAGE ? unsigned(MAX_IMAGE) : len-offset;
        if (api->read(from,offset,bytes,n)!=int(n) || api->append(bytes,n)!=int(n)) {
            api->finish(0);
            return false;
        }
        offset += n;
    }
    return api->finish(1)==0;
}
bool Maps::duplicate(int from,int to) {
    auto *bytes=world::initial::saveScratch();
    unsigned size,unused;
    if (from==to || lookup(name(to),unused)!=0 || lookup(restoreName(to),unused)!=0 ||
        lookup(name(from),size)!=1 || !verified(name(from),size,bytes)) return false;
    auto *api=arc::sys().saves;
    if (api->begin(name(to),size)!=0) return false;
    Writer w;
    w.measuring=false;
    w.sum=slotCrc(name(to));
    for (unsigned offset=0;offset<size-4;) {
        unsigned n=size-4-offset;
        if (n>unsigned(MAX_IMAGE)) n=MAX_IMAGE;
        if (api->read(name(from),offset,bytes,n)!=int(n) || !w.add(bytes,n))
            return w.finish(false);
        offset+=n;
    }
    return w.finish(true);
}
bool Maps::erase(int n) {
    if (n<0) return false;
    auto api=arc::sys().saves;
    if (api->remove(restoreName(n))<0 || api->remove(name(n))!=1) return false;
    if (slot==n) { slot=-1; records=length=0; }
    return true;
}
bool Maps::checkpoint(int n) { return copy(name(n),restoreName(n)); }
bool Maps::restore(int n) { return copy(restoreName(n),name(n)); }
} // namespace localmaps
