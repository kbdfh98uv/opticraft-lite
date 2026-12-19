#include "pc/render/PcLegacyCubeMaterialInfo.h"
#include "pc/render/PcLegacyGreedyMesh.h"
#include "net/minecraft/src/Tessellator.h"
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <cmath>
#include <random>
#include <chrono>
#include "reference/GreedyReference.h"
int_t Tessellator::packOpaqueColorLegacy(int_t r,int_t g,int_t b){return int_t(0xff000000u|unsigned(r)|unsigned(g)<<8|unsigned(b)<<16);}
bool Tessellator::setPackedFaceStateLegacy(int_t,int_t){return false;}
void Tessellator::setBrightness(int){}
bool Tessellator::addAxisAlignedUnitFaceWithPackedUVFast(int_t,tess_coord_t,tess_coord_t,tess_coord_t,int_t,int_t,int_t,int_t){return false;}
void Tessellator::addVertexWithUV(tess_coord_t,tess_coord_t,tess_coord_t,tess_coord_t,tess_coord_t){}
void check(bool x){if(!x)std::abort();}
struct Vertex{short x,y,z,pad;float u,v;int32_t color,light;};
static_assert(sizeof(Vertex)==24);
int main(){
    // Four vertices reconstruct the exact original six-vertex sequence
    // via the shared 0,1,2,0,2,3 index pattern.
    const int xyz[6][4][3]={{{0,0,1},{0,0,0},{1,0,0},{1,0,1}},{{1,1,1},{1,1,0},{0,1,0},{0,1,1}},{{0,1,0},{1,1,0},{1,0,0},{0,0,0}},{{0,1,1},{0,0,1},{1,0,1},{1,1,1}},{{0,1,1},{0,1,0},{0,0,0},{0,0,1}},{{1,0,1},{1,0,0},{1,1,0},{1,1,1}}};
    const int uv[6][4][2]={{{0,1},{0,0},{1,0},{1,1}},{{1,1},{1,0},{0,0},{0,1}},{{1,0},{0,0},{0,1},{1,1}},{{0,0},{0,1},{1,1},{1,0}},{{1,0},{0,0},{0,1},{1,1}},{{0,1},{1,1},{1,0},{0,0}}};
    RenderCapturedMesh m;
    for(int tile=0;tile<256;++tile)for(int face=0;face<6;++face){
        const auto old=m.byteSize();check(pcLegacyEmitCompactUnitCubeFace(m,-32,64,-16,face,-29,69,-9,tile,0x12345678,0x00300040));
        check(m.byteSize()==old+96&&m.primitive==RenderPrimitive::Quads&&m.stride==24&&m.positionShort&&m.hasBrightness);
        for(int i=0;i<4;++i){Vertex v;std::memcpy(&v,reinterpret_cast<const char*>(m.raw.data())+old+i*24,24);
            check(v.x==3+xyz[face][i][0]&&v.y==5+xyz[face][i][1]&&v.z==7+xyz[face][i][2]&&v.pad==0);
            check(std::abs(v.u-((tile%16)*16+(uv[face][i][0]?15.99f:0.f))/256.f)<1e-7f);
            check(std::abs(v.v-((tile/16)*16+(uv[face][i][1]?15.99f:0.f))/256.f)<1e-7f);
            check(v.color==0x12345678&&v.light==0x00300040);
        }
    }
    check(m.vertexCount==6144&&m.byteSize()==147456);
    check(!pcLegacyEmitCompactUnitCubeFace(m,0,0,0,6,0,0,0,0,0,0));
    check(!pcLegacyEmitCompactUnitCubeFace(m,0,0,0,0,32767,0,0,0,0,0));
    for(int face=0;face<6;++face){
        RenderCapturedMesh slab;
        const int axis=face/2==0?1:face/2==1?2:0;
        const int ua=pcLegacyGreedy::uAxis(axis),va=pcLegacyGreedy::vAxis(axis);
        for(int y=0;y<16;++y)for(int x=0;x<16;++x){int p[3]{};p[ua]=x;p[va]=y;p[axis]=4;
            check(pcLegacyEmitCompactUnitCubeFace(slab,0,0,0,face,p[0],p[1],p[2],23,0x12345678,0x00300040));}
        const auto groups=pcLegacyGreedy::plan(slab);
        check(groups.size()==1&&groups[0].tile==23&&groups[0].sourceFaces.size()==256&&groups[0].mesh.vertexCount==4);
        auto v=pcLegacyGreedy::faceAt(groups[0].mesh,0);for(const auto& a:v){check(a.p[axis]==4+(face&1));check(a.p[ua]==0||a.p[ua]==16);check(a.p[va]==0||a.p[va]==16);check(a.u==0||a.u==16);check(a.v==0||a.v==16);check(a.color==0x12345678&&a.light==0x00300040);}
        std::vector<unsigned char> removed(256);for(auto i:groups[0].sourceFaces){check(!removed[i]);removed[i]=1;}
        pcLegacyGreedy::removeAcceptedFaces(slab,removed);check(slab.empty());
    }
    // Discontinuous illumination, non-adjacent cells and different textures
    // never merge across their boundary. A rejected tile leaves its data intact.
    RenderCapturedMesh striped;
    for(int y=0;y<16;++y)for(int x=0;x<16;++x)if(x!=8)
        check(pcLegacyEmitCompactUnitCubeFace(striped,0,0,0,1,x,0,y,x<8?5:6,0x12345678,y<8?16:32));
    const auto stripes=pcLegacyGreedy::plan(striped);check(stripes.size()==2);
    std::vector<unsigned char> removed(240);for(const auto& g:stripes){check(g.mesh.vertexCount==8);for(auto i:g.sourceFaces){check(!removed[i]);removed[i]=1;}}
    check(std::count(removed.begin(),removed.end(),1)==240);
    std::mt19937 rng(0x9d3);
    std::vector<RenderCapturedMesh> samples;
    for(int n=0;n<240;++n){RenderCapturedMesh randomMesh;
        const int tiles=1+n%23;
        for(int y=0;y<16;++y)for(int x=0;x<16;++x){
            if(rng()%5==0)continue;
            const int tile=n%3==0?int(rng()%tiles):((x/4+y/4)%tiles);
            const int light=n%4==0?int(rng()%4):y/8;
            check(pcLegacyEmitCompactUnitCubeFace(randomMesh,0,0,0,1,x,0,y,tile,0x12345678,light));
            if(n%17==0&&rng()%7==0)check(pcLegacyEmitCompactUnitCubeFace(randomMesh,0,0,0,1,x,0,y,tile,0x12345678,light));
        }
        samples.push_back(std::move(randomMesh));
    }
    for(const auto& m:samples)for(auto threshold:{0u,1u,16u,64u,256u})for(auto maxTiles:{0u,1u,4u,256u}){
        const auto a=pcLegacyGreedyReference::plan(m,maxTiles,threshold);
        const auto b=pcLegacyGreedy::plan(m,maxTiles,threshold);
        check(a.size()==b.size());
        for(size_t i=0;i<a.size();++i){check(a[i].tile==b[i].tile&&a[i].sourceFaces==b[i].sourceFaces&&a[i].mesh.raw==b[i].mesh.raw&&a[i].mesh.vertexCount==b[i].mesh.vertexCount);}
    }
    // Compare compaction with a simple reference across arbitrary masks,
    // including none/all removed, long runs and isolated surviving faces.
    for(const auto& sample:samples)for(int mode=0;mode<5;++mode){
        auto actual=sample,expected=sample;
        const auto count=std::size_t(sample.vertexCount)/4u;
        std::vector<unsigned char> mask(count);
        for(std::size_t i=0;i<count;++i)mask[i]=mode==0?0:mode==1?1:mode==2?(i%2):mode==3?(i<count/2):rng()%3==0;
        expected.raw.clear();expected.vertexCount=0;
        for(std::size_t i=0;i<count;++i)if(!mask[i]){
            expected.raw.insert(expected.raw.end(),sample.raw.begin()+i*24u,sample.raw.begin()+(i+1)*24u);
            expected.vertexCount+=4;
        }
        pcLegacyGreedy::removeAcceptedFaces(actual,mask);
        check(actual.raw==expected.raw&&actual.vertexCount==expected.vertexCount);
    }
    volatile size_t checksum=0;
    auto bench=[&](auto fn){auto start=std::chrono::steady_clock::now();for(int i=0;i<20;++i)for(const auto& m:samples)checksum+=fn(m,4,16).size();return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();};
    const auto old=bench(pcLegacyGreedyReference::plan),now=bench(pcLegacyGreedy::plan);
    std::cout<<"4800 exact greedy comparisons; old "<<old<<" ms; new "<<now<<" ms; checksum "<<checksum<<"\n";
    std::cout<<"1536 atlas faces, six greedy 16x16 planes, material and light boundaries PASS\n";
}
