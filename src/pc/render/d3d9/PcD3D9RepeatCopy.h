#pragma once
#include <cstddef>
#include <cstring>
#include <limits>
namespace d3d9low {
// Source already uses native D3D BGRA byte order, unlike packRgba.
// Both pointers describe locked rectangles; no pixel allocation or resampling buffer.
inline bool copyRepeatPixels(const void* source, int width, int height, int srcPitch,
                             void* target, int dstPitch, bool compact) {
    constexpr int size=16;
    const int bytes=compact?2:4;
    if (!source || !target || width<=0 || height<=0 || width>1024 || height>1024 ||
        srcPitch<width*bytes || dstPitch<size*4) return false;
    if (std::size_t(srcPitch)>std::numeric_limits<std::size_t>::max()/std::size_t(height) ||
        std::size_t(dstPitch)>std::numeric_limits<std::size_t>::max()/size) return false;
    const auto* src=static_cast<const unsigned char*>(source);
    auto* dst=static_cast<unsigned char*>(target);
    // Common 256x256 32-bit atlas (16x16 tile): one copy per row, no per-pixel loop.
    if (!compact && width==size) {
        for(int row=0;row<size;++row)
            std::memcpy(dst+std::size_t(row)*dstPitch,src+std::size_t(row*height/size)*srcPitch,size*4);
        return true;
    }
    int offsets[size];
    for(int col=0;col<size;++col) offsets[col]=(col*width/size)*bytes;
    for(int row=0;row<size;++row) {
        const auto* line=src+std::size_t(row*height/size)*srcPitch;
        auto* out=dst+std::size_t(row)*dstPitch;
        for(int col=0;col<size;++col,out+=4) {
            const auto* pixel=line+offsets[col];
            if (!compact) std::memcpy(out,pixel,4);
            else {
                const unsigned packed=unsigned(pixel[0])|(unsigned(pixel[1])<<8);
                for(unsigned c=0;c<4;++c) out[c]=static_cast<unsigned char>(((packed>>(c*4))&15u)*17u);
            }
        }
    }
    return true;
}
}
