#include "coop/wire.h"
#include "coop/inventory_codec.h"
#include "coop/village_codec.h"
#include "domain/chests.h"
#include "coop/recovery_codec.h"
#include "domain/food.h"
#include "coop/chest_codec.h"
#include "coop/archery_codec.h"
#include "coop/wizard_codec.h"
#include "coop/farm_codec.h"
#include "coop/knight_codec.h"
#include "coop/terrain_codec.h"

namespace coop {
bool View::forSeat(unsigned seat, State &out) const {
    if (seat >= 4 || map[seat] >= 4)
        return false;
    out = state;
    players[map[seat]].apply(out);
    return true;
}

// Keep old canonical save bodies byte-identical unless a sprout needs the new tile/age interpretation.
static bool hasSapling(const State &s) {
    for(const auto &p:s.plots) if(p.anchor && p.anchor<=s.count && s.edits[p.anchor-1].tile==treesapling) return true;
    return false;
}
int encode(const Session &t, uint8_t *out, int limit) {
    Write w{out, limit};
    auto &s = t.g.s;
    if((s.generator!=1 && !seeded(s.generator)) || s.count>MAX_EDITS || !validPlots(s) || (s.generator==1 && s.seedHigh) || !validVillageState(s))return 0;
    if(!recovery::valid(s.graves))return 0;
    if(!s.recoverOnDeath)for(const auto &marker:s.graves.markers)if(marker.open)return 0;
    bool walking = false;
    for (const auto &a : t.players) {
        if (a.pixelX < -8 || a.pixelX > 7 || a.pixelY < -8 || a.pixelY > 7) return 0;
        walking |= a.pixelX || a.pixelY;
    }
    if (walking) {
        w.u8(WALK_IMAGE);
        for (const auto &a : t.players) w.u8((a.pixelX + 8) | ((a.pixelY + 8) << 4));
    }
    unsigned mask=inventoryMask(t);
    bool extended=mask || s.ground.count || s.ground.waiting;
    bool sparse=s.ground.waiting || s.ground.count>=8 || (mask&(mask-1)) || s.count>100;
    for (auto &a:t.players) {
        unsigned occupied=0;
        for (auto q:a.items) occupied+=q!=0;
        if (occupied>BagSlots+1) sparse=true;
    }
    w.u8((sparse?SparseStockFlag:0) | (extended?InventoryFlag:0) | (s.recoverOnDeath ? RECOVERY_IMAGE : hasSapling(s) ? SAPLING_IMAGE : withVillages(s.generator) ? VILLAGE_IMAGE : BASE_IMAGE));
    w.u8(s.generator);
    w.u32(t.rev);
    w.u32(s.seed);
    w.u32(s.turn);
    w.u32(s.rng);
    unsigned width=101; // Existing stock prefix remains small for early worlds.
    for (const auto &actor:t.players)
        for(unsigned i=width;i<ITEM_COUNT;i++) if (actor.items[i]) width=i+1;
    if (sparse || extended) width=ITEM_COUNT;
    w.u8(width);
    for (auto i : t.seatMap)
        w.u8(i);
    for (const auto &p : t.players) {
        w.u16(p.x);
        w.u16(p.y);
        w.u8(p.dx);
        w.u8(p.dy);
        w.u8(p.depth);
        // Upper three bits store the earned five-HP upgrades. No larger snapshot.
        w.u8(p.hp | (p.hearts << 5));
        w.u8(p.steps);
        w.u8(p.hunger);
        w.u8(p.stamina);
        w.u32(p.ack);
        if (sparse) {
            unsigned entries=0;
            for (auto q:p.items) entries+=q!=0;
            // 255 stores quantities and wear exactly once, in the slot trailer.
            // 254 packs legacy aggregate inventories as equal-quantity runs.
            if (mask&(1u<<(&p-t.players))) {
                w.u8(255);
                continue;
            }
            if (entries>BagSlots+1) {
                w.u8(254);
                for (int i=0;i<ITEM_COUNT;) {
                    int end=i+1;
                    while (end<ITEM_COUNT && p.items[end]==p.items[i]) ++end;
                    w.u8(end-i); w.u16(p.items[i]); i=end;
                }
            } else w.u8(entries);
            if (entries<=BagSlots+1) for (int i=0;i<ITEM_COUNT;i++) if (p.items[i]) {
                w.u8(i);
                w.u16(p.items[i]);
            }
        } else for (unsigned i=0;i<width;i++) w.u16(p.items[i]);
        unsigned used = 0;
        for (auto q : p.wear)
            if (q)
                ++used;
        w.u8(used);
        for (int i = 0; i < ITEM_COUNT; i++)
            if (p.wear[i]) {
                w.u8(i);
                w.u16(p.wear[i]);
            }
    }
    w.u16(s.hitX);
    w.u16(s.hitY);
    w.u8(s.hitD);
    w.u8(s.damage);
    w.u16(s.count);
    for (unsigned i = 0; i < s.count; i++) {
        auto &e = s.edits[i];
        w.u16(e.x);
        w.u16(e.y);
        w.u8(e.depth);
        w.u8(e.tile);
    }
    for (auto &m : s.mobs) {
        w.u16(m.x);
        w.u16(m.y);
        w.u8(m.depth);
        w.u8(m.kind);
        w.u8(m.hp);
        w.u8(m.hurtTime);
        w.u8(m.kx);
        w.u8(m.ky);
    }
    writeTerrain(w,s.patches);
    writeChests(w, s);
    writeWizard(w, s.wizard);
    writePlots(w,s);
    writeKnight(w,s.knight);
    // Passive clocks use at most four bits for wool dye. The high bit
    // announces a motion pair without extending unrelated inventory records.
    for(const auto &m:s.mobs)
        w.u8(m.kindClock | (m.passive() && (m.slimeHeading || m.slimeWander) ? 128 : 0));
    for(const auto&m:s.mobs) if(m.kind==Slime){w.u8(m.slimeHeading);w.u8(m.slimeWander);}
    for(const auto &m:s.mobs) if(m.passive() && (m.slimeHeading || m.slimeWander)) {
        w.u8(m.slimeHeading);
        w.u8(m.slimeWander);
    }
    for(const auto&p:s.enemyShots) writeArchery(w,{0,p});
    for (const auto &a : t.players)
        writeArchery(w, a.archery);
    for(const auto &a:t.players){w.u8(a.fishingLine.active);w.u8(a.fishingLine.level);w.u8(a.fishingLine.ticks);}
    w.u8(s.bedVotes);
    for(const auto&a:t.players){w.u8(a.home.set);if(a.home.set){w.u16(a.home.x);w.u16(a.home.y);}}
    w.u8(s.layout);
    for(const auto&a:t.players){w.u8(a.armor.rank);w.u8(a.armor.points);w.u8(a.armor.buffer);w.u8(a.armor.invuln);}
    if(s.generator>=2)w.u32(s.seedHigh);
    if (s.lamps.count > LampLimit)
        return 0;
    w.u8(s.lamps.count);
    for (unsigned i = 0; i < s.lamps.count; i++) {
        const auto &a = s.lamps.entries[i];
        w.u16(a.x);
        w.u16(a.y);
        w.u8(a.depth);
        w.u8(unsigned(a.kind));
    }
    for (const auto &a : t.players)
        w.u8(unsigned(a.heldLamp));
    if(withVillages(s.generator))writeVillage(w,s.villages);
    if(s.recoverOnDeath)writeRecovery(w,s);
    if (extended) writeInventory(w,t,mask);
    return w.ok ? w.n : 0;
}

struct DecodeTarget {
    State &state;
    Actor (&players)[4];
    uint8_t (&map)[4];
    uint32_t &rev;
};
static bool readBody(const uint8_t *p, int size, DecodeTarget v) {
    if (size < 2 || size > MAX_IMAGE)
        return false;
    Read r{p, size};
    unsigned schema = r.u8();
    const bool walking = schema == WALK_IMAGE;
    if (walking) {
        if (size < 7) return false;
        r.pos += 4;
        schema = r.u8();
        if (schema < BASE_IMAGE) return false;
    }
    bool extended=schema&InventoryFlag;
    bool sparse=schema&SparseStockFlag;
    unsigned slotsOnly=0;
    schema&=~(InventoryFlag|SparseStockFlag);
    unsigned generator=r.u8();
    if (schema<BASE_IMAGE || schema>RECOVERY_IMAGE || (generator!=1 && !seeded(generator)) ||
        (schema==VILLAGE_IMAGE && !withVillages(generator)) ||
        (schema==BASE_IMAGE && withVillages(generator)))
        return false;
    auto &s = v.state;
    s.version = 3;
    s.generator=uint8_t(generator);
    v.rev = r.u32();
    s.seed = r.u32();
    s.turn = r.u32();
    s.rng = r.u32();
    unsigned itemN = schema == 1 ? 22 : r.u8();
    if (itemN > ITEM_COUNT || itemN < 22)
        return false;
    unsigned used = 0;
    for (auto &i : v.map) {
        i = r.u8();
        if (i != 255) {
            if (i >= 4 || (used & (1u << i)))
                return false;
            used |= 1u << i;
        }
    }
    for (auto &a : v.players) {
        a.x = int16_t(r.u16());
        a.y = int16_t(r.u16());
        a.dx = int8_t(r.u8());
        a.dy = int8_t(r.u8());
        a.depth = r.u8();
        unsigned health = r.u8();
        a.hp = schema < 11 ? health : health & 31;
        a.hearts = schema < 11 ? 0 : health >> 5;
        a.steps = r.u8();
        a.hunger = r.u8();
        a.stamina = r.u8();
        a.ack = r.u32();
        for (auto &q:a.items) q=0;
        for (auto &q:a.wear) q=0;
        if (sparse) {
            unsigned entries=r.u8();
            if (entries==255) {
                if (!extended || !a.valid()) return false;
                slotsOnly|=1u<<(&a-v.players);
                continue;
            }
            if (entries==254) {
                unsigned i=0;
                while (i<itemN) {
                    unsigned n=r.u8(),q=r.u16();
                    if (!n || n>itemN-i) return false;
                    while (n--) a.items[i++]=q;
                }
                entries=0;
            }
            if (entries>itemN) return false;
            while (entries--) {
                unsigned k=r.u8(),q=r.u16();
                if (k>=itemN || !q || a.items[k]) return false;
                a.items[k]=q;
            }
        } else for (unsigned i=0;i<itemN;i++) a.items[i]=r.u16();
        if (schema >= 2) {
            unsigned ct = r.u8();
            if (ct > itemN)
                return false;
            for (unsigned i = 0; i < ct; i++) {
                unsigned k = r.u8();
                auto val = r.u16();
                if (k >= itemN || !a.items[k] || a.wear[k] || !val ||
                    val >= unsigned(wearLimit(Item(k))))
                    return false;
                a.wear[k] = val;
            }
        }
        if (!a.valid())
            return false;
    }
    s.hitX = int16_t(r.u16());
    s.hitY = int16_t(r.u16());
    s.hitD = r.u8();
    s.damage = r.u8();
    s.count = r.u16();
    if (s.count > MAX_EDITS || !validLayer(s.hitD))
        return false;
    for (unsigned i = 0; i < s.count; i++) {
        auto &e = s.edits[i];
        e.x = int16_t(r.u16());
        e.y = int16_t(r.u16());
        e.depth = r.u8();
        e.tile = world::Tile(r.u8());
        if(schema < SAPLING_IMAGE && e.tile == treesapling) return false;
    }
    for (auto &m : s.mobs) {
        m.x = int16_t(r.u16());
        m.y = int16_t(r.u16());
        m.depth = r.u8();
        m.kind = r.u8();if(schema<23 && m.kind>=Creeper)return false;
        m.hp = r.u8();
        m.hurtTime = r.u8();
        m.kx = int8_t(r.u8());
        m.ky = int8_t(r.u8());
    }
    if(schema>=12 && !readTerrain(r,s.patches))return false;
    if (schema >= 3 && !readChests(r, s))
        return false;
    if (schema >= 5 && !readWizard(r,s.wizard)) return false;
    if(schema>=7 && !readPlots(r,s))return false;
    if(schema>=8 && !readKnight(r,s.knight))return false;
    if (schema >= 16) {
        for(auto&m:s.mobs){m.kindClock=r.u8();if(schema<22 && m.kind!=Skeleton && m.kindClock)return false;}
        if(schema>=22)for(auto&m:s.mobs)if(m.kind==Slime){m.slimeHeading=r.u8();m.slimeWander=r.u8();}
        for(auto &m:s.mobs) if(m.kindClock&128) {
            if(schema<29 || !m.passive()) return false;
            m.kindClock &= 127;
            m.slimeHeading=r.u8();
            m.slimeWander=r.u8();
            if(!m.slimeHeading && !m.slimeWander)return false;
        }
        for(auto&p:s.enemyShots){Archery a{};if(!readArchery(r,a)||a.equipped)return false;p=a.shot;}
    } else for(const auto&m:s.mobs)if(m.kind>5)return false;
    if (schema >= 15)
        for (auto &a : v.players)
            if (!readArchery(r, a.archery))
                return false;
    if(schema>=17)for(auto &a:v.players){a.fishingLine={uint8_t(r.u8()),uint8_t(r.u8()),uint8_t(r.u8())};if(!fishing::validLine(a.fishingLine))return false;}
    if(schema>=18){
        s.bedVotes=r.u8();if(s.bedVotes & ~used)return false;
        for(auto&a:v.players){
            auto present=r.u8();if(present>1)return false;
            if(present){a.home={int16_t(r.u16()),int16_t(r.u16()),true};if(!validHome(a.home))return false;}
        }
    }
    s.layout=schema>=9?r.u8():0;
    if(schema>=10)for(auto&a:v.players){a.armor={uint8_t(r.u8()),uint8_t(r.u8()),uint8_t(r.u8()),uint8_t(r.u8())};if(!validArmor(a.armor))return false;}
    if(generator>=2)s.seedHigh=r.u32();
    if(schema>=24){
        s.lamps.count=r.u8();if(s.lamps.count>LampLimit)return false;
        for(unsigned i=0;i<s.lamps.count;i++){auto &a=s.lamps.entries[i];a={int16_t(r.u16()),int16_t(r.u16()),uint8_t(r.u8()),Lamp(r.u8())};}
        if(!validLamps(s.lamps))return false;
        for(auto &a:v.players){a.heldLamp=Lamp(r.u8());if(!a.valid())return false;}
    }
    if(withVillages(generator) && !readVillage(r,s.villages))return false;
    if (schema<RECOVERY_IMAGE && (schema==SAPLING_IMAGE) != hasSapling(s)) return false;
    if(schema==RECOVERY_IMAGE && (!readRecovery(r,s)||!s.recoverOnDeath))return false;
    if (walking) {
        for (int i = 0; i < 4; ++i) {
            v.players[i].pixelX = int(p[1+i] & 15) - 8;
            v.players[i].pixelY = int(p[1+i] >> 4) - 8;
        }
    }
    if (!readInventory(r,s,v.players,extended,slotsOnly)) return false;
    v.players[0].apply(s);
    if (!v.rev || !r.ok || r.pos != size || !play::valid(s))
        return false;
    return true;
}

bool decodeIntoSession(const uint8_t *p, int size, Session &t) {
    return readBody(p,size,{t.g.s,t.players,t.seatMap,t.rev});
}

bool decode(const uint8_t *p, int size, View &out) {
    View v{};
    if (!readBody(p,size,{v.state,v.players,v.map,v.rev})) return false;
    out = v;
    return true;
}

int commandPacket(uint8_t *p, uint32_t seq, Action a, uint8_t arg) {
    Write w{p, 8};
    w.u8(COMMAND);
    w.u8(WIRE);
    w.u32(seq);
    w.u8(a);
    w.u8(arg);
    return w.n;
}

bool applyPacket(Session &s, unsigned actualSeat, const uint8_t *p, int n) {
    if (n != 8 || p[0] != COMMAND || p[1] != WIRE)
        return false;
    Read r{p + 2, 6};
    auto seq = r.u32();
    auto action = Action(r.u8());
    return s.cmd(actualSeat, seq, action, r.u8());
}

namespace {
// Send only the visible slice of each player's chunks. Actor order is
// independent of radio seat order, including after a reconnect.
constexpr int SliceWidth=20, SliceHeight=12;
constexpr uint8_t RegionImage=34;
int writeRegions(const Session &s, uint8_t *bytes) {
    Write w{bytes,MAX_FRAME};
    w.u8(RegionImage);
    w.u8(0);
    for (auto index : s.seatMap) {
        if (index >= 4) continue;
        const auto &v=s.regions[index];
        if (!validLayer(v.depth)) return 0;
        bytes[1] |= 1u << index;
    }
    for (unsigned i=0;i<4;i++) if (bytes[1] & (1u<<i)) {
        const auto &v=s.regions[i];
        int x=v.left+(TileWindow::Width-SliceWidth)/2;
        int y=v.top+(TileWindow::Height-SliceHeight)/2;
        w.u16(x); w.u16(y); w.u8(v.depth);
        for (int dy=0;dy<SliceHeight;++dy)
            for (int dx=0;dx<SliceWidth;++dx)
                w.u8(v.cells[v.index(x+dx,y+dy,v.depth)]);
    }
    return w.ok ? w.n : 0;
}

bool acceptFrame(const uint8_t *bytes, int total, uint32_t rev, View &view,
                 TileWindow *window, unsigned seat, uint16_t *earned) {
    uint16_t awards[4]{};
    if (bytes[0]==35) {
        if (total<10) return false;
        Read flags{bytes,9,1};
        for (auto &a : awards) {
            a=flags.u16();
            if (a >= (1u<<unsigned(Award::Count))) return false;
        }
        bytes+=9;
        total-=9;
    }
    Read r{bytes,total};
    const uint8_t *slices[4]{};
    unsigned mask=0;
    if (bytes[0]==RegionImage) {
        r.u8();
        mask=r.u8();
        if (mask>15) return false;
        for (unsigned i=0;i<4;++i) if (mask & (1u<<i)) {
            slices[i]=bytes+r.pos;
            int x=int16_t(r.u16()), y=int16_t(r.u16());
            if (x < -32010 || x>32000 || y < -32006 || y>32000 || !validLayer(r.u8())) return false;
            for (int j=0;j<SliceWidth*SliceHeight;++j)
                if (r.u8()>TILE_COUNT) return false;
            if (!r.ok) return false;
        }
    }
    int length=total-r.pos;
    const auto *body=bytes+r.pos;
    if (length<6) return false;
    int offset=body[0]==WALK_IMAGE ? 7 : 2;
    if (length < offset+21) return false;
    Read header{body,length,offset};
    if (header.u32()!=rev) return false;
    if (bytes[0]==RegionImage) {
        unsigned actors=0;
        for (unsigned i=0;i<4;++i) {
            unsigned actor=body[offset+17+i];
            if (actor<4) actors |= 1u<<actor;
        }
        if (actors!=mask) return false;
    }
    if (!decode(body,length,view)) return false;
    for (int i=0;i<4;i++) earned[i]=awards[i];
    if (!window) return true;
    window->depth=-1;
    unsigned index=seat<4 ? view.map[seat] : 255;
    if (index<4 && slices[index]) {
        Read part{slices[index],5+SliceWidth*SliceHeight};
        int x=int16_t(part.u16()), y=int16_t(part.u16());
        window->left=x-(TileWindow::Width-SliceWidth)/2;
        window->top=y-(TileWindow::Height-SliceHeight)/2;
        window->depth=part.u8();
        for (auto &t : window->cells) t=TILE_COUNT;
        for (int dy=0;dy<SliceHeight;++dy)
            for (int dx=0;dx<SliceWidth;++dx)
                window->cells[window->index(x+dx,y+dy,window->depth)]=Tile(part.u8());
    }
    return true;
}
}

// Import-free online rooms own generated terrain. Capture the visible
// parts of the chunks once per revision, never halfway through a frame.
int Publisher::nextWorld(Session &s, TileWindow (&regions)[4], uint8_t *p) {
    if (page || s.rev==rev) return next(s,p);
    for (auto index : s.seatMap) if (index<4) {
        const auto &a=s.players[index];
        auto &v=regions[index];
        v.left=a.x-TileWindow::Width/2;
        v.top=a.y-TileWindow::Height/2;
        v.depth=a.depth;
        for (int y=a.y-SliceHeight/2;y<a.y+SliceHeight/2;++y)
            for (int x=a.x-SliceWidth/2;x<a.x+SliceWidth/2;++x)
                v.cells[v.index(x,y,a.depth)]=s.g.tile(x,y,a.depth);
    }
    auto *previous=s.regions;
    s.regions=regions;
    int count=next(s,p);
    s.regions=previous;
    return count;
}

int Publisher::next(const Session &s, uint8_t *p) {
    if (!page && s.rev != rev) {
        int prefix=0;
        for (auto flags : s.g.earned) if (flags) {
            Write events{bytes,9};
            events.u8(35);
            for (auto value : s.g.earned) events.u16(value);
            prefix=events.n;
            break;
        }
        if (s.regions) {
            int n=writeRegions(s,bytes+prefix);
            if (!n) return 0;
            prefix+=n;
        }
        length=encode(s,bytes+prefix,MAX_IMAGE);
        if (length) length+=prefix;
        rev = length ? s.rev : 0;
    }
    if (!length)
        return 0;
    Write w{p, 230};
    int count = (length + CHUNK - 1) / CHUNK, off = CHUNK * page;
    w.u8(SNAPSHOT);
    w.u8(WIRE);
    w.u32(rev);
    w.u16(length);
    w.u8(page);
    for (int i = off; i < length && i < off + CHUNK; i++)
        w.u8(bytes[i]);
    page = (page + 1) % count;
    return w.n;
}

bool Subscriber::recv(const uint8_t *p, int n, TileWindow *window, unsigned seat) {
    if (n < 10 || n > 230 || p[0] != SNAPSHOT || p[1] != WIRE)
        return false;
    Read r{p + 2, n - 2};
    auto rev = r.u32();
    int total = r.u16(), pg = r.u8();
    if (!rev || rev <= view.rev || rev < assembling || total < 1 || total > MAX_FRAME ||
        pg >= (total + CHUNK - 1) / CHUNK)
        return false;
    int off = pg * CHUNK, sz = (total - off) > CHUNK ? CHUNK : total - off;
    if (n != 9 + sz)
        return false;
    if (assembling != rev) {
        assembling = rev;
        mask = 0;
        len = total;
    }
    if (len != total)
        return false;
    for (int i = 0; i < sz; i++)
        bytes[off + i] = p[9 + i];
    mask |= uint64_t(1) << pg;
    if (mask != (uint64_t(1) << ((total + CHUNK - 1) / CHUNK)) - 1u)
        return false;
    if (!acceptFrame(bytes,total,rev,view,window,seat,earned)) {
        mask = 0;
        return false;
    }
    return true;
}
} // namespace coop
