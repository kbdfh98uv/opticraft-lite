#pragma once

// Desktop gamepad movement and right-stick camera tuning.
#define PLATFORM_ANALOG_MOVE_DEADZONE          0.20f
#define PLATFORM_ANALOG_MOVE_SCALE             1.0f
#define PLATFORM_DIRECT_CAMERA_ENABLED         1
#define PLATFORM_DIRECT_CAMERA_DEADZONE        0.18f
#define PLATFORM_DIRECT_CAMERA_SCALE           96.0f
#define PLATFORM_DIRECT_CAMERA_INVERT_X        0
#define PLATFORM_DIRECT_CAMERA_INVERT_Y        0
#define PLATFORM_DIRECT_CAMERA_REFERENCE_FPS   60.0f
#define PLATFORM_DIRECT_CAMERA_MAX_DT          0.10f

#ifndef PLATFORM_MOUSE_CAMERA_SCALE
#  define PLATFORM_MOUSE_CAMERA_SCALE          8.0f
#endif
