#pragma once

#include "platform/PlatformConfig.h"

// Desktop lifecycle policies.
#define PLATFORM_LOAD_TERRAIN_MIN_MS               0
#define PLATFORM_LOAD_TERRAIN_WARMUP_MS            0
#define PLATFORM_PRELOAD_LIGHTING_STEPS            0
#define PLATFORM_UNLOAD_AFTER_PRELOAD              1
#define PLATFORM_DEFER_PORTAL_TRANSITION           0
#define PLATFORM_UNFOCUSED_RENDER_FRAME_INTERVAL  10
#define PLATFORM_MUTE_AUDIO_WHEN_MINIMIZED          1

#define PLATFORM_CLIENT_TIMER_HACK_THREAD          1
#ifdef NO_NETWORK
#  define PLATFORM_CLIENT_PAID_CHECK               0
#else
#  define PLATFORM_CLIENT_PAID_CHECK               1
#endif
#define PLATFORM_SYNC_STATS_ON_GUI_CHANGE          1
#define PLATFORM_EXIT_PROCESS_ON_SHUTDOWN          1
#define PLATFORM_RETURN_TO_MENU_ON_OOM             0
#define PLATFORM_RELEASE_OLD_WORLD_BEFORE_PORTAL   0
#define PLATFORM_HAS_ONLINE_SKIN_DOWNLOAD          1
