#pragma once
// Portable accounting shared by the Windows recorder and host tests.
#include <cstdint>
namespace lowSpecPerf {
struct FrameClock {
    std::int64_t first=-1, previous=-1;
    // Monotonic microseconds. First observation establishes the origin.
    bool observe(std::int64_t now, std::int64_t& elapsed, std::int64_t& interval) {
        if (first<0 || now<previous) { first=previous=now; return false; }
        elapsed=now-first; interval=now-previous; previous=now;
        return interval>0;
    }
};
constexpr std::int64_t sampleIntervalUs=1000000;
constexpr std::int64_t captureLimitUs=30LL*60*1000000;
inline bool sampleDue(std::int64_t elapsed, std::int64_t last) {
    return last<0 || elapsed-last>=sampleIntervalUs;
}
}
