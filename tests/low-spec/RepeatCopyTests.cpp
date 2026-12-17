#include "pc/render/d3d9/PcD3D9RepeatCopy.h"
#include <vector>
#include <random>
#include <algorithm>
#include <iostream>
int main() {
    std::mt19937 rng(0x916);
    int count=0;
    for(int width:{1,8,15,16,17,32,64,128,1024}) for(int height:{1,8,16,31,64,1024})
        for(bool compact:{false,true}) for(int pad:{0,3,17}) {
        int bytes=compact?2:4, sp=width*bytes+pad, dp=64+pad;
        std::vector<unsigned char> src(std::size_t(sp)*height), expected(dp*16,0xa5), actual=expected;
        for(auto& v:src) v=static_cast<unsigned char>(rng());
        for(int y=0;y<16;++y) for(int x=0;x<16;++x) {
            const auto* in=src.data()+std::size_t(y*height/16)*sp+(x*width/16)*bytes;
            auto* out=expected.data()+y*dp+x*4;
            if(!compact) std::copy_n(in,4,out);
            else for(int c=0;c<4;++c) out[c]=static_cast<unsigned char>(((in[c/2]>>((c%2)*4))&15)*17);
        }
        if(!d3d9low::copyRepeatPixels(src.data(),width,height,sp,actual.data(),dp,compact) || actual!=expected) return 1;
        ++count;
    }
    unsigned char pixel[4]{}, output[1024]{};
    if(d3d9low::copyRepeatPixels(nullptr,1,1,4,output,64,false) ||
       d3d9low::copyRepeatPixels(pixel,0,1,4,output,64,false) ||
       d3d9low::copyRepeatPixels(pixel,1,1,3,output,64,false) ||
       d3d9low::copyRepeatPixels(pixel,1,1,4,output,63,false)) return 2;
    std::cout<<count<<" byte-exact repeat copies, padding and invalid inputs PASS\n";
}
