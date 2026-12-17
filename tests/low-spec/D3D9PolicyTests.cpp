#include "pc/render/d3d9/PcD3D9LowSpecPolicy.h"
#include <cstdlib>
#include <iostream>
#include <algorithm>
using namespace d3d9low;
void check(bool ok) { if(!ok) std::abort(); }
int main() {
    check(parseProfile(nullptr)==-1 && parseProfile("")==-1 && parseProfile("33")==-1 && parseProfile("3")==3);
    for(int p=0;p<4;++p) {
        const auto b=budget(p); check(b.batchBytes<=b.cacheBytes && b.cacheEntries>0);
        if(p) check(b.cacheBytes<budget(p-1).cacheBytes);
        std::uint32_t cursor=0; int discards=0;
        for(int i=0;i<10000;++i) {
            auto stride= i%2?32u:44u; auto bytes=stride*(i%127+1);
            auto r=reserve(b.ringBytes,cursor,bytes,stride);
            check(r.valid && r.offset%stride==0 && r.offset+bytes<=b.ringBytes);
            if(r.discard) { check(r.offset==0); ++discards; } else check(r.offset>=cursor);
            cursor=r.offset+bytes;
        }
        check(discards<1000);
    }
    check(!reserve(128,0,129,1).valid && !reserve(128,129,1,1).valid);
    check(!reserve(128,0,5,4).valid && !reserve(128,0,0,4).valid && !reserve(128,0,4,0).valid);
    check(reserve(128,96,32,32).offset==96 && reserve(128,128,32,32).discard);
    check(quadLimit(65535,65535)==16383 && quadLimit(100,65535)==50 && quadLimit(100,15)==4);
    check(quadLimit(1,65535)==0 && quadLimit(0xffffffffu,0xffffffffu)==16383);
    const auto psp=renderSize(1920,1080,3);check(psp.width==480 && psp.height==270);
    const auto ps2=renderSize(1920,1080,2);check(ps2.width==640 && ps2.height==360);
    const auto tall=renderSize(800,1600,3);check(tall.width==136 && tall.height==272);
    const auto native=renderSize(1920,1080,1);check(native.width==1920 && native.height==1080);
    const auto small=renderSize(320,240,3);check(small.width==320 && small.height==240);
    const auto bad=renderSize(0,0,3);check(bad.width==1 && bad.height==1);
    for(int p=2;p<4;++p) for(int w=1;w<2200;w+=7) for(int h=1;h<1400;h+=11) {
        auto r=renderSize(w,h,p);
        check(r.width>0 && r.height>0 && r.width<=w && r.height<=h);
        check(r.width<=(p==2?640:480) && r.height<=(p==2?360:272));
        check(std::abs(std::int64_t(r.width)*h-std::int64_t(r.height)*w)<=std::max(w,h));
    }
    std::cout << "D3D9 budget, ring and index limits: PASS (40000 reservations)\n";
}
