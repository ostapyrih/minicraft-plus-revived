#pragma once
#include "initial_surface.h"

namespace world::stairs {
// Coordinates are in Java tile space, elevations +1..-4. Read the UNDECORATED finite
// tile only (never call this wrapper recursively through a Game::tile callback).
struct Sources {
    void *context=nullptr;
    bool (*finite)(void*,const initial::SurfaceSpec&,int elevation,int x,int y,Tile &raw)=nullptr;
    bool (*covered)(uint64_t,unsigned generator,int level,int x,int y)=nullptr; // optional finite-village halo over expansion
};
using ParentDown = bool(*)(void *,int,int);
// Pure geometry, independent of generator, persistence and device.
Tile landing(int childLevel,int x,int y,Tile raw,void *context,ParentDown parentDown);
class Atlas{
    struct Coords{uint8_t x,y;};
    struct Sparse{Coords points[12]{};uint8_t count=0;bool ready=false;};
    struct Patch{int bx=0,by=0,level=0;uint16_t rows[16]{};bool valid=false;};
    Sparse finite_[5]{}; // parent levels -3 .. +1, maximum finite surface 3 stairs/chunk
    Patch patches_[8]{};
    initial::SurfaceSpec key_{};Sources sources_{};
    uint8_t next_=0;bool valid_=false,error_=false;
    void select(const initial::SurfaceSpec &,Sources);
    bool rawDown(int level,int x,int y);
    bool down(int level,int x,int y);
public:
    // The supplied raw child tile must already include its own finite/expansion
    // terrain/decoration. Apply player edits and deliberate starter overlay AFTER this.
    bool read(const initial::SurfaceSpec&,Sources,int childLevel,int x,int y,Tile raw,Tile &out);
};
static_assert(sizeof(Atlas)<=640);
}
