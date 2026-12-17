#include "pc/render/d3d9/PcD3D9Mesh.h"
#include <cstdlib>
#include <iostream>
#include <cstring>
#include <cstddef>
IDirect3DDevice9 device;
IDirect3DDevice9* pcD3D9Device(){return &device;}
bool pcD3D9SetFvf(DWORD){return true;}
bool pcD3D9SetVertexStream(IDirect3DVertexBuffer9* b,UINT s){return SUCCEEDED(device.SetStreamSource(0,b,0,s));}
bool pcD3D9SetIndexBuffer(IDirect3DIndexBuffer9* b){return SUCCEEDED(device.SetIndices(b));}
void pcD3D9InvalidateVertexBindings(){}
unsigned appliedDraws=0;
void pcD3D9ApplyDrawState(const PcD3D9PreparedMesh& layout){if(layout.vertices.empty())++appliedDraws;}
void check(bool v){if(!v)std::abort();}
int main(){
    float vertices[16][3]{}; vertices[0][0]=12.0f;
    RenderInterleavedMesh source; source.data=vertices;source.stride=12;source.count=16;source.primitive=RenderPrimitive::Quads;
    PcD3D9PreparedMesh mesh;
    check(pcD3D9PrepareMesh(source,nullptr,mesh));check(mesh.vertexCount==16 && mesh.stride==32);
    check(pcD3D9DrawPreparedMesh(&device,mesh));check(device.draws.size()==2 && device.draws[0].base==0 && device.draws[1].base==12);
    check(device.vb->locks.back().flags==D3DLOCK_DISCARD && device.ib->data.size()==36);
    check(pcD3D9DrawPreparedMesh(&device,mesh));check(device.draws[2].base==16 && device.draws[3].base==28);
    check(device.vb->locks.back().flags==D3DLOCK_NOOVERWRITE);
    float uploaded=0;std::memcpy(&uploaded,device.vb->data.data()+16*32,4);check(uploaded==12.0f);
    float normal[3]={0,1,0};check(pcD3D9PrepareMesh(source,normal,mesh));check(mesh.stride==44);
    check(pcD3D9DrawPreparedMesh(&device,mesh));check(device.draws[4].base*44>=1024);
    device.vb->failNoOverwrite=true;
    check(pcD3D9DrawPreparedMesh(&device,mesh));check(device.vb->locks.back().flags==D3DLOCK_DISCARD && device.draws[6].base==0);
    pcD3D9ReleaseDynamicMeshBuffer();check(device.vb==nullptr && device.unbinds==1);
    check(pcD3D9DrawPreparedMesh(&device,mesh));check(device.draws[8].base==0 && device.vb->locks.back().flags==D3DLOCK_DISCARD);
    pcD3D9ReleaseDynamicMeshBuffer();pcD3D9ReleaseSharedMeshResources();check(device.ib==nullptr);
    // Direct retained conversion matches dynamic bytes for all layouts and
    // primitive modes, including short positions and line-loop closure.
    struct V { short xyz[4]; float uv[2]; unsigned char rgba[4]; signed char n[4]; short light[2]; };
    V v[9]{};
    for (int i=0;i<9;++i) {v[i].xyz[0]=short(i*3-4);v[i].xyz[1]=7;v[i].uv[0]=i*0.125f;
        v[i].uv[1]=0.75f;v[i].rgba[0]=32;v[i].rgba[1]=64;v[i].rgba[2]=128;v[i].rgba[3]=255;
        v[i].n[1]=127;v[i].light[0]=16;v[i].light[1]=240;}
    for (auto primitive : {RenderPrimitive::Points,RenderPrimitive::Lines,RenderPrimitive::LineLoop,
         RenderPrimitive::LineStrip,RenderPrimitive::Triangles,RenderPrimitive::TriangleStrip,
         RenderPrimitive::TriangleFan,RenderPrimitive::Quads}) {
        for (unsigned mask=0;mask<16;++mask) {
            RenderInterleavedMesh input;input.data=v;input.stride=sizeof(V);input.first=1;input.count=8;
            input.positionShort=true;input.primitive=primitive;input.hasTexture=mask&1;input.texCoordOffset=offsetof(V,uv);
            input.hasColor=mask&2;input.colorOffset=offsetof(V,rgba);input.hasNormals=mask&4;input.normalOffset=offsetof(V,n);
            input.hasBrightness=mask&8;input.brightnessOffset=offsetof(V,light);
            PcD3D9PreparedMesh expected;check(pcD3D9PrepareMesh(input,nullptr,expected));
            pcD3D9ReleaseDynamicMeshBuffer();
            // Hardware cap in this mock is 6 primitives; use a higher cap for non-quad draws.
            device.caps.MaxPrimitiveCount=1024;
            check(pcD3D9DrawInterleavedDirect(&device,input,nullptr));
            const auto slot=device.vb->locks.back();
            check(slot.bytes==expected.vertices.size() && std::memcmp(device.vb->data.data()+slot.offset,expected.vertices.data(),slot.bytes)==0);
            check(pcD3D9DrawInterleavedDirect(&device,input,nullptr));
            const auto second=device.vb->locks.back();check(second.flags==D3DLOCK_NOOVERWRITE && std::memcmp(device.vb->data.data()+second.offset,expected.vertices.data(),second.bytes)==0);
            auto retained=pcD3D9CreateRetainedMesh(&device,input,nullptr);
            check(retained && retained->vertexBuffer->data==expected.vertices && retained->stride==expected.stride
                  && retained->fvf==expected.fvf && retained->primitiveCount==expected.primitiveCount);
            float x;std::memcpy(&x,retained->vertexBuffer->data.data(),4);check(x==-1.0f);
            if(primitive==RenderPrimitive::LineLoop){std::memcpy(&x,retained->vertexBuffer->data.data()+15*retained->stride,4);check(x==-1.0f);}
        }
    }
    // A deliberately unaligned byte stream is legal; compare all fields
    // against aligned single-vertex conversion and verify edge closure.
    std::vector<unsigned char> unaligned(1+sizeof(v)); std::memcpy(unaligned.data()+1,v,sizeof(v));
    for (unsigned mask=0;mask<16;++mask) {
        RenderInterleavedMesh input;input.data=unaligned.data()+1;input.stride=sizeof(V);input.first=1;input.count=8;
        input.positionShort=true;input.primitive=RenderPrimitive::LineLoop;
        input.hasTexture=mask&1;input.texCoordOffset=offsetof(V,uv);input.hasColor=mask&2;input.colorOffset=offsetof(V,rgba);
        input.hasNormals=mask&4;input.normalOffset=offsetof(V,n);input.hasBrightness=mask&8;input.brightnessOffset=offsetof(V,light);
        PcD3D9PreparedMesh loop;check(pcD3D9PrepareMesh(input,nullptr,loop));
        check(loop.vertexCount==16);
        input.data=v;input.primitive=RenderPrimitive::Points;input.count=1;
        for (int i=0;i<16;++i) {
            input.first=1+(i/2+i%2)%8;
            PcD3D9PreparedMesh point;check(pcD3D9PrepareMesh(input,nullptr,point));
            check(std::memcmp(loop.vertices.data()+i*loop.stride,point.vertices.data(),loop.stride)==0);
        }
    }
    // Float positions/UVs can also begin at odd offsets.
    std::vector<unsigned char> floats(1+sizeof(float)*5); float fv[5]={1.25f,-2.5f,3.75f,0.25f,0.5f};
    std::memcpy(floats.data()+1,fv,sizeof(fv));
    RenderInterleavedMesh input;input.data=floats.data()+1;input.stride=sizeof(fv);input.count=1;
    input.primitive=RenderPrimitive::Points;input.hasTexture=true;input.texCoordOffset=12;
    PcD3D9PreparedMesh point;check(pcD3D9PrepareMesh(input,nullptr,point));
    check(std::memcmp(point.vertices.data(),fv,12)==0 && std::memcmp(point.vertices.data()+16,fv+3,8)==0);
    source.count=16;source.first=0;auto retained=pcD3D9CreateRetainedMesh(&device,source,normal);
    check(retained && retained->stride==44 && retained->vertexBuffer->data.size()==16*44);
    check(!pcD3D9CreateRetainedMesh(nullptr,source,nullptr));source.count=0;check(!pcD3D9CreateRetainedMesh(&device,source,nullptr));
    check(appliedDraws==256);pcD3D9ReleaseDynamicMeshBuffer();pcD3D9ReleaseSharedMeshResources();
    std::cout<<"Actual mesh backend with mock D3D9: PASS\n";
}
