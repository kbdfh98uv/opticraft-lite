#include "platform/PlatformConfig.h"
#include "platform/PlatformTuning.h"
#include "pc/tuning/PcLegacyTuning.h"
#include "pc/render/d3d9/PcD3D9LowSpecPolicy.h"
#if !defined(__i386__) && !defined(_M_IX86)
#error "The Pentium III profile must target 32-bit x86."
#endif
#if !defined(__SSE__)
#error "Pentium III requires SSE1."
#endif
#if defined(__SSE2__) || defined(__AVX__) || defined(__AVX2__)
#error "The Pentium III target must not enable SSE2 or AVX."
#endif
static_assert(PLATFORM_PC_PENTIUM3 == 1, "P3 profile marker missing.");
static_assert(PLATFORM_HAS_LIMITED_MEMORY == 1, "P3 crash reserve policy missing.");
static_assert(PC_LEGACY_VISIBLE_CHUNK_RADIUS == 2, "P3 visible radius mismatch.");
static_assert(PC_LEGACY_CHUNK_CACHE_RADIUS == 3, "P3 chunk cache mismatch.");
static_assert(PC_LEGACY_CHUNK_UNLOAD_RADIUS == 4, "P3 unload radius mismatch.");
static_assert(PC_LEGACY_ASYNC_GENERATION_QUEUE_LIMIT == 2, "P3 queue mismatch.");
static_assert(PC_LEGACY_MAX_LIVE_MOBS == 8, "P3 live mob cap mismatch.");
static_assert(PC_LEGACY_PATHFIND_MAX_NODES == 128, "P3 pathfinding cap mismatch.");
static_assert(d3d9low::defaultProfile() == 3, "P3 default D3D9 profile mismatch.");
static_assert(d3d9low::budget(3).cacheBytes == 1024u*1024u, "P3 geometry cache mismatch.");
static_assert(d3d9low::renderSize(1280,720,3).width == 480, "P3 render width mismatch.");
static_assert(d3d9low::renderSize(1280,720,3).height == 270, "P3 render height mismatch.");
int main() { return 0; }
