#pragma once
#include <cstdint>

namespace lowSpec {
// Conservative suggestion only: RAM and logical CPUs cannot measure GPU speed.
// Zero means unknown; never automatically enable experimental features.
inline int recommendProfile(std::uint64_t ramMiB, unsigned logicalCpus) {
    if (!ramMiB || !logicalCpus) return 1;
    if (ramMiB <= 1024 || logicalCpus == 1) return 3;
    if (ramMiB <= 2048) return 2;
    if (ramMiB <= 4096 || logicalCpus <= 2) return 1;
    return 0;
}
}
