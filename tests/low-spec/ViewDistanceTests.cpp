#include "platform/world/ViewDistancePolicy.h"
#include "platform/PlatformTuning.h"
#include "net/minecraft/src/Config.h"
#include <iostream>
#include <cstdlib>
namespace { int_t fine = 64; }
int_t Config::getRenderDistanceFine() { return fine; }
int main() {
    struct Case { int_t blocks, diameter; };
#if PC_LEGACY_PENTIUM3_BUILD
    const int_t expectedCacheRadius = 3, expectedUnloadRadius = 4;
    for (auto test : {Case{16,5},Case{32,5},Case{48,5},Case{64,5},Case{256,5}}) {
#else
    const int_t expectedCacheRadius = 5, expectedUnloadRadius = 6;
    for (auto test : {Case{16,5},Case{32,5},Case{48,7},Case{64,9},Case{256,9}}) {
#endif
        fine=test.blocks;
        if (platformViewDistanceVisibleDiameter()!=test.diameter ||
            platformViewDistanceChunkCacheRadius()!=expectedCacheRadius ||
            platformViewDistanceChunkUnloadRadius()!=expectedUnloadRadius) return 1;
    }
    std::cout << "Legacy renderer grid and unchanged retention policy: PASS\n";
}
