#pragma once
#include <cstdint>
#include <cstddef>
#include <limits>
namespace d3d9low {
inline constexpr bool compactAtlas(int profile, bool atlas, bool precise) {
    return (profile == 2 || profile == 3) && atlas && !precise;
}
inline constexpr unsigned nibble(unsigned value) { return (value + 8u) / 17u; }
inline constexpr std::uint16_t argb4444(const unsigned char* rgba) {
    return static_cast<std::uint16_t>((nibble(rgba[3])<<12) | (nibble(rgba[0])<<8) |
                                      (nibble(rgba[1])<<4) | nibble(rgba[2]));
}
// D3D9 runs on little-endian Windows. Explicit byte writes avoid alignment assumptions.
inline bool packRgba(const void* pixels, int width, int height, void* bits, int pitch, bool compact) {
    if (!pixels || !bits || width<=0 || height<=0 || pitch<=0) return false;
    const std::size_t w=static_cast<std::size_t>(width), h=static_cast<std::size_t>(height), p=static_cast<std::size_t>(pitch);
    const std::size_t stride=compact?2u:4u;
    if (w>p/stride || w>std::numeric_limits<std::size_t>::max()/4u/h || p>std::numeric_limits<std::size_t>::max()/h) return false;
    const auto* src=static_cast<const unsigned char*>(pixels);
    auto* dst=static_cast<unsigned char*>(bits);
    for (std::size_t y=0;y<h;++y) {
        const auto* s=src+y*w*4u; auto* d=dst+y*p;
        for (std::size_t x=0;x<w;++x,s+=4,d+=stride) {
            if (compact) { const auto value=argb4444(s); d[0]=static_cast<unsigned char>(value); d[1]=static_cast<unsigned char>(value>>8); }
            else { d[0]=s[2]; d[1]=s[1]; d[2]=s[0]; d[3]=s[3]; }
        }
    }
    return true;
}
}
