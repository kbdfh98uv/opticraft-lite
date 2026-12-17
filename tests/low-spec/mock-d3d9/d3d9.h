#pragma once
// Test double only. Never included in the production Windows build.
#include <cstdint>
#include <vector>
#include <cstdlib>
#include <algorithm>
using UINT=unsigned int; using DWORD=std::uint32_t; using INT=int; using HRESULT=int; using D3DCOLOR=DWORD;
constexpr HRESULT S_OK=0, E_FAIL=-1;
#define FAILED(x) ((x)<0)
#define SUCCEEDED(x) ((x)>=0)
#define D3DCOLOR_ARGB(a,r,g,b) ((DWORD(a)<<24)|(DWORD(r)<<16)|(DWORD(g)<<8)|DWORD(b))
constexpr DWORD D3DFVF_XYZ=2, D3DFVF_NORMAL=16, D3DFVF_DIFFUSE=64, D3DFVF_TEX2=512;
constexpr DWORD D3DUSAGE_WRITEONLY=8, D3DUSAGE_DYNAMIC=512, D3DLOCK_READONLY=16, D3DLOCK_DISCARD=8192, D3DLOCK_NOOVERWRITE=4096;
constexpr int D3DFMT_INDEX16=101, D3DPOOL_MANAGED=1, D3DPOOL_DEFAULT=0;
enum D3DPRIMITIVETYPE {D3DPT_POINTLIST=1,D3DPT_LINELIST,D3DPT_LINESTRIP,D3DPT_TRIANGLELIST,D3DPT_TRIANGLESTRIP,D3DPT_TRIANGLEFAN};
struct D3DMATRIX {union {float m[4][4]; struct {float _11,_12,_13,_14,_21,_22,_23,_24,_31,_32,_33,_34,_41,_42,_43,_44;};};};
struct D3DCAPS9 {DWORD MaxPrimitiveCount=6, MaxVertexIndex=65535, MaxAnisotropy=1, TextureFilterCaps=0, DevCaps=0, PixelShaderVersion=0, VertexShaderVersion=0, MaxTextureBlendStages=2, MaxSimultaneousTextures=2;};
using D3DRENDERSTATETYPE=int; using D3DTEXTURESTAGESTATETYPE=int; using D3DSAMPLERSTATETYPE=int; using D3DCMPFUNC=int; using D3DBLEND=int; using D3DTEXTUREFILTERTYPE=int;
struct D3DLIGHT9 {};
constexpr int D3DFMT_A4R4G4B4=26,D3DFMT_A8R8G8B8=21;
constexpr int D3DTEXF_NONE=0,D3DTEXF_POINT=1,D3DTEXF_LINEAR=2,D3DTEXF_ANISOTROPIC=3;
constexpr int D3DSAMP_MINFILTER=1,D3DSAMP_MAGFILTER=2,D3DSAMP_MIPFILTER=3,D3DSAMP_ADDRESSU=4,D3DSAMP_ADDRESSV=5,D3DSAMP_MAXANISOTROPY=6,D3DSAMP_MAXMIPLEVEL=7,D3DTADDRESS_CLAMP=1,D3DTADDRESS_WRAP=2,D3DPTFILTERCAPS_MINFANISOTROPIC=1;
struct RECT {int left,top,right,bottom;};
struct D3DLOCKED_RECT {int Pitch;void* pBits;};
struct D3DSURFACE_DESC {int Format;UINT Width,Height;};
struct IDirect3DBaseTexture9 {};
struct IDirect3DTexture9:IDirect3DBaseTexture9 {
    struct Level {UINT width,height,pitch;std::vector<unsigned char> bytes;};
    int format; bool locked=false; std::vector<Level> levels;
    IDirect3DTexture9(UINT w,UINT h,UINT count,int f):format(f){for(UINT i=0;i<count;++i){UINT pitch=w*(f==D3DFMT_A4R4G4B4?2:4)+4;levels.push_back({w,h,pitch,std::vector<unsigned char>(pitch*h,0xAB)});w=std::max(1u,w/2);h=std::max(1u,h/2);}}
    UINT GetLevelCount(){return levels.size();}
    HRESULT GetLevelDesc(UINT i,D3DSURFACE_DESC* d){if(i>=levels.size())return E_FAIL;*d={format,levels[i].width,levels[i].height};return S_OK;}
    HRESULT LockRect(UINT i,D3DLOCKED_RECT* d,const RECT* r,DWORD){if(locked||i>=levels.size())return E_FAIL;auto& l=levels[i];if(r&&(r->left<0||r->top<0||r->right>int(l.width)||r->bottom>int(l.height)))return E_FAIL;d->Pitch=l.pitch;d->pBits=l.bytes.data()+(r?r->top*l.pitch+r->left*(format==D3DFMT_A4R4G4B4?2:4):0);locked=true;return S_OK;}
    HRESULT UnlockRect(UINT){locked=false;return S_OK;}
    void Release(){delete this;}
};
struct MockLock {UINT offset,bytes; DWORD flags;};
struct MockDraw {INT base; UINT vertices,primitives; bool indexed;};
struct MockBuffer {
    std::vector<unsigned char> data; std::vector<MockLock> locks; bool failNoOverwrite=false; bool locked=false;
    explicit MockBuffer(UINT n):data(n){}
    HRESULT Lock(UINT offset, UINT bytes, void** out, DWORD flags) {
        if (locked || offset>data.size() || (bytes && bytes>data.size()-offset) || (failNoOverwrite && flags==D3DLOCK_NOOVERWRITE)) return E_FAIL;
        locks.push_back({offset,bytes,flags}); locked=true; *out=data.data()+offset; return S_OK;
    }
    HRESULT Unlock(){ if(!locked)return E_FAIL; locked=false; return S_OK; }
    void Release(){delete this;}
};
struct IDirect3DVertexBuffer9:MockBuffer{using MockBuffer::MockBuffer;};
struct IDirect3DIndexBuffer9:MockBuffer{using MockBuffer::MockBuffer;};
using HWND=void*;
using D3DFORMAT=int; using D3DMULTISAMPLE_TYPE=int;
constexpr int FALSE=0, TRUE=1, D3DADAPTER_DEFAULT=0,D3DDEVTYPE_HAL=1,D3DUSAGE_DEPTHSTENCIL=2,D3DRTYPE_SURFACE=1,
 D3DFMT_D24S8=75,D3DFMT_D24X8=77,D3DFMT_D16=80,D3DFMT_UNKNOWN=0,D3DSWAPEFFECT_DISCARD=1,
 D3DPRESENT_INTERVAL_IMMEDIATE=1,D3DBACKBUFFER_TYPE_MONO=0,D3D_SDK_VERSION=32,
 D3DMULTISAMPLE_NONE=0,D3DMULTISAMPLE_2_SAMPLES=2,D3DMULTISAMPLE_4_SAMPLES=4,D3DMULTISAMPLE_8_SAMPLES=8,D3DMULTISAMPLE_16_SAMPLES=16,
 D3DDEVCAPS_HWTRANSFORMANDLIGHT=1,D3DCREATE_FPU_PRESERVE=2,D3DCREATE_HARDWARE_VERTEXPROCESSING=4,
 D3DCREATE_SOFTWARE_VERTEXPROCESSING=8,D3DCREATE_MIXED_VERTEXPROCESSING=16;
constexpr HRESULT D3DERR_DEVICELOST=-2,D3DERR_DEVICENOTRESET=-3;
struct D3DDISPLAYMODE {D3DFORMAT Format=D3DFMT_A8R8G8B8;};
struct D3DPRESENT_PARAMETERS {UINT BackBufferWidth=0,BackBufferHeight=0; int Windowed=0,SwapEffect=0,BackBufferFormat=0,EnableAutoDepthStencil=0,AutoDepthStencilFormat=0,PresentationInterval=0,MultiSampleType=0,MultiSampleQuality=0;};
struct D3DVIEWPORT9 {DWORD X,Y,Width,Height;float MinZ,MaxZ;};
struct IDirect3DSurface9 {D3DSURFACE_DESC desc; HRESULT GetDesc(D3DSURFACE_DESC* d){*d=desc;return S_OK;} void Release(){delete this;}};
struct IDirect3DDevice9 {
    IDirect3DVertexBuffer9* vb=nullptr; IDirect3DIndexBuffer9* ib=nullptr; UINT stride=0; D3DCAPS9 caps{};
    std::vector<MockDraw> draws; unsigned unbinds=0;
    bool rejectCompact=false, rejectAll=false, rejectBind=false; IDirect3DBaseTexture9* textureStages[2]{};
    UINT width=0,height=0,resets=0,presents=0; bool scene=false; HRESULT nextPresent=S_OK,cooperative=S_OK; D3DVIEWPORT9 viewport{};
    D3DSURFACE_DESC target{},depth{};
    unsigned blits=0, creates=0; bool rejectTarget=false, rejectBlit=false;
    HRESULT GetRenderTarget(UINT, IDirect3DSurface9** s){*s=new IDirect3DSurface9{target.Width?target:D3DSURFACE_DESC{D3DFMT_A8R8G8B8,width,height}};return S_OK;}
    HRESULT GetDepthStencilSurface(IDirect3DSurface9** s){*s=new IDirect3DSurface9{depth.Width?depth:D3DSURFACE_DESC{D3DFMT_D16,width,height}};return S_OK;}
    HRESULT CreateRenderTarget(UINT w,UINT h,int f,int,DWORD,int,IDirect3DSurface9** s,void*){*s=nullptr;if(rejectTarget)return E_FAIL;*s=new IDirect3DSurface9{{f,w,h}};++creates;return S_OK;}
    HRESULT CreateDepthStencilSurface(UINT w,UINT h,int f,int,DWORD,int,IDirect3DSurface9** s,void*){return CreateRenderTarget(w,h,f,0,0,0,s,nullptr);}
    HRESULT SetRenderTarget(UINT,IDirect3DSurface9* s){if(!s)return E_FAIL;target=s->desc;return S_OK;}
    HRESULT SetDepthStencilSurface(IDirect3DSurface9* s){depth=s?s->desc:D3DSURFACE_DESC{};return S_OK;}
    HRESULT StretchRect(IDirect3DSurface9* a,void*,IDirect3DSurface9* b,void*,int){if(scene||!a||!b||rejectBlit)return E_FAIL;++blits;return S_OK;}

    HRESULT Reset(D3DPRESENT_PARAMETERS* p){if(scene||!p->BackBufferWidth||!p->BackBufferHeight)return E_FAIL;width=p->BackBufferWidth;height=p->BackBufferHeight;target={};depth={};++resets;return S_OK;}
    HRESULT GetBackBuffer(UINT,UINT,int,IDirect3DSurface9** s){*s=new IDirect3DSurface9{{D3DFMT_A8R8G8B8,width,height}};return S_OK;}
    HRESULT SetViewport(const D3DVIEWPORT9* v){if(v->Width>(target.Width?target.Width:width)||v->Height>(target.Height?target.Height:height))return E_FAIL;viewport=*v;return S_OK;}
    HRESULT BeginScene(){if(scene)return E_FAIL;scene=true;return S_OK;}
    HRESULT EndScene(){if(!scene)return E_FAIL;scene=false;return S_OK;}
    HRESULT Present(void*,void*,void*,void*){if(scene)return E_FAIL;++presents;auto r=nextPresent;nextPresent=S_OK;return r;}
    HRESULT TestCooperativeLevel(){return cooperative;}
    void Release(){delete this;}
    HRESULT CreateTexture(UINT w,UINT h,UINT levels,DWORD,int f,int,IDirect3DTexture9** out,void*){*out=nullptr;if(rejectAll||(rejectCompact&&f==D3DFMT_A4R4G4B4))return E_FAIL;*out=new IDirect3DTexture9(w,h,levels,f);return S_OK;}
    DWORD sampler[2][16]{};
    HRESULT GetSamplerState(DWORD stage,int type,DWORD* out){if(stage>=2||type<0||type>=16)return E_FAIL;*out=sampler[stage][type];return S_OK;}
    unsigned textureBinds=0;
    HRESULT SetTexture(DWORD stage,IDirect3DBaseTexture9* texture){++textureBinds;if(rejectBind)return E_FAIL;textureStages[stage]=texture;return S_OK;}
    HRESULT GetDeviceCaps(D3DCAPS9* c){*c=caps;return S_OK;}
    HRESULT CreateVertexBuffer(UINT n,DWORD,DWORD,int,IDirect3DVertexBuffer9** out,void*){*out=new IDirect3DVertexBuffer9(n);return S_OK;}
    HRESULT CreateIndexBuffer(UINT n,DWORD,int,int,IDirect3DIndexBuffer9** out,void*){*out=new IDirect3DIndexBuffer9(n);return S_OK;}
    HRESULT SetStreamSource(UINT,IDirect3DVertexBuffer9* b,UINT,UINT s){vb=b;stride=s;if(!b)++unbinds;return S_OK;}
    HRESULT SetIndices(IDirect3DIndexBuffer9* b){ib=b;return S_OK;}
    HRESULT DrawIndexedPrimitive(D3DPRIMITIVETYPE,INT base,UINT,UINT n,UINT,UINT prim){if(!vb||!ib||base<0||prim>caps.MaxPrimitiveCount||n>caps.MaxVertexIndex+1ull||(std::uint64_t(base)+n)*stride>vb->data.size())return E_FAIL;draws.push_back({base,n,prim,true});return S_OK;}
    HRESULT DrawPrimitive(D3DPRIMITIVETYPE,UINT base,UINT prim){if(!vb||prim>caps.MaxPrimitiveCount||std::uint64_t(base)*stride>=vb->data.size())return E_FAIL;draws.push_back({static_cast<INT>(base),0,prim,false});return S_OK;}
};

struct MockDeviceAttempt { DWORD behavior; D3DPRESENT_PARAMETERS parameters; };
inline std::vector<MockDeviceAttempt> mockDeviceAttempts;
inline bool mockHardwareTransform=false, mockRejectAA=false, mockRequireDepth16=false,
    mockRejectHardware=false, mockRejectAllDevices=false, mockMutateParameters=false;
struct IDirect3D9 {
    HRESULT CheckDeviceFormat(int,int,int,int,int,int){return S_OK;}
    HRESULT CheckDepthStencilMatch(int,int,int,int,int){return S_OK;}
    HRESULT CheckDeviceMultiSampleType(int,int,int,int,int,DWORD* q){*q=1;return S_OK;}
    HRESULT GetAdapterDisplayMode(int,D3DDISPLAYMODE* m){*m={};return S_OK;}
    HRESULT GetDeviceCaps(int,int,D3DCAPS9* c){*c={};if(mockHardwareTransform)c->DevCaps=D3DDEVCAPS_HWTRANSFORMANDLIGHT;return S_OK;}
    HRESULT CreateDevice(int,int,HWND,DWORD behavior,D3DPRESENT_PARAMETERS* p,IDirect3DDevice9** d){
        mockDeviceAttempts.push_back({behavior,*p}); *d=nullptr;
        bool reject=mockRejectAllDevices || (mockRejectAA && p->MultiSampleType!=D3DMULTISAMPLE_NONE) ||
          (mockRequireDepth16 && p->AutoDepthStencilFormat!=D3DFMT_D16) ||
          (mockRejectHardware && !(behavior&D3DCREATE_SOFTWARE_VERTEXPROCESSING));
        if(!reject){*d=new IDirect3DDevice9;(*d)->width=p->BackBufferWidth;(*d)->height=p->BackBufferHeight;}
        if(mockMutateParameters) {*p={};}
        return reject?E_FAIL:S_OK;
    }
    void Release(){delete this;}
};
inline IDirect3D9* Direct3DCreate9(int){return new IDirect3D9;}
