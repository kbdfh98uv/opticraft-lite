cmake_minimum_required(VERSION 3.21)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(OptiCraftLowSpecLauncher LANGUAGES C CXX)
    enable_testing()
endif()
add_executable(LowSpecProfileTests ProfileTests.cpp)
target_compile_features(LowSpecProfileTests PRIVATE cxx_std_17)
add_test(NAME LowSpecProfileTests COMMAND LowSpecProfileTests)
add_executable(LowSpecViewDistanceTests ViewDistanceTests.cpp ../../src/platform/world/ViewDistancePolicy.cpp)
target_compile_features(LowSpecViewDistanceTests PRIVATE cxx_std_17)
target_compile_definitions(LowSpecViewDistanceTests PRIVATE PC_LEGACY_BUILD=1)
target_include_directories(LowSpecViewDistanceTests PRIVATE ../../src)
add_test(NAME LowSpecViewDistanceTests COMMAND LowSpecViewDistanceTests)

# Keep backend defaults and unsupported-backend fallback covered in both
# the Windows Legacy profile and the normal PC profile.
foreach(profile IN ITEMS Legacy Standard)
    add_executable(LowSpecRenderBackend${profile}Tests
        RenderBackendTests.cpp
        ../../src/pc/render/PcRenderBackend.cpp
    )
    target_compile_features(LowSpecRenderBackend${profile}Tests PRIVATE cxx_std_17)
    target_compile_definitions(LowSpecRenderBackend${profile}Tests PRIVATE
        PLATFORM_PC=1 MC_WIN32=1)
    target_include_directories(LowSpecRenderBackend${profile}Tests PRIVATE ../../src)
    if(profile STREQUAL "Legacy")
        target_compile_definitions(LowSpecRenderBackend${profile}Tests PRIVATE PC_LEGACY_BUILD=1)
    endif()
    add_test(NAME LowSpecRenderBackend${profile}Tests COMMAND LowSpecRenderBackend${profile}Tests)
endforeach()
if(WIN32 AND NOT PC_RETRO_WIN98_PROBE AND (PC_LEGACY_BUILD OR CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR))
    enable_language(RC)
    configure_file(LauncherResources.rc.in "${CMAKE_CURRENT_BINARY_DIR}/LauncherResources.rc" @ONLY)
    add_executable(OptiCraftLauncher WIN32
        Launcher.cpp
        LauncherCore.inl
        LauncherIcons.inl
        LauncherProfiles.inl
        LauncherLayout.inl
        LauncherDrawing.inl
        LauncherWindow.inl
        "${CMAKE_CURRENT_BINARY_DIR}/LauncherResources.rc"
    )
    target_compile_features(OptiCraftLauncher PRIVATE cxx_std_17)
    target_compile_definitions(OptiCraftLauncher PRIVATE UNICODE _UNICODE)
    target_include_directories(OptiCraftLauncher PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(OptiCraftLauncher PRIVATE user32 gdi32 shell32 msimg32 gdiplus ole32 uxtheme)
    if(MINGW)
        target_link_options(OptiCraftLauncher PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
    if(PC_RETRO_XP_PROBE)
        target_compile_definitions(OptiCraftLauncher PRIVATE
            PC_RETRO_XP_PROBE=1 WINVER=0x0501 _WIN32_WINNT=0x0501)
        target_link_options(OptiCraftLauncher PRIVATE
            -Wl,--major-subsystem-version,5,--minor-subsystem-version,1)
    endif()
    if(TARGET OptiCraft)
        add_custom_command(TARGET OptiCraftLauncher POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:OptiCraft>"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:OptiCraftLauncher>" "$<TARGET_FILE_DIR:OptiCraft>/OptiCraftLauncher.exe"
            VERBATIM)
    endif()
endif()
add_executable(LowSpecD3D9PolicyTests D3D9PolicyTests.cpp)
target_compile_features(LowSpecD3D9PolicyTests PRIVATE cxx_std_17)
target_include_directories(LowSpecD3D9PolicyTests PRIVATE ../../src)
add_test(NAME LowSpecD3D9PolicyTests COMMAND LowSpecD3D9PolicyTests)
if(NOT WIN32)
    add_executable(LowSpecD3D9MeshMockTests D3D9MeshMockTests.cpp ../../src/pc/render/d3d9/PcD3D9Mesh.cpp)
    target_compile_features(LowSpecD3D9MeshMockTests PRIVATE cxx_std_17)
    target_compile_definitions(LowSpecD3D9MeshMockTests PRIVATE MC_WIN32=1 PLATFORM_PC=1)
    target_include_directories(LowSpecD3D9MeshMockTests PRIVATE mock-d3d9 ../../src)
    add_test(NAME LowSpecD3D9MeshMockTests COMMAND LowSpecD3D9MeshMockTests)
endif()
foreach(mode IN ITEMS Legacy Standard)
    add_executable(LowSpecNibble${mode}Tests NibbleStorageTests.cpp)
    target_compile_features(LowSpecNibble${mode}Tests PRIVATE cxx_std_17)
    target_include_directories(LowSpecNibble${mode}Tests PRIVATE ../../src)
    if(mode STREQUAL "Legacy")
        target_compile_definitions(LowSpecNibble${mode}Tests PRIVATE PLATFORM_PC=1 PLATFORM_PC_LEGACY=1)
    else()
        target_compile_definitions(LowSpecNibble${mode}Tests PRIVATE PLATFORM_PC=1 PLATFORM_PC_LEGACY=0)
    endif()
    add_test(NAME LowSpecNibble${mode}Tests COMMAND LowSpecNibble${mode}Tests)
endforeach()
if(NOT WIN32)
    add_executable(LowSpecD3D9TextureMockTests D3D9TextureMockTests.cpp ../../src/pc/render/d3d9/PcD3D9Textures.cpp)
    target_compile_features(LowSpecD3D9TextureMockTests PRIVATE cxx_std_17)
    target_compile_definitions(LowSpecD3D9TextureMockTests PRIVATE MC_WIN32=1 PLATFORM_PC=1)
    target_include_directories(LowSpecD3D9TextureMockTests PRIVATE ../../src mock-d3d9)
    add_test(NAME LowSpecD3D9TextureMockTests COMMAND LowSpecD3D9TextureMockTests)
endif()
if(NOT WIN32)
    add_executable(LowSpecD3D9ContextMockTests D3D9ContextMockTests.cpp ../../src/pc/render/d3d9/PcD3D9Context.cpp)
    target_compile_features(LowSpecD3D9ContextMockTests PRIVATE cxx_std_17)
    target_compile_definitions(LowSpecD3D9ContextMockTests PRIVATE MC_WIN32=1 PLATFORM_PC=1)
    target_include_directories(LowSpecD3D9ContextMockTests PRIVATE ../../src mock-d3d9)
    add_test(NAME LowSpecD3D9ContextMockTests COMMAND LowSpecD3D9ContextMockTests)
endif()
add_executable(LowSpecProtoPackTests ProtoPackTests.cpp
    ../../src/net/minecraft/src/protocol/OcProtoTable.cpp
    ../../src/net/minecraft/src/protocol/ProtocolRegistry.cpp)
target_compile_features(LowSpecProtoPackTests PRIVATE cxx_std_17)
target_compile_definitions(LowSpecProtoPackTests PRIVATE PROTOCOL_STANDALONE_TEST=1)
target_include_directories(LowSpecProtoPackTests PRIVATE ../../src/net/minecraft/src ../../src)
add_test(NAME LowSpecProtoPackTests COMMAND LowSpecProtoPackTests "${CMAKE_CURRENT_SOURCE_DIR}/../../resources/proto/proto.pak")
add_executable(LowSpecCompactTerrainTests CompactTerrainTests.cpp ../../src/pc/render/PcLegacyCubeMaterialInfo.cpp)
target_compile_features(LowSpecCompactTerrainTests PRIVATE cxx_std_17)
target_compile_definitions(LowSpecCompactTerrainTests PRIVATE PLATFORM_PC=1 PLATFORM_PC_LEGACY=1)
target_include_directories(LowSpecCompactTerrainTests PRIVATE ../../src ../../src/net/minecraft/src)
add_test(NAME LowSpecCompactTerrainTests COMMAND LowSpecCompactTerrainTests)
add_executable(LowSpecTelemetryTests LowSpecTelemetryTests.cpp)
target_compile_features(LowSpecTelemetryTests PRIVATE cxx_std_17)
target_include_directories(LowSpecTelemetryTests PRIVATE ../../src)
add_test(NAME LowSpecTelemetryTests COMMAND LowSpecTelemetryTests)

add_executable(LowSpecVisibilityTests VisibilityDifferentialTests.cpp reference/VisibilityV07.cpp ../../src/pc/render/PcLegacySectionVisibility.cpp)
target_compile_features(LowSpecVisibilityTests PRIVATE cxx_std_17)
target_compile_definitions(LowSpecVisibilityTests PRIVATE PLATFORM_PC=1 PLATFORM_PC_LEGACY=1)
target_include_directories(LowSpecVisibilityTests PRIVATE ../../src)
add_test(NAME LowSpecVisibilityTests COMMAND LowSpecVisibilityTests)

add_executable(LowSpecHardwareAdviceTests HardwareAdviceTests.cpp)
target_compile_features(LowSpecHardwareAdviceTests PRIVATE cxx_std_17)
add_test(NAME LowSpecHardwareAdviceTests COMMAND LowSpecHardwareAdviceTests)

add_executable(LowSpecDistancePreferenceTests DistancePreferenceTests.cpp)
target_compile_features(LowSpecDistancePreferenceTests PRIVATE cxx_std_17)
add_test(NAME LowSpecDistancePreferenceTests COMMAND LowSpecDistancePreferenceTests)
add_executable(LowSpecRepeatCopyTests RepeatCopyTests.cpp)
target_compile_features(LowSpecRepeatCopyTests PRIVATE cxx_std_17)
target_include_directories(LowSpecRepeatCopyTests PRIVATE ../../src)
add_test(NAME LowSpecRepeatCopyTests COMMAND LowSpecRepeatCopyTests)

if(NOT WIN32)
    add_executable(LowSpecD3D9ProjectionTests D3D9ProjectionTests.cpp ../../src/pc/render/d3d9/PcD3D9Matrix.cpp)
    target_compile_features(LowSpecD3D9ProjectionTests PRIVATE cxx_std_17)
    target_compile_definitions(LowSpecD3D9ProjectionTests PRIVATE MC_WIN32=1 PLATFORM_PC=1)
    target_include_directories(LowSpecD3D9ProjectionTests PRIVATE ../../src mock-d3d9)
    add_test(NAME LowSpecD3D9ProjectionTests COMMAND LowSpecD3D9ProjectionTests)
endif()


# Exercise the actual stripped PC input translation unit without SDL or GLFW.
add_executable(LowSpecRetroInputTests RetroInputTests.cpp ../../src/platform/InputBackend_PC.cpp)
target_compile_features(LowSpecRetroInputTests PRIVATE cxx_std_17)
target_compile_definitions(LowSpecRetroInputTests PRIVATE OPTICRAFT_PC_NO_GAMEPAD=1)
target_include_directories(LowSpecRetroInputTests PRIVATE ../../src)
add_test(NAME LowSpecRetroInputTests COMMAND LowSpecRetroInputTests)


add_executable(LowSpecRetroSoundTests RetroSoundTests.cpp ../../src/platform/audio/SoundManager_PC.cpp)
target_compile_features(LowSpecRetroSoundTests PRIVATE cxx_std_17)
target_compile_definitions(LowSpecRetroSoundTests PRIVATE PC_RETRO_XP_PROBE=1 NO_SOUND=1)
target_include_directories(LowSpecRetroSoundTests PRIVATE ../../src ../../src/net/minecraft/src)
add_test(NAME LowSpecRetroSoundTests COMMAND LowSpecRetroSoundTests)

# Exercise the ANSI Win9x file facade and optional memory APIs on a host
# without Windows headers. These are behavioral mocks, not guest tests.
if(NOT WIN32)
    add_executable(LowSpecRetroWin98Tests RetroWin98Tests.cpp
        ../../src/pc/win32/java/RetroFile.cpp ../../src/java/File.cpp)
    target_compile_features(LowSpecRetroWin98Tests PRIVATE cxx_std_17)
    target_compile_definitions(LowSpecRetroWin98Tests PRIVATE OPTICRAFT_RETRO_ANSI_IO=1)
    target_include_directories(LowSpecRetroWin98Tests PRIVATE mock-retro-win ../../src)
    add_test(NAME LowSpecRetroWin98Tests COMMAND LowSpecRetroWin98Tests)
endif()

# Actual PC service implementations in the retro profile, without TLS headers
# or a Discord process. A configured application ID must not re-enable IPC.
add_executable(LowSpecRetroOptionalServicesTests RetroOptionalServicesTests.cpp
    ../../src/platform/AuthBackend_PC.cpp ../../src/pc/DiscordRichPresence.cpp)
target_compile_features(LowSpecRetroOptionalServicesTests PRIVATE cxx_std_17)
target_compile_definitions(LowSpecRetroOptionalServicesTests PRIVATE
    PC_RETRO_XP_PROBE=1 PLATFORM_MSAUTH=0 OPTICRAFT_DISCORD_CLIENT_ID="test")
target_include_directories(LowSpecRetroOptionalServicesTests PRIVATE ../../src)
add_test(NAME LowSpecRetroOptionalServicesTests COMMAND LowSpecRetroOptionalServicesTests)
set_tests_properties(LowSpecRetroOptionalServicesTests PROPERTIES
    ENVIRONMENT "OPTICRAFT_DISCORD_CLIENT_ID=test")

if(NOT WIN32)
    add_executable(LowSpecRetroNativeSmokeTests ../retro-native-smoke/RetroNativeSmokeMockTests.c)
    target_compile_features(LowSpecRetroNativeSmokeTests PRIVATE c_std_99)
    target_include_directories(LowSpecRetroNativeSmokeTests PRIVATE ../retro-native-smoke/mock-win32)
    add_test(NAME LowSpecRetroNativeSmokeTests COMMAND LowSpecRetroNativeSmokeTests)
endif()
