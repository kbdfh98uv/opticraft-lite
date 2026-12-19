#include "pc/render/d3d9/PcD3D9Context.h"

#if PLATFORM_PC && defined(MC_WIN32)

#include <algorithm>
#include <array>

#include <d3d9.h>
#include <GLFW/glfw3.h>
// glfw3native.h only declares the native accessors when the platform macro
// is defined first (standard GLFW practice).
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

#include "pc/render/d3d9/PcD3D9Internal.h"
#include "pc/render/d3d9/PcD3D9LowSpecPolicy.h"
#include "platform/Log.h"

#if defined(PC_RETRO_XP_PROBE)
#include "pc/win32/RetroMemoryWin.h"
#endif

namespace
{
GLFWwindow* g_window = nullptr;
IDirect3D9* g_d3d = nullptr;
IDirect3DDevice9* g_device = nullptr;
D3DPRESENT_PARAMETERS g_present{};
bool g_sceneActive = false;
bool g_resizePending = false;
int g_samples = 0;
int g_backBufferWidth = 1;
int g_backBufferHeight = 1;
int g_renderProfile = -1;
bool g_nativeGui = false, g_worldActive = false, g_worldDisabled = false;
IDirect3DSurface9* g_worldColor = nullptr;
IDirect3DSurface9* g_worldDepth = nullptr;
IDirect3DSurface9* g_savedColor = nullptr;
IDirect3DSurface9* g_savedDepth = nullptr;
d3d9low::RenderSize g_worldSize{1,1};

void releaseSurface(IDirect3DSurface9*& surface)
{
    if (surface) surface->Release();
    surface = nullptr;
}
void releaseWorldSurfaces()
{
    releaseSurface(g_savedColor); releaseSurface(g_savedDepth);
    releaseSurface(g_worldColor); releaseSurface(g_worldDepth);
    g_worldActive = false;
}


HWND getWindowHandle(GLFWwindow* window)
{
    if (window == nullptr)
        return nullptr;

    return glfwGetWin32Window(window);
}

D3DFORMAT chooseDepthFormat(D3DFORMAT adapterFormat, D3DFORMAT backBufferFormat)
{
#if defined(PC_LEGACY_PENTIUM3_BUILD) && PC_LEGACY_PENTIUM3_BUILD
    constexpr std::array<D3DFORMAT, 3> candidates = {D3DFMT_D16, D3DFMT_D24X8, D3DFMT_D24S8};
#else
    constexpr std::array<D3DFORMAT, 3> candidates = {D3DFMT_D24S8, D3DFMT_D24X8, D3DFMT_D16};
#endif

    for (D3DFORMAT format : candidates)
    {
        if (FAILED(g_d3d->CheckDeviceFormat(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL,
                                            adapterFormat, D3DUSAGE_DEPTHSTENCIL,
                                            D3DRTYPE_SURFACE, format)))
            continue;
        if (FAILED(g_d3d->CheckDepthStencilMatch(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL,
                                                 adapterFormat, backBufferFormat, format)))
            continue;
        return format;
    }
    return D3DFMT_D16;
}

D3DMULTISAMPLE_TYPE sampleTypeForCount(int samples)
{
    switch (samples)
    {
        case 2: return D3DMULTISAMPLE_2_SAMPLES;
        case 4: return D3DMULTISAMPLE_4_SAMPLES;
        case 8: return D3DMULTISAMPLE_8_SAMPLES;
        case 16: return D3DMULTISAMPLE_16_SAMPLES;
        default: return D3DMULTISAMPLE_NONE;
    }
}

int chooseSampleCount(int requested, D3DFORMAT adapterFormat, D3DFORMAT depthFormat)
{
    constexpr std::array<int, 5> candidates = {16, 8, 4, 2, 0};
    for (int candidate : candidates)
    {
        if (candidate > requested)
            continue;
        const D3DMULTISAMPLE_TYPE type = sampleTypeForCount(candidate);
        if (type == D3DMULTISAMPLE_NONE)
            return 0;

        DWORD colorQuality = 0;
        DWORD depthQuality = 0;
        if (FAILED(g_d3d->CheckDeviceMultiSampleType(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL,
                                                     adapterFormat, TRUE, type, &colorQuality)))
            continue;
        if (FAILED(g_d3d->CheckDeviceMultiSampleType(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL,
                                                     depthFormat, TRUE, type, &depthQuality)))
            continue;
        return candidate;
    }
    return 0;
}

d3d9low::RenderSize desiredBackBufferSize()
{
    int width = 1, height = 1;
    if (g_window != nullptr)
        glfwGetFramebufferSize(g_window, &width, &height);
    return d3d9low::renderSize(width, height, g_nativeGui ? -1 : g_renderProfile);
}

void updateBackBufferSize()
{
    const auto size = desiredBackBufferSize();
    g_present.BackBufferWidth = static_cast<UINT>(size.width);
    g_present.BackBufferHeight = static_cast<UINT>(size.height);
}

bool refreshBackBufferSize()
{
    if (g_device == nullptr)
        return false;

    IDirect3DSurface9* backBuffer = nullptr;
    if (FAILED(g_device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &backBuffer)) || backBuffer == nullptr)
        return false;

    D3DSURFACE_DESC description{};
    const HRESULT result = backBuffer->GetDesc(&description);
    backBuffer->Release();
    if (FAILED(result))
        return false;

    g_backBufferWidth = std::max(static_cast<int>(description.Width), 1);
    g_backBufferHeight = std::max(static_cast<int>(description.Height), 1);

    D3DVIEWPORT9 viewport{};
    viewport.X = 0;
    viewport.Y = 0;
    viewport.Width = static_cast<DWORD>(g_backBufferWidth);
    viewport.Height = static_cast<DWORD>(g_backBufferHeight);
    viewport.MinZ = 0.0f;
    viewport.MaxZ = 1.0f;
    if (FAILED(g_device->SetViewport(&viewport)))
        return false;

    pcD3D9State().viewport = {{0, 0, g_backBufferWidth, g_backBufferHeight}};
    pcD3D9State().projectionTransformDirty = true;
    return true;
}

bool beginScene()
{
    if (g_device == nullptr)
        return false;
    if (g_sceneActive)
        return true;
    if (FAILED(g_device->BeginScene()))
        return false;
    g_sceneActive = true;
    return true;
}

void endScene()
{
    if (g_device == nullptr || !g_sceneActive)
        return;
    g_device->EndScene();
    g_sceneActive = false;
}

bool resetDevice()
{
    if (g_device == nullptr)
        return false;

    // Never reset a lost device against an iconified/zero-sized window.
    // Keep its last valid back buffer and retry after the window is restored.
    int width = 0, height = 0;
    if (g_window) glfwGetFramebufferSize(g_window, &width, &height);
    if (width <= 0 || height <= 0)
        return false;
    endScene();
    releaseWorldSurfaces();
    pcD3D9CaptureStateForReset();
    updateBackBufferSize();
    pcD3D9ClearQueries();
    pcD3D9ReleaseDynamicMeshBuffer();
    // CreateDevice/Reset take in-out parameters. Drivers may overwrite fields,
    // including on failure. Never feed these mutated values into the next retry.
    auto parameters = g_present;
    if (FAILED(g_device->Reset(&parameters)))
        return false;
    if (!refreshBackBufferSize())
        return false;
    g_resizePending = false;
    if (!beginScene())
        return false;
    pcD3D9RestoreStateAfterReset();
    return true;
}
}

bool pcD3D9Initialize(GLFWwindow* window, int requestedSamples)
{
    pcD3D9Shutdown();
    g_window = window;
    g_renderProfile = d3d9low::activeProfile();
    const char* nativeGui = std::getenv("OPTICRAFT_D3D9_NATIVE_GUI");
    g_nativeGui = (g_renderProfile == 2 || g_renderProfile == 3) && nativeGui && nativeGui[0] == '1' && nativeGui[1] == '\0';
    g_worldDisabled = false;
    if (g_nativeGui) requestedSamples = 0;
#if defined(PC_LEGACY_PENTIUM3_BUILD) && PC_LEGACY_PENTIUM3_BUILD
    requestedSamples = 0;
#endif

    const HWND hwnd = getWindowHandle(window);
    if (hwnd == nullptr)
        return false;

#if defined(PC_RETRO_XP_PROBE)
    using CreateD3D9=IDirect3D9* (WINAPI*)(UINT);
    static const auto create=retroWinMemory::loadSystemFunction<CreateD3D9>("d3d9.dll","Direct3DCreate9");
    g_d3d=create?create(D3D_SDK_VERSION):nullptr;
#else
    g_d3d = Direct3DCreate9(D3D_SDK_VERSION);
#endif
    if (g_d3d == nullptr)
        return false;

    D3DDISPLAYMODE displayMode{};
    if (FAILED(g_d3d->GetAdapterDisplayMode(D3DADAPTER_DEFAULT, &displayMode)))
    {
        pcD3D9Shutdown();
        return false;
    }

    g_present = {};
    g_present.Windowed = TRUE;
    g_present.SwapEffect = D3DSWAPEFFECT_DISCARD;
    g_present.BackBufferFormat = D3DFMT_UNKNOWN;
    g_present.EnableAutoDepthStencil = TRUE;
    g_present.AutoDepthStencilFormat = chooseDepthFormat(displayMode.Format, displayMode.Format);
    g_present.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    updateBackBufferSize();

    g_samples = chooseSampleCount(requestedSamples, displayMode.Format, g_present.AutoDepthStencilFormat);
    g_present.MultiSampleType = sampleTypeForCount(g_samples);
    g_present.MultiSampleQuality = 0;

    D3DCAPS9 caps{};
    g_d3d->GetDeviceCaps(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, &caps);
    const bool hardwareTransform = (caps.DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT) != 0;
    const unsigned int pixelShaderMajor = (caps.PixelShaderVersion >> 8) & 0xffu;
    const unsigned int pixelShaderMinor = caps.PixelShaderVersion & 0xffu;
    const unsigned int vertexShaderMajor = (caps.VertexShaderVersion >> 8) & 0xffu;
    const unsigned int vertexShaderMinor = caps.VertexShaderVersion & 0xffu;
    MC_LOG_INFO("d3d9",
                "Fixed-function renderer: HW_TL=%s textureStages=%lu simultaneousTextures=%lu "
                "PixelShaderVersion=%u.%u VertexShaderVersion=%u.%u (programmable shaders disabled)\n",
                hardwareTransform ? "yes" : "no",
                static_cast<unsigned long>(caps.MaxTextureBlendStages),
                static_cast<unsigned long>(caps.MaxSimultaneousTextures),
                pixelShaderMajor, pixelShaderMinor, vertexShaderMajor, vertexShaderMinor);
    const DWORD commonFlags = D3DCREATE_FPU_PRESERVE;
    const std::array<DWORD, 3> hardwareCandidates = {
        commonFlags | D3DCREATE_HARDWARE_VERTEXPROCESSING,
        commonFlags | D3DCREATE_MIXED_VERTEXPROCESSING,
        commonFlags | D3DCREATE_SOFTWARE_VERTEXPROCESSING
    };
    // Favor hardware transform even if that requires disabling AA. A
    // software vertex processing device is considerably more expensive on
    // low-end CPUs. Do not retry hardware flags on adapters lacking HW T&L.
    const auto preferred = g_present;
    const int preferredSamples = g_samples;
    const bool canUseDepth16 =
        preferred.AutoDepthStencilFormat != D3DFMT_D16 &&
        SUCCEEDED(g_d3d->CheckDeviceFormat(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL,
            displayMode.Format, D3DUSAGE_DEPTHSTENCIL, D3DRTYPE_SURFACE, D3DFMT_D16)) &&
        SUCCEEDED(g_d3d->CheckDepthStencilMatch(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL,
            displayMode.Format, displayMode.Format, D3DFMT_D16));

    HRESULT result = E_FAIL;
    for (std::size_t mode = hardwareTransform ? 0 : 2; mode < hardwareCandidates.size(); ++mode)
    {
        // Drivers sometimes advertise an AA/depth format and then reject
        // CreateDevice. Try a non-AA buffer and finally compatible D16.
        for (int fallback = 0; fallback < 3; ++fallback)
        {
            if ((fallback == 1 && preferredSamples == 0) ||
                (fallback == 2 && !canUseDepth16))
                continue;
            auto requested = preferred;
            const int samples = fallback == 0 ? preferredSamples : 0;
            requested.MultiSampleType = sampleTypeForCount(samples);
            requested.MultiSampleQuality = 0;
            if (fallback == 2)
                requested.AutoDepthStencilFormat = D3DFMT_D16;
            auto parameters = requested;
            result = g_d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hwnd,
                                         hardwareCandidates[mode], &parameters, &g_device);
            if (SUCCEEDED(result) && g_device)
            {
                g_present = requested;
                g_samples = samples;
                break;
            }
            if (g_device) { g_device->Release(); g_device = nullptr; }
        }
        if (g_device) break;
    }

    if (FAILED(result) || g_device == nullptr)
    {
        pcD3D9Shutdown();
        return false;
    }

    if (!refreshBackBufferSize())
    {
        pcD3D9Shutdown();
        return false;
    }
    if (!beginScene())
    {
        pcD3D9Shutdown();
        return false;
    }
    pcD3D9RestoreDefaultState();
    return true;
}

void pcD3D9Shutdown()
{
    endScene();
    pcD3D9ClearQueries();
    releaseWorldSurfaces();
    pcD3D9ClearDisplayLists();
    pcD3D9ClearTextures();
    pcD3D9ReleaseDynamicMeshBuffer();
    pcD3D9ReleaseSharedMeshResources();
    if (g_device != nullptr)
    {
        g_device->Release();
        g_device = nullptr;
    }
    if (g_d3d != nullptr)
    {
        g_d3d->Release();
        g_d3d = nullptr;
    }
    g_window = nullptr;
    g_present = {};
    g_resizePending = false;
    g_samples = 0;
    g_backBufferWidth = 1;
    g_backBufferHeight = 1;
    g_renderProfile = -1;
    g_nativeGui = false; g_worldDisabled = false;
}

bool pcD3D9Present()
{
    if (g_device == nullptr)
        return false;

    if (g_worldActive) pcD3D9EndLowResWorld();
    endScene();
    const HRESULT result = g_device->Present(nullptr, nullptr, nullptr, nullptr);
    if (result == D3DERR_DEVICELOST)
    {
        const HRESULT cooperative = g_device->TestCooperativeLevel();
        if (cooperative == D3DERR_DEVICENOTRESET)
            resetDevice();
        return false;
    }
    if (FAILED(result))
        return false;

    if (g_resizePending)
    {
        if (!pcD3D9ApplyPendingResize())
            return false;
        if (g_sceneActive)
            return true;
    }
    return beginScene();
}

void pcD3D9RequestResize()
{
    g_resizePending = true;
}

bool pcD3D9ApplyPendingResize()
{
    if (!g_resizePending)
        return true;
    if (g_device == nullptr)
        return false;

    int width = 1;
    int height = 1;
    if (g_window != nullptr)
        glfwGetFramebufferSize(g_window, &width, &height);
    // An iconified window can have a zero-sized drawable. Keep the last
    // valid buffer and retry when restored rather than resetting to 1x1.
    if (width <= 0 || height <= 0)
        return true;
    const auto size = d3d9low::renderSize(width, height, g_nativeGui ? -1 : g_renderProfile);
    if (size.width == g_backBufferWidth && size.height == g_backBufferHeight)
    {
        g_resizePending = false;
        return true;
    }
    return resetDevice();
}

bool pcD3D9GetBackBufferSize(int* width, int* height)
{
    if (width != nullptr)
        *width = g_backBufferWidth;
    if (height != nullptr)
        *height = g_backBufferHeight;
    return g_device != nullptr && g_backBufferWidth > 0 && g_backBufferHeight > 0;
}

bool pcD3D9GetTargetSize(int* width, int* height)
{
    if (!g_worldActive) return pcD3D9GetBackBufferSize(width, height);
    if (width) *width = g_worldSize.width;
    if (height) *height = g_worldSize.height;
    return true;
}

// Restore the original attachments before any UI or Present. StretchRect is
// outside BeginScene/EndScene, and uses POINT to preserve pixel-art edges.
static bool restoreWorldAttachments()
{
    bool ok = SUCCEEDED(g_device->SetDepthStencilSurface(nullptr));
    ok = SUCCEEDED(g_device->SetRenderTarget(0, g_savedColor)) && ok;
    ok = SUCCEEDED(g_device->SetDepthStencilSurface(g_savedDepth)) && ok;
    D3DVIEWPORT9 v{0,0,static_cast<DWORD>(g_backBufferWidth),static_cast<DWORD>(g_backBufferHeight),0.0f,1.0f};
    ok = SUCCEEDED(g_device->SetViewport(&v)) && ok;
    pcD3D9State().viewport = {{0,0,g_backBufferWidth,g_backBufferHeight}};
    pcD3D9State().projectionTransformDirty = true;
    return ok;
}

bool pcD3D9BeginLowResWorld(int* width, int* height)
{
    if (!g_device || !g_nativeGui || g_worldDisabled || g_worldActive || !g_sceneActive || !width || !height) return false;
    const auto size = d3d9low::renderSize(g_backBufferWidth, g_backBufferHeight, g_renderProfile);
    if (size.width == g_backBufferWidth && size.height == g_backBufferHeight) return false;
    if (FAILED(g_device->GetRenderTarget(0, &g_savedColor)) || !g_savedColor ||
        FAILED(g_device->GetDepthStencilSurface(&g_savedDepth)) || !g_savedDepth) {
        releaseWorldSurfaces(); g_worldDisabled = true; return false;
    }
    if (!g_worldColor || !g_worldDepth || g_worldSize.width != size.width || g_worldSize.height != size.height) {
        releaseSurface(g_worldColor); releaseSurface(g_worldDepth);
        D3DSURFACE_DESC desc{};
        if (FAILED(g_savedColor->GetDesc(&desc)) ||
            FAILED(g_device->CreateRenderTarget(size.width,size.height,desc.Format,D3DMULTISAMPLE_NONE,0,FALSE,&g_worldColor,nullptr)) || !g_worldColor ||
            FAILED(g_device->CreateDepthStencilSurface(size.width,size.height,g_present.AutoDepthStencilFormat,D3DMULTISAMPLE_NONE,0,TRUE,&g_worldDepth,nullptr)) || !g_worldDepth) {
            releaseWorldSurfaces(); g_worldDisabled = true; return false;
        }
        g_worldSize = size;
    }
    if (!pcD3D9SuspendScene()) { releaseWorldSurfaces(); g_worldDisabled = true; return false; }
    D3DVIEWPORT9 v{0,0,static_cast<DWORD>(size.width),static_cast<DWORD>(size.height),0.0f,1.0f};
    if (FAILED(g_device->SetDepthStencilSurface(nullptr)) || FAILED(g_device->SetRenderTarget(0,g_worldColor)) ||
        FAILED(g_device->SetDepthStencilSurface(g_worldDepth)) || FAILED(g_device->SetViewport(&v)) || !beginScene()) {
        const bool restored = restoreWorldAttachments();
        releaseWorldSurfaces(); g_worldDisabled = true;
        if (!restored || !beginScene()) resetDevice();
        return false;
    }
    g_worldActive = true;
    pcD3D9State().viewport = {{0,0,size.width,size.height}};
    pcD3D9State().projectionTransformDirty = true;
    *width = size.width; *height = size.height;
    return true;
}

bool pcD3D9EndLowResWorld()
{
    if (!g_worldActive || !g_device) return false;
    const bool suspended = pcD3D9SuspendScene();
    const bool restored = restoreWorldAttachments();
    const bool copied = suspended && restored && SUCCEEDED(g_device->StretchRect(g_worldColor,nullptr,g_savedColor,nullptr,D3DTEXF_POINT));
    g_worldActive = false;
    releaseSurface(g_savedColor); releaseSurface(g_savedDepth);
    const bool resumed = beginScene();
    if (!copied || !resumed) {
        g_worldDisabled = true;
        releaseWorldSurfaces();
        MC_LOG_WARN("d3d9", "Low resolution world pass failed; disabling independent GUI until restart\n");
        if (!restored || !resumed) resetDevice();
        return false;
    }
    return true;
}

bool pcD3D9SuspendScene()
{
    if (g_device == nullptr)
        return false;
    if (!g_sceneActive)
        return true;
    const HRESULT result = g_device->EndScene();
    if (FAILED(result))
        return false;
    g_sceneActive = false;
    return true;
}

bool pcD3D9ResumeScene()
{
    return beginScene();
}

bool pcD3D9SceneActive()
{
    return g_sceneActive;
}

IDirect3DDevice9* pcD3D9GetDevice()
{
    return g_device;
}

int pcD3D9GetSamples()
{
    return g_samples;
}

#endif
