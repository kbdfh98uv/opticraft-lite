#include "pc/render/PcRenderBackendApi.h"

#if PLATFORM_PC && defined(MC_WIN32)

#include <algorithm>
#include <cstring>
#include <utility>

#include "pc/render/d3d9/PcD3D9Context.h"
#include "pc/render/d3d9/PcD3D9Internal.h"
#include "pc/render/d3d9/PcD3D9LowSpecPolicy.h"
#include "pc/render/d3d9/PcD3D9TexturePacking.h"
#include "pc/render/d3d9/PcD3D9RepeatTiles.h"
#include "pc/render/d3d9/PcD3D9RepeatCopy.h"
#include <array>
#include <unordered_map>
#include <vector>

namespace
{
// Child texture IDs stay stable for the life of their parent atlas. Managed
// surfaces are refreshed in place when level zero of the atlas is updated.
struct RepeatTile { int atlas; int tile; bool dirty; };
std::unordered_map<int,RepeatTile> g_repeatTiles;
// A fixed index for the most recently requested atlas. The map remains the
// owner of child records and handles alternate atlases and dirty updates.
int g_repeatLookupAtlas=0;
std::array<int,256> g_repeatLookup{};
void selectRepeatAtlas(int atlas) {
    if(g_repeatLookupAtlas==atlas)return;
    g_repeatLookupAtlas=atlas;
    g_repeatLookup.fill(0);
    for(const auto& pair:g_repeatTiles)
        if(pair.second.atlas==atlas)g_repeatLookup[static_cast<std::size_t>(pair.second.tile)]=pair.first;
}
void forgetRepeatLookup(const RepeatTile& child) {
    if(child.atlas==g_repeatLookupAtlas)g_repeatLookup[static_cast<std::size_t>(child.tile)]=0;
}
constexpr int kRepeatSize=16;
constexpr std::size_t kMaxRepeatTiles=256;
// D3D9 sampler state belongs to the stage, unlike OpenGL's texture object.
// Restore the selected texture's own policy on each real binding change.
bool applyTextureSampler(DWORD stage, const PcD3D9TextureRecord& record)
{
    bool ok=true;
    const DWORD address=record.clamp?D3DTADDRESS_CLAMP:D3DTADDRESS_WRAP;
    ok=pcD3D9SetSamplerState(stage,D3DSAMP_ADDRESSU,address)&&ok;
    ok=pcD3D9SetSamplerState(stage,D3DSAMP_ADDRESSV,address)&&ok;
    ok=pcD3D9SetSamplerState(stage,D3DSAMP_MINFILTER,record.minFilter)&&ok;
    ok=pcD3D9SetSamplerState(stage,D3DSAMP_MAGFILTER,record.magFilter)&&ok;
    ok=pcD3D9SetSamplerState(stage,D3DSAMP_MIPFILTER,record.mipFilter)&&ok;
    ok=pcD3D9SetSamplerState(stage,D3DSAMP_MAXANISOTROPY,record.anisotropy)&&ok;
    ok=pcD3D9SetSamplerState(stage,D3DSAMP_MAXMIPLEVEL,0)&&ok;
    return ok;
}
PcD3D9TextureRecord* boundRecord()
{
    auto& state=pcD3D9State();
    const auto it=state.textures.find(state.boundTextureIds[static_cast<std::size_t>(state.activeTextureUnit)]);
    return it==state.textures.end()?nullptr:&it->second;
}

// GL texture parameters affect the object, including simultaneous bindings.
// A failed sampler update must be retried before the next draw.
void applyBoundSampler(DWORD stage, const PcD3D9TextureRecord& record, bool hasRecord)
{
    auto& state=pcD3D9State();
    if(!applyTextureSampler(stage,record)) state.appliedTextureValid[stage]=false;
    const DWORD other=1u-stage;
    if(hasRecord && state.textureEnabled[other] &&
        state.boundTextureIds[other]==state.boundTextureIds[stage] &&
        !applyTextureSampler(other,record)) state.appliedTextureValid[other]=false;
}

bool copyRepeatTile(IDirect3DTexture9* atlas,IDirect3DTexture9* tile,int tileIndex)
{
    if(!atlas||!tile||tileIndex<0||tileIndex>255)return false;
    D3DSURFACE_DESC desc{},out{};
    if(FAILED(atlas->GetLevelDesc(0,&desc))||FAILED(tile->GetLevelDesc(0,&out))||
       desc.Width<16||desc.Height<16||desc.Width%16||desc.Height%16||desc.Width>16384||desc.Height>16384||
       out.Width!=kRepeatSize||out.Height!=kRepeatSize||out.Format!=D3DFMT_A8R8G8B8||
       (desc.Format!=D3DFMT_A8R8G8B8&&desc.Format!=D3DFMT_A4R4G4B4))return false;
    const int w=int(desc.Width/16),h=int(desc.Height/16),x=(tileIndex%16)*w,y=(tileIndex/16)*h;
    const RECT region{x,y,x+w,y+h};
    D3DLOCKED_RECT src{},dst{};
    if(FAILED(atlas->LockRect(0,&src,&region,D3DLOCK_READONLY)))return false;
    if(FAILED(tile->LockRect(0,&dst,nullptr,0))){atlas->UnlockRect(0);return false;}
    const bool valid=d3d9low::copyRepeatPixels(src.pBits,w,h,src.Pitch,dst.pBits,dst.Pitch,desc.Format==D3DFMT_A4R4G4B4);
    const bool dstOk=SUCCEEDED(tile->UnlockRect(0));
    const bool srcOk=SUCCEEDED(atlas->UnlockRect(0));
    return valid&&dstOk&&srcOk;
}

bool refreshRepeatTile(int child,RepeatTile& entry)
{
    entry.dirty=!copyRepeatTile(pcD3D9LookupTexture(entry.atlas),pcD3D9LookupTexture(child),entry.tile);
    return !entry.dirty;
}
void refreshRepeatTiles(int atlas,int x,int y,int width,int height)
{
    if(g_repeatTiles.empty())return;
    const auto& records=pcD3D9State().textures;
    const auto it=records.find(atlas);
    if(it==records.end())return;
    const int w=it->second.width/16,h=it->second.height/16;
    if(w<=0||h<=0)return;
    for(auto& pair:g_repeatTiles){auto& child=pair.second;if(child.atlas!=atlas)continue;
        const int tx=(child.tile%16)*w,ty=(child.tile/16)*h;
        if(tx<x+width&&tx+w>x&&ty<y+height&&ty+h>y)refreshRepeatTile(pair.first,child);
    }
}

D3DTEXTUREFILTERTYPE minFilter(bool blur, int mipmapLevel, bool mipmapLinear)
{
    if (mipmapLevel <= 0)
        return blur ? D3DTEXF_LINEAR : D3DTEXF_POINT;
    if (blur)
        return D3DTEXF_LINEAR;
    return D3DTEXF_POINT;
}
}

IDirect3DTexture9* pcD3D9LookupTexture(int textureId)
{
    auto& textures = pcD3D9State().textures;
    const auto it = textures.find(textureId);
    return it == textures.end() ? nullptr : it->second.texture;
}

bool pcD3D9GreedyEnabled()
{
    const char* enabled=std::getenv("OPTICRAFT_D3D9_GREEDY");
    const int profile=d3d9low::activeProfile();
    return (profile==2||profile==3)&&enabled&&enabled[0]=='1'&&enabled[1]=='\0';
}

int pcD3D9RepeatTileTexture(int atlas,int tile)
{
    if(!pcD3D9GreedyEnabled()||!pcD3D9Device()||atlas<=0||tile<0||tile>255||pcD3D9DisplayListRecording())return 0;
    auto& state=pcD3D9State();
    const auto source=state.textures.find(atlas);
    if(source==state.textures.end()||!source->second.texture||source->second.maxLevel!=0||source->second.blur||source->second.clamp)return 0;
    selectRepeatAtlas(atlas);
    const auto slot=static_cast<std::size_t>(tile);
    if(const int cached=g_repeatLookup[slot]) {
        const auto existing=g_repeatTiles.find(cached);
        if(existing!=g_repeatTiles.end())
            return !existing->second.dirty||refreshRepeatTile(cached,existing->second)?cached:0;
        g_repeatLookup[slot]=0;
    }
    if(g_repeatTiles.size()>=kMaxRepeatTiles)return 0;
    PcD3D9TextureRecord record;
    record.width=kRepeatSize;record.height=kRepeatSize;record.maxLevel=0;
    if(FAILED(pcD3D9Device()->CreateTexture(kRepeatSize,kRepeatSize,1,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&record.texture,nullptr))||!record.texture)return 0;
    if(!copyRepeatTile(source->second.texture,record.texture,tile))return 0;
    const int id=state.nextTextureId++;
    state.textures.emplace(id,std::move(record));
    g_repeatTiles.emplace(id,RepeatTile{atlas,tile,false});
    g_repeatLookup[slot]=id;
    return id;
}

void pcD3D9BindTextureStage(int stage)
{
    if (stage < 0 || stage > 1)
        return;
    IDirect3DDevice9* device = pcD3D9Device();
    if (device == nullptr)
        return;

    auto& state = pcD3D9State();
    const std::size_t index = static_cast<std::size_t>(stage);
    IDirect3DTexture9* texture = state.textureEnabled[index]
        ? state.boundTextures[index]
        : nullptr;
    if (state.appliedTextureValid[index] && state.appliedTextures[index] == texture)
        return;

    if (SUCCEEDED(device->SetTexture(stage, texture))) {
        state.appliedTextures[index] = texture;
        const auto record=state.textures.find(state.boundTextureIds[index]);
        state.appliedTextureValid[index] = !texture || record==state.textures.end() ||
            applyTextureSampler(static_cast<DWORD>(stage),record->second);
    } else {
        state.appliedTextureValid[index] = false;
    }
}

void pcD3D9ClearTextures()
{
    g_repeatTiles.clear();
    g_repeatLookupAtlas=0;
    g_repeatLookup.fill(0);
    auto& state = pcD3D9State();
    state.textures.clear();
    state.boundTextureIds = {{0, 0}};
    state.boundTextures = {{nullptr, nullptr}};
    state.appliedTextures = {{nullptr, nullptr}};
    state.appliedTextureValid = {{false, false}};
    pcD3D9MarkDrawStateDirty();
    pcD3D9BindTextureStage(0);
    pcD3D9BindTextureStage(1);
}

namespace PcD3D9RenderBackend
{
void renderBindTexture(int texture)
{
    if (pcD3D9DisplayListRecording())
    {
        pcD3D9RecordBindTexture(texture);
        return;
    }
    auto& state = pcD3D9State();
    const std::size_t index = static_cast<std::size_t>(state.activeTextureUnit);
    const auto repeat=g_repeatTiles.find(texture);
    if(repeat!=g_repeatTiles.end()&&repeat->second.dirty)refreshRepeatTile(texture,repeat->second);
    if (state.boundTextureIds[index] == texture) {
        if (!state.appliedTextureValid[index]) pcD3D9BindTextureStage(state.activeTextureUnit);
        return;
    }
    const bool wasStageTextured = state.textureEnabled[index] && state.boundTextures[index] != nullptr;
    state.boundTextureIds[index] = texture;
    state.boundTextures[index] = pcD3D9LookupTexture(texture);
    const bool isStageTextured = state.textureEnabled[index] && state.boundTextures[index] != nullptr;
    if (wasStageTextured != isStageTextured)
        pcD3D9MarkDrawStateDirty();
    pcD3D9BindTextureStage(state.activeTextureUnit);
}

void renderSetActiveTextureUnit(int textureUnit)
{
    if (pcD3D9DisplayListRecording())
    {
        pcD3D9RecordActiveTexture(textureUnit);
        return;
    }
    pcD3D9State().activeTextureUnit = pcD3D9TextureStageFromConstant(textureUnit);
}

void renderSetClientActiveTextureUnit(int textureUnit)
{
    pcD3D9State().clientTextureUnit = pcD3D9TextureStageFromConstant(textureUnit);
}

void renderSetMultiTextureCoord(int textureUnit, float u, float v)
{
    if (pcD3D9DisplayListRecording())
    {
        pcD3D9RecordMultiTextureCoord(textureUnit, u, v);
        return;
    }
    const int stage = pcD3D9TextureStageFromConstant(textureUnit);
    auto& state = pcD3D9State();
    const std::size_t index = static_cast<std::size_t>(stage);
    if (state.currentTexCoord[index][0] == u && state.currentTexCoord[index][1] == v)
        return;
    state.currentTexCoord[index] = {{u, v}};
    pcD3D9MarkTextureTransformDirty(stage);
}

void renderSetLightmapColors(const std::uint32_t*, int)
{
}

void renderGenerateTextures(int count, int* textures)
{
    if (count <= 0 || textures == nullptr)
        return;
    auto& state = pcD3D9State();
    for (int i = 0; i < count; ++i)
        textures[i] = state.nextTextureId++;
}

void renderDeleteTextures(int count, const int* textures)
{
    if (count <= 0 || textures == nullptr)
        return;
    auto& state = pcD3D9State();
    for (int i = 0; i < count; ++i)
    {
        const int id = textures[i];
        std::vector<int> children;
        for(auto it=g_repeatTiles.begin();it!=g_repeatTiles.end();){
            if(it->second.atlas==id){children.push_back(it->first);forgetRepeatLookup(it->second);it=g_repeatTiles.erase(it);}
            else if(it->first==id){forgetRepeatLookup(it->second);it=g_repeatTiles.erase(it);}
            else ++it;
        }
        if(!children.empty())renderDeleteTextures(static_cast<int>(children.size()),children.data());
        for (int stage = 0; stage < 2; ++stage)
        {
            if (state.boundTextureIds[static_cast<std::size_t>(stage)] == id)
            {
                state.boundTextureIds[static_cast<std::size_t>(stage)] = 0;
                state.boundTextures[static_cast<std::size_t>(stage)] = nullptr;
                state.appliedTextures[static_cast<std::size_t>(stage)] = nullptr;
                state.appliedTextureValid[static_cast<std::size_t>(stage)] = false;
                pcD3D9MarkDrawStateDirty();
                pcD3D9BindTextureStage(stage);
            }
        }
        state.textures.erase(id);
    }
}

bool renderTextureBeginUpload(int texture, int width, int height, int maxLevel,
                              bool blur, bool clamp, bool tileAtlas, bool highPrecision)
{
    IDirect3DDevice9* device = pcD3D9Device();
    if (device == nullptr || texture <= 0 || width <= 0 || height <= 0)
        return false;

    PcD3D9TextureRecord record;
    record.width = width;
    record.height = height;
    // Bound the mip chain to the dimensions, avoiding signed overflow.
    int availableLevels = 0;
    for (int size = std::max(width, height); size > 1; size /= 2) ++availableLevels;
    record.maxLevel = std::min(std::max(maxLevel, 0), availableLevels);
    record.blur = blur;
    record.clamp = clamp;
    record.minFilter = record.magFilter = blur ? D3DTEXF_LINEAR : D3DTEXF_POINT;
    record.mipFilter = record.maxLevel > 0 ? D3DTEXF_LINEAR : D3DTEXF_NONE;
    const UINT levels = static_cast<UINT>(record.maxLevel + 1);
    // Only the two pixel-art atlases, only on the explicitly selected extreme profiles.
    // Keep all other textures (including lightmaps, fonts and skins) at full precision.
    const bool compact = d3d9low::compactAtlas(d3d9low::parseProfile(std::getenv("OPTICRAFT_D3D9_PROFILE")), tileAtlas, highPrecision);
    if (compact && FAILED(device->CreateTexture(static_cast<UINT>(width), static_cast<UINT>(height), levels, 0,
                              D3DFMT_A4R4G4B4, D3DPOOL_MANAGED, &record.texture, nullptr))) {
        if (record.texture) record.texture->Release();
        record.texture = nullptr;
    }
    if (!record.texture && FAILED(device->CreateTexture(static_cast<UINT>(width), static_cast<UINT>(height), levels, 0,
                                     D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &record.texture, nullptr)))
        return false;
    if (!record.texture) return false;

    auto& state = pcD3D9State();
    state.textures[texture] = std::move(record);
    IDirect3DTexture9* uploadedTexture = pcD3D9LookupTexture(texture);
    for (int stage = 0; stage < 2; ++stage)
    {
        const std::size_t index = static_cast<std::size_t>(stage);
        if (state.boundTextureIds[index] == texture) {
            state.boundTextures[index] = uploadedTexture;
            state.appliedTextureValid[index] = false;
        }
    }
    const std::size_t activeIndex = static_cast<std::size_t>(state.activeTextureUnit);
    state.boundTextureIds[activeIndex] = texture;
    state.boundTextures[activeIndex] = uploadedTexture;
    pcD3D9MarkDrawStateDirty();
    pcD3D9BindTextureStage(0);
    pcD3D9BindTextureStage(1);
    return true;
}

bool renderTextureIsValid(int texture)
{
    return texture > 0 && pcD3D9LookupTexture(texture) != nullptr;
}

void renderTextureImageRgba(int level, int width, int height, const void* pixels)
{
    if (level < 0 || width <= 0 || height <= 0 || pixels == nullptr)
        return;
    const auto& state = pcD3D9State();
    IDirect3DTexture9* texture = state.boundTextures[static_cast<std::size_t>(state.activeTextureUnit)];
    if (texture == nullptr || static_cast<UINT>(level) >= texture->GetLevelCount())
        return;

    D3DSURFACE_DESC desc{};
    if (FAILED(texture->GetLevelDesc(static_cast<UINT>(level), &desc)) ||
        static_cast<UINT>(width) != desc.Width || static_cast<UINT>(height) != desc.Height) return;
    D3DLOCKED_RECT locked{};
    if (FAILED(texture->LockRect(static_cast<UINT>(level), &locked, nullptr, 0)))
        return;
    const bool packed=d3d9low::packRgba(pixels, width, height, locked.pBits, locked.Pitch, desc.Format == D3DFMT_A4R4G4B4);
    const bool unlocked=SUCCEEDED(texture->UnlockRect(static_cast<UINT>(level)));
    if(level==0&&packed&&unlocked)refreshRepeatTiles(state.boundTextureIds[static_cast<std::size_t>(state.activeTextureUnit)],0,0,width,height);
}

void renderTextureSubImageRgba(int level, int x, int y, int width, int height, const void* pixels)
{
    if (level < 0 || width <= 0 || height <= 0 || pixels == nullptr)
        return;
    const auto& state = pcD3D9State();
    IDirect3DTexture9* texture = state.boundTextures[static_cast<std::size_t>(state.activeTextureUnit)];
    if (texture == nullptr || static_cast<UINT>(level) >= texture->GetLevelCount())
        return;

    D3DSURFACE_DESC desc{};
    if (FAILED(texture->GetLevelDesc(static_cast<UINT>(level), &desc)) || x < 0 || y < 0 ||
        static_cast<UINT>(x) > desc.Width || static_cast<UINT>(y) > desc.Height ||
        static_cast<UINT>(width) > desc.Width-static_cast<UINT>(x) ||
        static_cast<UINT>(height) > desc.Height-static_cast<UINT>(y)) return;
    RECT region{x, y, x + width, y + height};
    D3DLOCKED_RECT locked{};
    if (FAILED(texture->LockRect(static_cast<UINT>(level), &locked, &region, 0)))
        return;
    const bool packed=d3d9low::packRgba(pixels, width, height, locked.pBits, locked.Pitch, desc.Format == D3DFMT_A4R4G4B4);
    const bool unlocked=SUCCEEDED(texture->UnlockRect(static_cast<UINT>(level)));
    if(level==0&&packed&&unlocked)refreshRepeatTiles(state.boundTextureIds[static_cast<std::size_t>(state.activeTextureUnit)],x,y,width,height);
}

void renderTextureParameters(bool blur, bool mipmaps, bool clamp)
{
    if (!pcD3D9Device()) return;
    const DWORD stage=static_cast<DWORD>(pcD3D9State().activeTextureUnit);
    PcD3D9TextureRecord temporary;
    auto* record=boundRecord();
    if (!record) record=&temporary;
    record->blur=blur;
    record->clamp=clamp;
    record->minFilter=record->magFilter=blur?D3DTEXF_LINEAR:D3DTEXF_POINT;
    record->mipFilter=mipmaps?D3DTEXF_LINEAR:D3DTEXF_NONE;
    applyBoundSampler(stage,*record,record!=&temporary);
}

void renderApplyTextureQuality(bool blur, int mipmapLevel, bool mipmapLinear, int anisotropy)
{
    IDirect3DDevice9* device = pcD3D9Device();
    if (device == nullptr)
        return;

    const DWORD stage = static_cast<DWORD>(pcD3D9State().activeTextureUnit);
    D3DCAPS9 caps{};
    device->GetDeviceCaps(&caps);
    const int requestedAnisotropy = std::max(anisotropy, 1);
    const DWORD maximumAnisotropy = std::max<DWORD>(caps.MaxAnisotropy, 1u);
    const DWORD usedAnisotropy = std::min<DWORD>(static_cast<DWORD>(requestedAnisotropy), maximumAnisotropy);
    const bool anisotropic = usedAnisotropy > 1 && (caps.TextureFilterCaps & D3DPTFILTERCAPS_MINFANISOTROPIC) != 0;

    PcD3D9TextureRecord temporary;
    auto* record=boundRecord();
    if (!record) record=&temporary;
    record->blur=blur;
    record->minFilter=anisotropic ? D3DTEXF_ANISOTROPIC : minFilter(blur, mipmapLevel, mipmapLinear);
    record->magFilter=blur ? D3DTEXF_LINEAR : D3DTEXF_POINT;
    record->mipFilter=mipmapLevel>0 ? (mipmapLinear?D3DTEXF_LINEAR:D3DTEXF_POINT) : D3DTEXF_NONE;
    record->anisotropy=usedAnisotropy;
    applyBoundSampler(stage,*record,record!=&temporary);
}

int renderGetMaxAnisotropy()
{
    IDirect3DDevice9* device = pcD3D9Device();
    if (device == nullptr)
        return 1;
    D3DCAPS9 caps{};
    if (FAILED(device->GetDeviceCaps(&caps)) || (caps.TextureFilterCaps & D3DPTFILTERCAPS_MINFANISOTROPIC) == 0)
        return 1;
    return static_cast<int>(std::max<DWORD>(caps.MaxAnisotropy, 1u));
}

int renderGetMaxSamples()
{
    return pcD3D9GetSamples();
}

void renderResetResources()
{
    pcD3D9ClearDisplayLists();
    pcD3D9ClearQueries();
    pcD3D9ClearTextures();
}
}

#endif
