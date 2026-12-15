#pragma once
#include "platform/PlatformConfig.h"
#if PLATFORM_PC && defined(MC_WIN32)
// For opt-in greedy opaque terrain. Returns 0 if the atlas/driver cannot
// produce a repeatable tile; callers must retain their original atlas faces.
bool pcD3D9GreedyEnabled();
int pcD3D9RepeatTileTexture(int atlas,int tile);
#endif
