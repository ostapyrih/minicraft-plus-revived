#pragma once
#include "../generated/noise.h"

namespace world {
// Level.getTreeType samples two planes of the generator's shared Simplex.
inline unsigned treeType(uint64_t seed,int x,int y) {
    Noise noise{seed};
    double a=noise.sample(x/32.,y/32.,-100.);
    double b=noise.sample(x/32.,y/32.,-200.);
    int index=int((a>b?a-b:b-a)*3.-1.5);
    return index>=0 && index<7 ? unsigned(index) : 0;
}

// TreeTile.render orders the quadrants TL, TR, BL, BR. Interior corners
// use the opposite column of the full sprite, without flipping its pixels.
inline unsigned treeFrame(unsigned type,unsigned corner,bool vertical,bool horizontal,bool diagonal) {
    return type*8+(vertical && horizontal && diagonal ? 4+(corner^1) : corner);
}
}
