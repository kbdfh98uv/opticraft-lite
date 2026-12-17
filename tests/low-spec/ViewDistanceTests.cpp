#include "platform/world/ViewDistancePolicy.h"
#include "net/minecraft/src/Config.h"
#include <iostream>
#include <cstdlib>
namespace { int_t fine = 64; }
int_t Config::getRenderDistanceFine() { return fine; }
int main() {
    struct Case { int_t blocks, diameter; };
    for (auto test : {Case{16,5},Case{32,5},Case{48,7},Case{64,9},Case{256,9}}) {
        fine=test.blocks;
        if (platformViewDistanceVisibleDiameter()!=test.diameter || platformViewDistanceChunkCacheRadius()!=5 || platformViewDistanceChunkUnloadRadius()!=6) return 1;
    }
    std::cout << "Legacy renderer grid and unchanged retention policy: PASS\n";
}
