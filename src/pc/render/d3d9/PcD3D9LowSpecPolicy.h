#pragma once
#include <cstddef>
#include <cstdint>
#include <limits>
#include <cstdlib>

// Independent of Win32/D3D: exercised by the portable tests.
namespace d3d9low {
struct Budget { std::uint32_t ringBytes; std::size_t cacheBytes, batchBytes, cacheEntries; };
inline constexpr Budget budget(int profile) {
    constexpr std::size_t MiB = 1024u * 1024u;
    switch (profile) {
        case 0: return {512u*1024u, 12u*MiB, 3u*MiB, 12};
        case 1: return {256u*1024u, 6u*MiB, 2u*MiB, 8};
        case 2: return {128u*1024u, 3u*MiB, 1u*MiB, 6};
        case 3: return {128u*1024u, 1u*MiB, 512u*1024u, 4};
        default: return {64u*1024u, 12u*MiB, 3u*MiB, 12};
    }
}
inline int parseProfile(const char* s) { return s && s[0]>='0' && s[0]<='3' && s[1]=='\0' ? s[0]-'0' : -1; }
inline int defaultProfile() {
#if defined(PC_LEGACY_PENTIUM3_BUILD) && PC_LEGACY_PENTIUM3_BUILD
    return 3;
#else
    return -1;
#endif
}
inline int activeProfile() {
    const int requested = parseProfile(std::getenv("OPTICRAFT_D3D9_PROFILE"));
    return requested >= 0 ? requested : defaultProfile();
}
inline Budget activeBudget() { static const Budget b=budget(activeProfile()); return b; }
// Cap the complete drawable (including UI) without changing the window size.
// Keep the aspect ratio and do not upscale small windows. Non-launcher runs
// and the first two profiles keep their native resolution.
struct RenderSize { int width, height; };
inline constexpr RenderSize renderSize(int width, int height, int profile) {
    width = width > 0 ? width : 1;
    height = height > 0 ? height : 1;
    if (profile != 2 && profile != 3) return {width,height};
    const int maxW = profile == 2 ? 640 : 480;
    const int maxH = profile == 2 ? 360 : 272;
    if (width <= maxW && height <= maxH) return {width,height};
    if (std::int64_t(width)*maxH >= std::int64_t(height)*maxW) {
        const int h = static_cast<int>(std::int64_t(height)*maxW/width);
        return {maxW,h > 0 ? h : 1};
    }
    const int w = static_cast<int>(std::int64_t(width)*maxH/height);
    return {w > 0 ? w : 1,maxH};
}
struct Reservation { std::uint32_t offset=0; bool discard=true; bool valid=false; };
inline Reservation reserve(std::uint32_t capacity, std::uint32_t cursor, std::uint32_t bytes, std::uint32_t stride) {
    if (!stride || !bytes || bytes>capacity || bytes%stride || cursor>capacity) return {};
    const std::uint64_t aligned = ((std::uint64_t(cursor)+stride-1u)/stride)*stride;
    if (cursor && aligned+bytes<=capacity) return {static_cast<std::uint32_t>(aligned),false,true};
    return {0,true,true};
}
// Keep both primitive and vertex counts inside the reported hardware limits.
inline std::uint32_t quadLimit(std::uint32_t maxPrimitives, std::uint32_t maxVertexIndex) {
    const std::uint64_t byIndex=(std::uint64_t(maxVertexIndex)+1u)/4u;
    const std::uint32_t byPrimitive=maxPrimitives/2u;
    const std::uint32_t a=byPrimitive<16383u?byPrimitive:16383u;
    return byIndex<a?static_cast<std::uint32_t>(byIndex):a;
}
}
