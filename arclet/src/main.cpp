#include "adapters/runtime.h"
extern "C" int game_main(const ArcSys *sys) {
    return handheld::run(sys);
}
