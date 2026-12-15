#pragma once
// Optional fixed-function D3D9 greedy meshing. Every rectangle uses a
// standalone repeating tile, never repeating across the original atlas.
// The input is the compact opaque unit-face stream, not arbitrary triangles.
#include "platform/RenderAPI.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <tuple>
#include <vector>

namespace pcLegacyGreedy {
struct Vertex { std::int16_t p[3], padding; float u,v; std::int32_t color,light; };
static_assert(sizeof(Vertex)==24);
struct Group { int tile=-1; RenderCapturedMesh mesh; std::vector<std::size_t> sourceFaces; };
inline bool compatible(const RenderCapturedMesh& m) {
    return m.vertexCount>0 && m.vertexCount%4==0 && m.stride==24 && m.positionShort &&
        m.primitive==RenderPrimitive::Quads && m.hasTexture && m.texCoordOffset==8 &&
        m.hasColor && m.colorOffset==16 && !m.hasNormals && m.hasBrightness && m.brightnessOffset==20 &&
        m.byteSize()==std::size_t(m.vertexCount)*24u && m.vertexCount<=16*16*16*6*4;
}
inline std::array<Vertex,4> faceAt(const RenderCapturedMesh& m,std::size_t i) {
    std::array<Vertex,4> v{};std::memcpy(v.data(),m.raw.data()+i*24u,sizeof(v));return v;
}
inline void initLayout(RenderCapturedMesh& m) {
    m.stride=24;m.primitive=RenderPrimitive::Quads;m.positionShort=true;
    m.hasTexture=true;m.texCoordOffset=8;m.hasColor=true;m.colorOffset=16;
    m.hasBrightness=true;m.brightnessOffset=20;
}
struct Key {
    int tile,axis,plane,sign,uvPattern;
    std::int32_t color,light;
    auto tuple() const {return std::tie(tile,axis,plane,sign,uvPattern,color,light);}
    bool operator<(const Key& o)const{return tuple()<o.tuple();}
    bool operator==(const Key& o)const{return tuple()==o.tuple();}
};
struct Face {Key key{};std::size_t source=0;int u=0,v=0;};
inline int uAxis(int axis){return axis==0?2:0;}
inline int vAxis(int axis){return axis==1?2:1;}
inline bool decode(const std::array<Vertex,4>& a,std::size_t index,Face& f) {
    int lo[3],hi[3];for(int k=0;k<3;++k)lo[k]=hi[k]=a[0].p[k];
    float u0=a[0].u,u1=u0,v0=a[0].v,v1=v0;
    for(const auto& v:a){
        if(!std::isfinite(v.u)||!std::isfinite(v.v)||v.color!=a[0].color||v.light!=a[0].light)return false;
        for(int k=0;k<3;++k){lo[k]=std::min(lo[k],int(v.p[k]));hi[k]=std::max(hi[k],int(v.p[k]));}
        u0=std::min(u0,v.u);u1=std::max(u1,v.u);v0=std::min(v0,v.v);v1=std::max(v1,v.v);
    }
    int axis=-1;for(int k=0;k<3;++k){if(lo[k]<0||hi[k]>16)return false;if(lo[k]==hi[k]){if(axis!=-1)return false;axis=k;}else if(hi[k]-lo[k]!=1)return false;}
    if(axis<0||u0<0||v0<0||u1>=1||v1>=1)return false;
    const int tx=int(u0*16.f+.00001f),ty=int(v0*16.f+.00001f);
    if(tx<0||tx>15||ty<0||ty>15)return false;
    const auto eq=[](float x,float y){return std::abs(x-y)<0.000001f;};
    if(!eq(u0,tx/16.f)||!eq(v0,ty/16.f)||!eq(u1,(tx*16+15.99f)/256.f)||!eq(v1,(ty*16+15.99f)/256.f))return false;
    int corners=0,pattern=0;const int ua=uAxis(axis),va=vAxis(axis);
    for(int i=0;i<4;++i){
        const int cu=a[i].p[ua]-lo[ua],cv=a[i].p[va]-lo[va];
        if(cu<0||cu>1||cv<0||cv>1)return false;
        const int bit=1<<(cu+2*cv);if(corners&bit)return false;corners|=bit;
        if(!eq(a[i].u,u0)&&!eq(a[i].u,u1))return false;
        if(!eq(a[i].v,v0)&&!eq(a[i].v,v1))return false;
        pattern|=(eq(a[i].u,u1)?1:0)<<(i*2);pattern|=(eq(a[i].v,v1)?2:0)<<(i*2);
    }
    // Preserve winding, distinguish opposite faces sharing the same plane.
    const int k1=(axis+1)%3,k2=(axis+2)%3;
    const int cross=(a[1].p[k1]-a[0].p[k1])*(a[2].p[k2]-a[0].p[k2])-
        (a[1].p[k2]-a[0].p[k2])*(a[2].p[k1]-a[0].p[k1]);
    if(!cross||corners!=15)return false;
    // Verify texture U follows the U axis and V follows the V axis, with
    // either orientation (the vanilla emitter reverses some sides).
    const bool reverseU=(a[0].p[ua]==lo[ua])==eq(a[0].u,u1);
    const bool reverseV=(a[0].p[va]==lo[va])==eq(a[0].v,v1);
    for(const auto& v:a){if(eq(v.u,u1)!=((v.p[ua]!=lo[ua])!=reverseU)||eq(v.v,v1)!=((v.p[va]!=lo[va])!=reverseV))return false;}
    f={{ty*16+tx,axis,lo[axis],cross>0?1:-1,pattern,a[0].color,a[0].light},index,lo[ua],lo[va]};return true;
}
inline void appendRectangle(Group& g,const RenderCapturedMesh& source,const Face& f,int width,int height){
    auto vertices=faceAt(source,f.source);const int ua=uAxis(f.key.axis),va=vAxis(f.key.axis);
    for(int i=0;i<4;++i){auto& v=vertices[i];
        if(v.p[ua]==f.u+1)v.p[ua]=std::int16_t(f.u+width);
        if(v.p[va]==f.v+1)v.p[va]=std::int16_t(f.v+height);
        v.u=(f.key.uvPattern&(1<<(i*2)))?float(width):0.f;
        v.v=(f.key.uvPattern&(2<<(i*2)))?float(height):0.f;
    }
    if(g.mesh.empty())initLayout(g.mesh);
    const auto start=g.mesh.raw.size();g.mesh.raw.resize(start+24u);
    std::memcpy(g.mesh.raw.data()+start,vertices.data(),sizeof(vertices));g.mesh.vertexCount+=4;
}
inline std::vector<Group> plan(const RenderCapturedMesh& mesh,std::size_t maxTiles=4,std::size_t minSaved=16){
    if(!compatible(mesh)||!maxTiles||mesh.vertexCount<8 || std::size_t(mesh.vertexCount)/4u<=minSaved)return {};
    std::vector<Face> faces;faces.reserve(std::size_t(mesh.vertexCount)/4u);
    for(std::size_t i=0;i<std::size_t(mesh.vertexCount)/4u;++i){Face f;if(decode(faceAt(mesh,i),i,f))faces.push_back(f);}
    // A tile with N eligible faces can save at most N-1. Discard
    // impossible candidates before sorting or constructing rectangles.
    std::array<std::size_t,256> tileCounts{};
    for(const auto& f:faces)++tileCounts[f.key.tile];
    faces.erase(std::remove_if(faces.begin(),faces.end(),[&](const Face& f){
        return tileCounts[f.key.tile]<=minSaved || tileCounts[f.key.tile]<2;
    }),faces.end());
    if(faces.empty())return {};
    std::sort(faces.begin(),faces.end(),[](const Face& a,const Face& b){return a.key<b.key;});
    std::array<Group,256> grouped;
    for(std::size_t begin=0;begin<faces.size();){
        std::size_t end=begin+1;while(end<faces.size()&&faces[end].key==faces[begin].key)++end;
        if(end-begin>1){
            std::array<int,256> grid;grid.fill(-1);bool duplicate=false;
            int minX=15,maxX=0,minY=15,maxY=0;
            for(std::size_t i=begin;i<end;++i){
                const int x=faces[i].u,y=faces[i].v;
                auto& slot=grid[y*16+x];if(slot!=-1){duplicate=true;break;}slot=int(i);
                minX=std::min(minX,x);maxX=std::max(maxX,x);
                minY=std::min(minY,y);maxY=std::max(maxY,y);
            }
            if(!duplicate){
                Group& g=grouped[faces[begin].key.tile];g.tile=faces[begin].key.tile;
                for(int y=minY;y<=maxY;++y)for(int x=minX;x<=maxX;++x){
                    const int seed=grid[y*16+x];if(seed<0)continue;
                    int w=1,h=1;while(x+w<=maxX&&grid[y*16+x+w]>=0)++w;
                    while(y+h<=maxY){bool row=true;for(int xx=0;xx<w;++xx)if(grid[(y+h)*16+x+xx]<0){row=false;break;}if(!row)break;++h;}
                    if(w*h>1){appendRectangle(g,mesh,faces[seed],w,h);for(int yy=0;yy<h;++yy)for(int xx=0;xx<w;++xx){auto& slot=grid[(y+yy)*16+x+xx];g.sourceFaces.push_back(faces[slot].source);slot=-1;}}
                    else grid[y*16+x]=-1;
                }
            }
        }
        begin=end;
    }
    std::vector<Group> result;
    auto savings=[](const Group& g){return g.sourceFaces.size()-std::size_t(g.mesh.vertexCount)/4u;};
    for(auto& g:grouped)if(!g.mesh.empty()&&savings(g)>=minSaved)result.push_back(std::move(g));
    std::sort(result.begin(),result.end(),[&](const Group& a,const Group& b){return savings(a)>savings(b)||(savings(a)==savings(b)&&a.tile<b.tile);});
    if(result.size()>maxTiles)result.resize(maxTiles);return result;
}
inline void removeAcceptedFaces(RenderCapturedMesh& source,const std::vector<unsigned char>& removed){
    if(!compatible(source)||removed.size()!=std::size_t(source.vertexCount)/4u)return;
    // Preserve face order, copying each contiguous run only once. In the
    // common case of no accepted faces this performs no copy or resize.
    std::size_t output=0,i=0;
    while(i<removed.size()){
        if(removed[i]){++i;continue;}
        const auto first=i;
        do{++i;}while(i<removed.size()&&!removed[i]);
        const auto count=i-first;
        if(first!=output)std::memmove(source.raw.data()+output*24u,source.raw.data()+first*24u,count*96u);
        output+=count;
    }
    if(output==removed.size())return;
    source.raw.resize(output*24u);source.vertexCount=int(output*4u);
}
}
