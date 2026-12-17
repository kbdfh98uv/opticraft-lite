#include "pc/render/PcRenderBackend.h"

int main()
{
#if PLATFORM_PC_LEGACY && defined(MC_WIN32)
    constexpr PcRenderBackendType expectedDefault = PcRenderBackendType::Direct3D9;
#else
    constexpr PcRenderBackendType expectedDefault = PcRenderBackendType::OpenGL;
#endif

    if (pcRenderBackendDefault() != expectedDefault)
        return 1;
    if (!pcRenderBackendIsSupported(expectedDefault))
        return 2;

    // D3D9 is retained only when the active build supports that backend.
    pcRenderBackendSetRequested(PcRenderBackendType::Direct3D9);
    if (pcRenderBackendGetRequested() != expectedDefault)
        return 3;

    pcRenderBackendSetRequested(PcRenderBackendType::Software);
    if (pcRenderBackendGetRequested() != PcRenderBackendType::Software)
        return 4;

    pcRenderBackendSetRequested(PcRenderBackendType::OpenGL);
    if (pcRenderBackendGetRequested() != PcRenderBackendType::OpenGL)
        return 5;

    return 0;
}
