#include "net/minecraft/src/NibbleArray.h"
#include <array>
#include <cstdlib>
#include <iostream>
#include <random>

static void check(bool ok) { if (!ok) std::abort(); }
static void checkAllocation(const NibbleArray& a, bool compact) {
    check(a.packedSize()==2048);
    check(a.allocatedBytes()==(PLATFORM_PC_LEGACY && compact ? 0u : 2048u));
}
int main() {
    NibbleArray a(4096,4), b(4096,4);
    checkAllocation(a,true); check(a.packedBytes().size()==2048);
    a.set(0,0,0,0); checkAllocation(a,true);
    a.set(1,2,3,7); checkAllocation(a,false);
    check(a.get(1,2,3)==7 && b.get(1,2,3)==0);
    a.set(1,2,3,0); a.compact(); checkAllocation(a,true);
    std::vector<byte_t> full(2048,-1), zero(2048,0);
    a.assignPacked(full.data(),full.size()); checkAllocation(a,true);
    NibbleArray c(full,4); checkAllocation(c,true);
    check(a.packedBytes()==full && c.packedBytes()==full);
    a.set(15,15,15,0); check(a.get(15,15,15)==0 && c.get(15,15,15)==15);
    auto copy=a; copy.set(15,15,15,1); check(a.get(15,15,15)==0);
    std::mt19937 rng(7717);
    std::array<unsigned,4096> expected{};
    a.assignPacked(zero.data(),zero.size());
    for (int i=0;i<100000;++i) {
        unsigned idx=rng()%4096, value=rng()%16;
        a.set(idx&15,idx>>8,(idx>>4)&15,value); expected[idx]=value;
        unsigned j=rng()%4096; check(a.get(j&15,j>>8,(j>>4)&15)==static_cast<int>(expected[j]));
        if (i%997==0) {
            auto wire=a.packedBytes(); NibbleArray decoded(4096,4);
            decoded.assignPacked(wire.data(),wire.size());
            for(unsigned k=0;k<4096;++k) check(decoded.get(k&15,k>>8,(k>>4)&15)==static_cast<int>(expected[k]));
            check(decoded.packedBytes()==wire);
        }
    }
    for(unsigned k=0;k<2048;++k) check(static_cast<ubyte_t>(a.packedBytes()[k])==(expected[2*k]|(expected[2*k+1]<<4)));
    a.clearPacked(); checkAllocation(a,true); check(a.packedBytes()==zero);
    auto& raw=a.mutableBytes(); raw[0]=static_cast<byte_t>(0xa5); check(a.get(0,0,0)==5 && a.get(1,0,0)==10);
    a.assignPacked(a.packedBytes().data(),a.packedSize()); check(a.get(1,0,0)==10);
    a.clearPacked(); checkAllocation(a,true);
    // Beta (128-high) array layout and non-section lengths remain allocated.
    NibbleArray beta(32768); beta.setNibble(15,127,15,13);
    check(beta.getNibble(15,127,15)==13 && beta.packedSize()==16384 && beta.allocatedBytes()==16384);
    NibbleArray malformed(std::vector<byte_t>(13,0),4); check(malformed.packedSize()==13);
    std::vector<NibbleArray> planes; planes.reserve(3000);
    for(int i=0;i<3000;++i) planes.emplace_back(4096,4);
    std::size_t sum=0; for(const auto& plane:planes) sum+=plane.allocatedBytes();
    check(sum==(PLATFORM_PC_LEGACY?0u:6144000u));
    std::cout<<"Nibble storage differential: PASS; private plane bytes for 1000 uniform sections: "<<sum<<"\n";
}
