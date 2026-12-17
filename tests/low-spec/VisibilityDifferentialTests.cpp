#include "pc/render/PcLegacySectionVisibility.h"
#include "reference/VisibilityReference.h"
#include <random>
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <chrono>
int main(){
    std::mt19937 rng(0x512);
    using Cells=std::array<std::uint8_t,4096>;
    std::vector<Cells> cases;
    for(int i=0;i<1200;++i){Cells c{};int density=i%101;
        for(auto& b:c)b=(rng()%100)<unsigned(density);
        cases.push_back(c);
    }
    for(int axis=0;axis<3;++axis)for(int p=0;p<16;++p){Cells c{};
        for(int i=0;i<4096;++i){int coords[]={i&15,(i>>4)&15,i>>8};c[i]=coords[axis]==p;}
        cases.push_back(c);
    }
    // Cave, enclosed pocket, and two separated air channels.
    for(int i=0;i<100;++i){Cells c{};c.fill(1);for(int z=0;z<16;++z)for(int y=1;y<15;++y)for(int x=1;x<15;++x)if((x<5||x>10)&&((i%2)||y<10))c[(y<<8)|(z<<4)|x]=0;cases.push_back(c);}
    // Nonzero opacity values are equivalent to 1, including all 255 values.
    const auto initial=cases.size();
    for(std::size_t i=0;i<initial;++i){auto c=cases[i];for(auto& b:c)if(b)b=1+rng()%255;cases.push_back(c);}
    std::vector<int> counts;for(auto& c:cases)counts.push_back(std::count_if(c.begin(),c.end(),[](auto b){return b!=0;}));
    for(size_t i=0;i<cases.size();++i){VisibilityReference a;PcLegacySectionVisibility b;a.build(cases[i],counts[i]);b.build(cases[i],counts[i]);for(int f=-1;f<=6;++f)if(a.visibleFacesFrom(f)!=b.visibleFacesFrom(f))std::abort();}
    volatile unsigned checksum=0;
    auto bench=[&](auto tag){auto start=std::chrono::steady_clock::now();for(int rep=0;rep<8;++rep)for(size_t i=0;i<cases.size();++i){decltype(tag) v;v.build(cases[i],counts[i]);checksum+=v.visibleFacesFrom(rep%6);}return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();};
    double old=bench(VisibilityReference{}),now=bench(PcLegacySectionVisibility{});
    std::cout<<cases.size()<<" exact visibility comparisons; old "<<old<<" ms; new "<<now<<" ms; checksum "<<checksum<<'\n';
}
