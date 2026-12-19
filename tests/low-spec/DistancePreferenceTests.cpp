#include "platform/PlatformTuning.h"
#include "platform/world/ViewDistancePolicy.h"
#include "net/minecraft/src/Config.h"
#include <iostream>

namespace { int_t selectedFineDistance = 32; }
int_t Config::getRenderDistanceFine() { return selectedFineDistance; }

int main()
{
    if (platformViewDistanceMinFineBlocks() != 32 || platformViewDistanceFineStepBlocks() != 16)
        return 1;
#if PC_LEGACY_PENTIUM3_BUILD
    constexpr int_t expectedMaxFine = 32, expectedCacheRadius = 3, expectedUnloadRadius = 4, maxRadius = 2;
#else
    constexpr int_t expectedMaxFine = 64, expectedCacheRadius = 5, expectedUnloadRadius = 6, maxRadius = 4;
#endif
    if (platformViewDistanceMaxFineBlocks() != expectedMaxFine) return 2;
    for (int_t fine : {0,16,31,32,33,48,64,128,256}) {
        selectedFineDistance = fine;
        const int_t clamped = platformViewDistanceClampFine(fine);
        if (clamped < 32 || clamped > expectedMaxFine) return 3;
        const int_t radius = platformViewDistanceVisibleRadius();
        if (radius < 2 || radius > maxRadius) return 4;
        if (platformViewDistanceVisibleDiameter() != radius*2+1) return 5;
        if (platformViewDistanceChunkCacheRadius() != expectedCacheRadius ||
            platformViewDistanceChunkUnloadRadius() != expectedUnloadRadius) return 6;
    }
    selectedFineDistance = 256;
    if (platformViewDistanceClampFine(256) != expectedMaxFine) return 7;
    std::cout << "PC render-distance bounds and chunk-retention policy: PASS\n";
    return 0;
}
