#include "pc/render/d3d9/PcD3D9Internal.h"
#include "pc/render/PcRenderBackendApi.h"
#include "pc/render/d3d9/PcD3D9TexturePacking.h"
#include "pc/render/d3d9/PcD3D9RepeatTiles.h"
#include <iostream>
#include <utility>
#include <cstdlib>
IDirect3DDevice9 device;
PcD3D9Matrix pcD3D9MatrixIdentity(){return {};}
PcD3D9BackendState state;
PcD3D9BackendState& pcD3D9State(){return state;}
IDirect3DDevice9* pcD3D9Device(){return &device;}
int pcD3D9GetSamples(){return 0;}
int pcD3D9TextureStageFromConstant(int i){return i==0x84c1?1:0;}
void pcD3D9MarkDrawStateDirty(){}
void pcD3D9MarkTextureTransformDirty(int){}
bool pcD3D9DisplayListRecording(){return false;}
void pcD3D9RecordBindTexture(int){}
void pcD3D9RecordActiveTexture(int){}
void pcD3D9RecordMultiTextureCoord(int,float,float){}
void pcD3D9ClearDisplayLists(){}
void pcD3D9ClearQueries(){}
int rejectSamplerStage=-1;
bool pcD3D9SetSamplerState(DWORD stage,D3DSAMPLERSTATETYPE type,DWORD v){if(int(stage)==rejectSamplerStage)return false;device.sampler[stage][type]=v;return true;}
PcD3D9TextureRecord::~PcD3D9TextureRecord(){if(texture)texture->Release();}
PcD3D9TextureRecord::PcD3D9TextureRecord(PcD3D9TextureRecord&& o) noexcept{*this=std::move(o);}
PcD3D9TextureRecord& PcD3D9TextureRecord::operator=(PcD3D9TextureRecord&& o) noexcept{if(this!=&o){if(texture)texture->Release();texture=o.texture;o.texture=nullptr;width=o.width;height=o.height;maxLevel=o.maxLevel;blur=o.blur;clamp=o.clamp;minFilter=o.minFilter;magFilter=o.magFilter;mipFilter=o.mipFilter;anisotropy=o.anisotropy;}return *this;}
void check(bool b){if(!b)std::abort();}
int main(){
    namespace dx = PcD3D9RenderBackend;
    for(unsigned i=0;i<256;++i){unsigned char p[]={static_cast<unsigned char>(i),static_cast<unsigned char>(i),static_cast<unsigned char>(i),static_cast<unsigned char>(i)};auto v=d3d9low::argb4444(p);for(unsigned shift=0;shift<16;shift+=4)check(std::abs(int(((v>>shift)&15)*17)-int(i))<=8);}
    state.textureEnabled={true,true};setenv("OPTICRAFT_D3D9_PROFILE","3",1);
    unsigned char p[16]={255,0,0,255,0,255,0,0,0,0,255,128,255,255,255,255};
    check(dx::renderTextureBeginUpload(1,2,2,1,false,false,true,false));auto* t=pcD3D9LookupTexture(1);check(t->format==D3DFMT_A4R4G4B4);
    dx::renderTextureImageRgba(0,2,2,p);auto& b=t->levels[0].bytes;check(b[0]==0&&b[1]==0xff&&b[2]==0xf0&&b[3]==0&&b[4]==0xab&&b[8]==0x0f&&b[9]==0x80&&b[10]==0xff&&b[11]==0xff);
    dx::renderTextureImageRgba(1,1,1,p);check(t->levels[1].bytes[1]==0xff);
    auto previous=b;dx::renderTextureSubImageRgba(0,-1,0,1,1,p);dx::renderTextureSubImageRgba(0,1,1,2,2,p);dx::renderTextureImageRgba(0,3,2,p);check(previous==b);
    dx::renderTextureSubImageRgba(0,1,1,1,1,p);check(b[10]==0&&b[11]==0xff&&b[4]==0xab);
    dx::renderSetActiveTextureUnit(0x84c1);dx::renderBindTexture(1);check(device.textureStages[1]==t);
    dx::renderSetActiveTextureUnit(0x84c0);device.rejectCompact=true;check(dx::renderTextureBeginUpload(1,2,2,0,false,false,true,false));t=pcD3D9LookupTexture(1);check(t->format==D3DFMT_A8R8G8B8&&device.textureStages[0]==t&&device.textureStages[1]==t);
    dx::renderTextureImageRgba(0,2,2,p);check(t->levels[0].bytes[0]==0&&t->levels[0].bytes[2]==255&&t->levels[0].bytes[3]==255);
    device.rejectAll=true;check(!dx::renderTextureBeginUpload(1,2,2,0,false,false,true,false));check(pcD3D9LookupTexture(1)==t);device.rejectAll=false;device.rejectCompact=false;
    check(dx::renderTextureBeginUpload(2,2,2,0,false,false,true,true));check(pcD3D9LookupTexture(2)->format==D3DFMT_A8R8G8B8);
    check(dx::renderTextureBeginUpload(3,2,2,0,false,false,false,false));check(pcD3D9LookupTexture(3)->format==D3DFMT_A8R8G8B8);
    setenv("OPTICRAFT_D3D9_PROFILE","1",1);check(dx::renderTextureBeginUpload(4,2,2,0,false,false,true,false));check(pcD3D9LookupTexture(4)->format==D3DFMT_A8R8G8B8);
    device.rejectBind=true;dx::renderBindTexture(3);check(!state.appliedTextureValid[0]);device.rejectBind=false;dx::renderBindTexture(3);check(state.appliedTextureValid[0]&&device.textureStages[0]==pcD3D9LookupTexture(3));
    auto binds=device.textureBinds;
    for(int i=0;i<1000;++i){dx::renderBindTexture(3);pcD3D9BindTextureStage(0);}
    check(device.textureBinds==binds);
    state.textureEnabled[0]=false;pcD3D9BindTextureStage(0);check(!device.textureStages[0]);
    binds=device.textureBinds;pcD3D9BindTextureStage(0);check(device.textureBinds==binds);
    state.textureEnabled[0]=true;pcD3D9BindTextureStage(0);check(device.textureStages[0]==pcD3D9LookupTexture(3));
    setenv("OPTICRAFT_D3D9_PROFILE","3",1);setenv("OPTICRAFT_D3D9_GREEDY","1",1);state.nextTextureId=100;
    std::vector<unsigned char> atlas(256*256*4);
    for(int y=0;y<256;++y)for(int x=0;x<256;++x){const int i=(y*256+x)*4;atlas[i]=x;atlas[i+1]=y;atlas[i+2]=255;atlas[i+3]=255;}
    check(dx::renderTextureBeginUpload(10,256,256,0,false,false,true,false));dx::renderTextureImageRgba(0,256,256,atlas.data());
    const int child=pcD3D9RepeatTileTexture(10,18);check(child==100&&pcD3D9RepeatTileTexture(10,18)==child);
    auto* repeat=pcD3D9LookupTexture(child);check(repeat&&repeat->format==D3DFMT_A8R8G8B8&&repeat->levels[0].width==16);
    auto& tile=repeat->levels[0].bytes;check(tile[0]==255&&tile[1]==17&&tile[2]==34&&tile[3]==255);
    // Alternate independently configured font-like and panorama-like textures.
    check(dx::renderTextureBeginUpload(50,2,2,0,false,true,false,false));
    dx::renderTextureParameters(false,false,true);
    check(dx::renderTextureBeginUpload(51,2,2,1,true,false,false,false));
    dx::renderTextureParameters(true,true,false);
    dx::renderApplyTextureQuality(true,1,false,1);
    for(int i=0;i<100;++i) {
        dx::renderBindTexture(50);
        check(device.sampler[0][D3DSAMP_ADDRESSU]==D3DTADDRESS_CLAMP&&device.sampler[0][D3DSAMP_MAGFILTER]==D3DTEXF_POINT&&device.sampler[0][D3DSAMP_MIPFILTER]==D3DTEXF_NONE);
        dx::renderBindTexture(51);
        check(device.sampler[0][D3DSAMP_ADDRESSU]==D3DTADDRESS_WRAP&&device.sampler[0][D3DSAMP_MAGFILTER]==D3DTEXF_LINEAR&&device.sampler[0][D3DSAMP_MIPFILTER]==D3DTEXF_POINT);
    }
    dx::renderSetActiveTextureUnit(0x84c1);dx::renderBindTexture(50);
    check(device.sampler[1][D3DSAMP_MAGFILTER]==D3DTEXF_POINT&&device.sampler[0][D3DSAMP_MAGFILTER]==D3DTEXF_LINEAR);
    dx::renderSetActiveTextureUnit(0x84c0);dx::renderBindTexture(50);
    dx::renderTextureParameters(true,false,false);
    check(device.sampler[0][D3DSAMP_MAGFILTER]==D3DTEXF_LINEAR&&device.sampler[1][D3DSAMP_MAGFILTER]==D3DTEXF_LINEAR);
    rejectSamplerStage=1;dx::renderTextureParameters(false,false,true);
    check(device.sampler[0][D3DSAMP_MAGFILTER]==D3DTEXF_POINT&&!state.appliedTextureValid[1]);
    rejectSamplerStage=-1;pcD3D9BindTextureStage(1);
    check(state.appliedTextureValid[1]&&device.sampler[1][D3DSAMP_MAGFILTER]==D3DTEXF_POINT);
    rejectSamplerStage=0;dx::renderBindTexture(51);check(!state.appliedTextureValid[0]);
    rejectSamplerStage=-1;dx::renderBindTexture(51);
    check(state.appliedTextureValid[0]&&device.sampler[0][D3DSAMP_MAGFILTER]==D3DTEXF_LINEAR);
    dx::renderBindTexture(child);check(device.sampler[0][D3DSAMP_ADDRESSU]==D3DTADDRESS_WRAP&&device.sampler[0][D3DSAMP_MAGFILTER]==D3DTEXF_POINT);
    dx::renderBindTexture(10);check(device.sampler[0][D3DSAMP_ADDRESSU]==D3DTADDRESS_WRAP&&device.sampler[0][D3DSAMP_MAGFILTER]==D3DTEXF_POINT);
    unsigned char green[]={0,255,0,255};dx::renderTextureSubImageRgba(0,32,16,1,1,green);check(tile[0]==0&&tile[1]==255&&tile[2]==0&&tile[3]==255);
    device.rejectCompact=true;check(dx::renderTextureBeginUpload(10,256,256,0,false,false,true,false));dx::renderTextureImageRgba(0,256,256,atlas.data());
    check(pcD3D9LookupTexture(child)==repeat&&tile[0]==255&&tile[1]==16&&tile[2]==32&&tile[3]==255);
    device.rejectAll=true;check(!pcD3D9RepeatTileTexture(10,19));device.rejectAll=false;
    check(dx::renderTextureBeginUpload(11,256,256,0,false,false,true,false));dx::renderTextureImageRgba(0,256,256,atlas.data());
    const int other=pcD3D9RepeatTileTexture(11,18);check(other&&other!=child);
    for(int i=0;i<512;++i){check(pcD3D9RepeatTileTexture(10,18)==child);check(pcD3D9RepeatTileTexture(11,18)==other);}
    std::vector<int> ids;
    for(int i=0;i<256;++i){if(i==18)continue;if(ids.size()==254)break;const int id=pcD3D9RepeatTileTexture(10,i);check(id);ids.push_back(id);}
    check(ids.size()==254);check(!pcD3D9RepeatTileTexture(10,255));
    for(int i=0;i<254;++i)check(pcD3D9RepeatTileTexture(10,i<18?i:i+1)==ids[static_cast<std::size_t>(i)]);
    dx::renderBindTexture(child);device.rejectBind=true;dx::renderDeleteTextures(1,&child);
    check(!pcD3D9LookupTexture(child)&&!state.appliedTextureValid[0]);
    device.rejectBind=false;pcD3D9BindTextureStage(0);check(state.appliedTextureValid[0]&&!device.textureStages[0]);
    const int replacement=pcD3D9RepeatTileTexture(10,18);check(replacement&&replacement!=child);
    int parent=10;dx::renderDeleteTextures(1,&parent);check(!pcD3D9LookupTexture(replacement)&&!pcD3D9LookupTexture(parent));
    for(int id:ids)check(!pcD3D9LookupTexture(id));
    check(pcD3D9RepeatTileTexture(11,18)==other);
    pcD3D9ClearTextures();check(!pcD3D9LookupTexture(other));
    check(dx::renderTextureBeginUpload(11,256,256,0,false,false,true,false));dx::renderTextureImageRgba(0,256,256,atlas.data());
    const int afterClear=pcD3D9RepeatTileTexture(11,18);check(afterClear&&afterClear!=other);
    unsetenv("OPTICRAFT_D3D9_GREEDY");
    device.rejectBind=true;pcD3D9ClearTextures();check(!state.appliedTextureValid[0]&&!state.appliedTextureValid[1]);
    device.rejectBind=false;pcD3D9BindTextureStage(0);pcD3D9BindTextureStage(1);check(state.appliedTextureValid[0]&&state.appliedTextureValid[1]);
    pcD3D9ClearTextures();check(state.textures.empty()&&!device.textureStages[0]&&!device.textureStages[1]);std::cout<<"Actual texture backend: PASS\n";
}
