cmake_minimum_required(VERSION 3.21)

project(OptiCraftHeritage
    VERSION 1.2.5
    DESCRIPTION "OptiCraft Heritage - heavily modified clean-room C++ implementation"
    LANGUAGES C CXX
)

# OptiCraft uses the classic C++17 header model. Prevent newer CMake/GCC
# versions from synthesizing libstdc++ std/std.compat modules in dependencies.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF CACHE BOOL "Disable C++ module scanning" FORCE)
set(CMAKE_CXX_MODULE_STD OFF CACHE BOOL "Use classic standard library headers" FORCE)

# Declare CPU/retro profiles before adding dependencies so subprojects inherit
# the exact architecture and optional-feature restrictions.
option(PC_LEGACY_BUILD "Enable the 32-bit low-end PC renderer/profile" OFF)
option(PC_LEGACY_PENTIUM3 "Build the Windows x86 Pentium III/SSE1 low-memory profile" OFF)
option(PC_RETRO_XP_PROBE "Experimental Windows XP x86 loader probe (no audio/gamepad)" OFF)
option(PC_RETRO_WIN98_PROBE "Experimental Windows 98 SE ANSI I/O build" OFF)

if(PC_LEGACY_BUILD AND NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "PC_LEGACY_BUILD requires a 32-bit toolchain; use a gcc32-* preset")
endif()
if(PC_LEGACY_PENTIUM3)
    if(NOT WIN32 OR NOT PC_LEGACY_BUILD OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4 OR
       NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR PC_RETRO_WIN98_PROBE)
        message(FATAL_ERROR "PC_LEGACY_PENTIUM3 requires Windows MinGW x86, PC_LEGACY_BUILD, and the SSE1 target")
    endif()
    add_compile_definitions(PC_LEGACY_PENTIUM3_BUILD=1)
    # OpenAL Soft defaults to SSE2/SSE3/SSE4 extensions on x86. Pentium III
    # supports SSE1 only; retain its SSE mixer and disable later ISA extensions.
    set(ALSOFT_CPUEXT_SSE ON CACHE BOOL "" FORCE)
    set(ALSOFT_CPUEXT_SSE2 OFF CACHE BOOL "" FORCE)
    set(ALSOFT_CPUEXT_SSE3 OFF CACHE BOOL "" FORCE)
    set(ALSOFT_CPUEXT_SSE4_1 OFF CACHE BOOL "" FORCE)
    set(ALSOFT_ENABLE_SSE2_CODEGEN OFF CACHE BOOL "" FORCE)
endif()

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/SourceSelection.cmake)

# StrictMathCompat preserves Java StrictMath/fdlibm operation ordering.
# Disable contraction for these translation units only.
file(GLOB FDLIBM_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/java/fdlibm/*.c"
)
if(MSVC)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        set_source_files_properties(
            "${CMAKE_CURRENT_SOURCE_DIR}/src/java/StrictMathCompat.cpp"
            ${FDLIBM_SOURCES}
            PROPERTIES COMPILE_OPTIONS "/fp:strict;-fno-strict-aliasing"
        )
    else()
        set_source_files_properties(
            "${CMAKE_CURRENT_SOURCE_DIR}/src/java/StrictMathCompat.cpp"
            ${FDLIBM_SOURCES}
            PROPERTIES COMPILE_OPTIONS "/fp:strict"
        )
    endif()
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    set_source_files_properties(
        "${CMAKE_CURRENT_SOURCE_DIR}/src/java/StrictMathCompat.cpp"
        ${FDLIBM_SOURCES}
        # -fno-strict-aliasing: fdlibm's __HI/__LO macros access double halves
        # through int* type-punning, which strict aliasing may miscompile.
        PROPERTIES COMPILE_OPTIONS "-ffp-contract=off;-fno-strict-aliasing"
    )
endif()

enable_testing()

function(opticraft_add_optional_test target test_source)
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${test_source}")
        message(STATUS "${target} skipped: ${test_source} is not available in this source package")
        return()
    endif()

    add_executable(${target}
        "${test_source}"
        ${ARGN}
    )
    target_compile_features(${target} PRIVATE cxx_std_17)
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    add_test(NAME ${target} COMMAND ${target})
endfunction()

opticraft_add_optional_test(IntCacheTests
    tests/IntCacheTests.cpp
    src/net/minecraft/src/IntCache.cpp
)

opticraft_add_optional_test(MathHelperFloorTests
    tests/MathHelperFloorTests.cpp
)

opticraft_add_optional_test(StructureReservationTests
    tests/StructureReservationTests.cpp
    src/net/minecraft/src/StructureBoundingBox.cpp
)

opticraft_add_optional_test(MainMenuStyleTests
    tests/MainMenuStyleTests.cpp
    src/net/minecraft/src/MainMenuStyle.cpp
)

opticraft_add_optional_test(NewMainMenuLayoutTests
    tests/NewMainMenuLayoutTests.cpp
    src/net/minecraft/src/NewMainMenuLayout.cpp
)

opticraft_add_optional_test(WorldClientEntityIdentityTests
    tests/WorldClientEntityIdentityTests.cpp
)

opticraft_add_optional_test(ProtocolTranslator189Tests
    tests/ProtocolTranslator189Tests.cpp
    src/net/minecraft/src/ProtocolTranslator189.cpp
    src/net/minecraft/src/AuthJson.cpp
    src/net/minecraft/src/protocol/PreFlatteningMappings.cpp
    src/net/minecraft/src/protocol/ProtocolRegistry.cpp
)
if(TARGET ProtocolTranslator189Tests)
    target_include_directories(ProtocolTranslator189Tests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src/net/minecraft/src"
    )
endif()

opticraft_add_optional_test(LauncherAccountsTests
    tests/LauncherAccountsTests.cpp
    src/net/minecraft/src/LauncherAccounts.cpp
    src/net/minecraft/src/AuthJson.cpp
)

opticraft_add_optional_test(MultiVersionProtocolTests
    tests/MultiVersionProtocolTests.cpp
    src/net/minecraft/src/CryptoStreamBuf.cpp
    src/net/minecraft/src/EncryptionAdapter_189.cpp
    src/net/minecraft/src/protocol/BedrockCrypto.cpp
    src/net/minecraft/src/protocol/DnsSrv.cpp
    src/net/minecraft/src/protocol/OcProtoTable.cpp
    src/net/minecraft/src/protocol/PreFlatteningMappings.cpp
    src/net/minecraft/src/protocol/ProtocolRegistry.cpp
    src/net/minecraft/src/protocol/RakNetClient.cpp
    src/java/JavaNetwork.cpp
    src/java/System.cpp
)
if(TARGET MultiVersionProtocolTests)
    target_include_directories(MultiVersionProtocolTests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/net/minecraft/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/external/mbedtls/include"
    )
    target_compile_definitions(MultiVersionProtocolTests PRIVATE
        PROTOCOL_STANDALONE_TEST=1
        OPTICRAFT_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
    )
    target_link_libraries(MultiVersionProtocolTests PRIVATE mbedcrypto)
    if(WIN32)
        target_link_libraries(MultiVersionProtocolTests PRIVATE ws2_32)
    endif()
endif()

opticraft_add_optional_test(JavaHashSetTests
    tests/JavaHashSetTests.cpp
    src/net/minecraft/src/ChunkCoordIntPair.cpp
)
if(TARGET JavaHashSetTests AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(JavaHashSetTests PRIVATE -std=c++17)
endif()

opticraft_add_optional_test(LocalStatsFormatTests
    tests/LocalStatsFormatTests.cpp
    src/net/minecraft/src/LocalStatsFormat.cpp
)

opticraft_add_optional_test(PcLegacyBlockCollisionMathTests
    tests/PcLegacyBlockCollisionMathTests.cpp
)

opticraft_add_optional_test(EndDragonSpawnPolicyTests
    tests/EndDragonSpawnPolicyTests.cpp
)

# Keep third-party projects small: OptiCraft only needs their static libraries.
set(ZLIB_BUILD_EXAMPLES OFF CACHE BOOL "Build zlib examples" FORCE)

add_subdirectory(external/glad EXCLUDE_FROM_ALL)
add_subdirectory(external/zlib EXCLUDE_FROM_ALL)

# Experimental NT 5.1 probe: do not mistake a PE header or successful
# compilation for compatibility. This removes two large optional dependencies
# while retaining the normal PC renderer, window/input and game logic. Optional online
# integrations are also excluded from the retro probe below.
if(PC_RETRO_WIN98_PROBE AND NOT PC_RETRO_XP_PROBE)
    message(FATAL_ERROR "Win98 probe requires the stripped PC_RETRO_XP_PROBE profile")
endif()
if(PC_RETRO_XP_PROBE)
    if(NOT WIN32 OR NOT PC_LEGACY_BUILD OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4 OR
       NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        message(FATAL_ERROR "PC_RETRO_XP_PROBE requires Windows MinGW x86 and PC_LEGACY_BUILD")
    endif()
    message(WARNING "Retro probe only: audio/gamepad/MS login/Discord compiled out; guest execution is NOT certified")
endif()

if(NOT PC_RETRO_XP_PROBE AND NOT PC_LEGACY_PENTIUM3)
# SDL3 (external/SDL3 submodule, zlib license): gamepad input ONLY -- etapa 3
# of the 2026-10 SDL->GLFW/OpenAL/SDL3 migration. Window, GL context and
# keyboard/mouse stay on GLFW, audio stays on OpenAL, and desktop sockets
# are native (Winsock/BSD, like the console backends) -- no SDL_net of any
# generation remains. InputBackend_PC is the only translation unit that
# touches SDL3, and it initialises SDL_INIT_GAMEPAD alone. Static build, no
# tests/examples/install rules.
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
# SDL3 is gamepad-input only here (SDL_INIT_GAMEPAD); it never opens a
# Wayland display, so disable its Wayland backend. Keeps SDL3 from emitting
# the same wp_fractional_scale_manager_v1_interface symbols GLFW already
# provides, which otherwise collide at static link time.
set(SDL_WAYLAND OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory(external/SDL3 EXCLUDE_FROM_ALL)
endif()

# GLFW (external/glfw submodule, zlib license): window + GL context +
# keyboard/mouse for the desktop target -- etapa 1 of the 2026-10
# SDL->GLFW/OpenAL/SDL3 migration. No SDL_net of any generation remains
# (desktop sockets are native, like the console backends); audio left SDL
# in etapa 2 (OpenAL-soft below). The minimum GL profile stays 1.3, as it
# has effectively been all along.
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
add_subdirectory(external/glfw EXCLUDE_FROM_ALL)

if(NOT PC_RETRO_XP_PROBE)
# OpenAL-soft (external/openal-soft submodule, LGPL-2.0-or-later): the desktop
# audio output -- etapa 2 of the 2026-10 SDL->GLFW/OpenAL/SDL3 migration.
# SoundManager_PC keeps its own software mixer (same buses/attenuation math
# as the console backends) and pushes the mixed stream through one flat
# OpenAL source, so no AL 3D positioning is involved. Static build, no
# utils/examples/tests/install rules; ALSOFT_UPDATE_BUILD_VERSION stays off
# so the build never shells out to git. The SDL2/SDL3 backends are already
# OFF in openal-soft's own defaults, keeping the old audio device out of
# the new output path.
# NOTE: LIBTYPE is a plain (non-cache) variable on purpose so it does not
# leak into the cache for any other subproject.
set(LIBTYPE STATIC)
set(ALSOFT_UTILS OFF CACHE BOOL "" FORCE)
set(ALSOFT_EXAMPLES OFF CACHE BOOL "" FORCE)
set(ALSOFT_TESTS OFF CACHE BOOL "" FORCE)
set(ALSOFT_INSTALL OFF CACHE BOOL "" FORCE)
set(ALSOFT_INSTALL_CONFIG OFF CACHE BOOL "" FORCE)
set(ALSOFT_INSTALL_HRTF_DATA OFF CACHE BOOL "" FORCE)
set(ALSOFT_INSTALL_AMBDEC_PRESETS OFF CACHE BOOL "" FORCE)
set(ALSOFT_INSTALL_EXAMPLES OFF CACHE BOOL "" FORCE)
set(ALSOFT_INSTALL_UTILS OFF CACHE BOOL "" FORCE)
set(ALSOFT_UPDATE_BUILD_VERSION OFF CACHE BOOL "" FORCE)
# No C++20 modules: GCC's module mapper conflicts with the x86 intrinsics
# headers (conflicting language linkage on _mm_*), breaking the build with
# recent MinGW. The classic-header path is fully supported upstream.
set(ALSOFT_ENABLE_MODULES OFF CACHE BOOL "" FORCE)
add_subdirectory(external/openal-soft EXCLUDE_FROM_ALL)
# Xcode 26 (clang) activa -Werror=function-effects y OpenAL Soft 1.25.2
# todavía no envuelve las lambdas de coreaudio.cpp en
# "#pragma clang diagnostic ignored \"-Wfunction-effects\"". Sin esto el
# backend de CoreAudio falla con:
#   error: attribute 'nonblocking' should not be added via type conversion
# Solo se relaja este warning para el target OpenAL; el resto del proyecto
# conserva la política estricta.
if(TARGET OpenAL AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(OpenAL PRIVATE -Wno-error=function-effects)
    # clang-cl against MSVC STL: [[clang::nonblocking]] on member pointers breaks std::_Is_memfunptr
    if(WIN32 AND MSVC)
        target_compile_options(OpenAL PRIVATE
            $<$<COMPILE_LANGUAGE:CXX>:-Wno-builtin-macro-redefined>
            "$<$<COMPILE_LANGUAGE:CXX>:-D__has_cpp_attribute(x)=0>"
        )
    endif()
endif()

endif() # not PC_RETRO_XP_PROBE

# --- Microsoft account login ------------------------------------------------
# The flow itself is common code (src/net/minecraft/src/MicrosoftAuthFlow.cpp
# through the PlatformAuth family, see cmake/SourceSelection.cmake); this
# block wires the normal desktop transport: Mbed TLS
# (external/mbedtls, Apache-2.0, pinned submodule -- see .gitmodules) plus
# the Mozilla CA bundle (resources/cacert.pem, MPL-2.0) compiled in through
# the template below. The client id stays a build input because Microsoft
# does not register new third-party applications for the Minecraft scopes
# any more -- new Azure registrations answer 403 Invalid app registration at
# Minecraft Services, so the default is PrismLauncher's public client id
# (GPL-3.0, from their CMakeLists.txt). By building with this default you
# accept the Microsoft Identity Platform Terms of Use, the same condition
# Prism ships its key under; pass -DOPTICRAFT_MSA_CLIENT_ID=<id> for your
# own allowlisted id, or an empty string to leave the login UI hidden (the
# transport still compiles in).
set(OPTICRAFT_MSA_CLIENT_ID "c36a9fb6-4f2a-41ff-90bd-ae7cc92031eb" CACHE STRING "Microsoft identity platform client id for the login flow (empty = login unavailable)")

# --- Discord Rich Presence ---------------------------------------------------
# PC-only optional feature (src/pc/DiscordRichPresence.*). Empty by default, so
# the build is a harmless no-op until an id is supplied: the in-game "Discord
# Rich Presence" toggle still appears, but enabling it logs a warning and does
# nothing. Register an application at https://discord.com/developers/applications,
# upload resources/discord/dirt.png under the Rich Presence asset key "dirt",
# then configure with -DOPTICRAFT_DISCORD_CLIENT_ID=<id> (or set the same
# environment variable at runtime).
set(OPTICRAFT_DISCORD_CLIENT_ID "" CACHE STRING "Discord application (client) id for Rich Presence (empty = feature unavailable)")
if(NOT PC_RETRO_XP_PROBE)
set(ENABLE_PROGRAMS OFF CACHE BOOL "" FORCE)
set(ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(USE_STATIC_MBEDTLS_LIBRARY ON CACHE BOOL "" FORCE)
set(USE_SHARED_MBEDTLS_LIBRARY OFF CACHE BOOL "" FORCE)
set(MBEDTLS_FATAL_WARNINGS OFF CACHE BOOL "" FORCE)
add_subdirectory(external/mbedtls EXCLUDE_FROM_ALL)

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/resources/cacert.pem" OPTICRAFT_CA_PEM)
set(OPTICRAFT_CA_BUNDLE_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/resources/PcCaBundle.cpp.in"
               "${OPTICRAFT_CA_BUNDLE_DIR}/PcCaBundle.cpp" @ONLY)
endif() # normal PC TLS transport

find_package(OpenGL REQUIRED)
find_package(Threads REQUIRED)

# Build the desktop target from shared game code and the PC backend.
opticraft_collect_platform_sources(OPTICRAFT_COMMON_SOURCES pc)
set(OPTICRAFT_MINIZIP_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/external/zlib/contrib/minizip/ioapi.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/external/zlib/contrib/minizip/unzip.c"
)
file(GLOB_RECURSE OPTICRAFT_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.hpp"
)

if(WIN32)
    opticraft_exclude_sources(OPTICRAFT_COMMON_SOURCES "/pc/linux/")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    opticraft_exclude_sources(OPTICRAFT_COMMON_SOURCES "/pc/win32/")
else()
    message(FATAL_ERROR "OptiCraft supports Windows and Linux desktop builds only")
endif()

# Each public platform facade has exactly one implementation in this target.
opticraft_select_platform_backends(OPTICRAFT_COMMON_SOURCES PC PC PC)
# PS2-only GUI source; it is not part of the Windows/Linux desktop target.
opticraft_exclude_sources(OPTICRAFT_COMMON_SOURCES "/client/GuiSplitScreenWarning\\.cpp$")
if(PC_RETRO_XP_PROBE)
    # No music worker, thread or large ring buffer in the silent probe.
    list(FILTER OPTICRAFT_COMMON_SOURCES EXCLUDE REGEX "PcMusicStream[.]cpp$")
endif()

# Unified diagnostic verbosity for the desktop target. The desktop target left it undefined, so platform/Log.h fell back to 0
# and every MC_LOG_* call compiled to nothing -- including the HeapValidate
# checkpoints in Minecraft.cpp, which then reported through a macro that no
# longer existed. Level 2 is needed for the MC_LOG_DEBUG lines around the
# deferred GUI/World destruction.
set(MC_LOG_LEVEL "0" CACHE STRING "Unified diagnostic verbosity: 0=off, 1=info, 2=debug, 3=trace")
set_property(CACHE MC_LOG_LEVEL PROPERTY STRINGS 0 1 2 3)

# Dedicated low-end desktop profile. Legacy and Pentium III are CPU/resource
# policies; neither imposes a hard process-wide RAM limit.
add_executable(OptiCraft
    ${OPTICRAFT_COMMON_SOURCES}
    ${OPTICRAFT_MINIZIP_SOURCES}
    ${OPTICRAFT_HEADERS}
)

target_compile_features(OptiCraft PRIVATE cxx_std_17)
set_target_properties(OptiCraft PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
    # A game, not a console tool: link the Windows GUI subsystem so no
    # console window opens next to the game window. Logs still go to the
    # log file, and the crash handler shows its own dialog.
    # MinGW keeps plain main() under -mwindows; MSVC needs its entry
    # redirected the same way (entry_point option below).
    WIN32_EXECUTABLE TRUE
)

# A level, not a boolean, so it is passed through as-is rather than through
# $<BOOL:>, which would collapse 2 to 1.
target_compile_definitions(OptiCraft PRIVATE MC_LOG_LEVEL=${MC_LOG_LEVEL})
# glad is the desktop GL loader: GLFW must never pull the system GL headers
# itself, or glad errors out ("OpenGL header already included") in every TU
# that reaches glfw3.h before glad.h (e.g. via lwjgl/GLContext.h). Canonical
# fix per GLFW docs; GL users include glad directly.
target_compile_definitions(OptiCraft PRIVATE GLFW_INCLUDE_NONE)
if(PC_LEGACY_BUILD)
    target_compile_definitions(OptiCraft PRIVATE PC_LEGACY_BUILD=1)
endif()
if(PC_LEGACY_PENTIUM3)
    # SDL3 is optional gamepad input. The P3 target retains keyboard/mouse
    # input and avoids this extra dependency on the smallest supported PC.
    target_compile_definitions(OptiCraft PRIVATE OPTICRAFT_PC_NO_GAMEPAD=1)
endif()

# Link-Time Optimization for Release. The port is built from hundreds of tiny
# cross-translation-unit accessors (getBlockId, getSavedLightValue, Chunk /
# NibbleArray getters) called millions of times per frame in the hot loops;
# without LTO the compiler cannot inline them across .cpp boundaries.
#
# OFF by default: MinGW's bundled ld can fail the final link with
# "plugin needed to handle lto object" because it isn't invoked with GCC's LTO
# linker plugin. The bulk of the codegen win already comes from -O2/-O3 (per-TU
# inlining); LTO only adds the cross-TU part. Turn this on (and make sure the
# toolchain uses gcc-ar / gcc-ranlib and -fuse-linker-plugin) to chase the rest.
option(OPTICRAFT_ENABLE_LTO "Enable Link-Time Optimization for Release builds" OFF)
if(OPTICRAFT_ENABLE_LTO)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT ipo_supported OUTPUT ipo_error LANGUAGES CXX)
    if(ipo_supported)
        set_target_properties(OptiCraft PROPERTIES INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
    else()
        message(WARNING "IPO/LTO requested but not supported by this toolchain, skipping: ${ipo_error}")
    endif()
endif()

target_include_directories(OptiCraft PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/net/minecraft/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/external/stb"
    "${CMAKE_CURRENT_SOURCE_DIR}/external/zlib/contrib/minizip"
)

if(PC_RETRO_XP_PROBE)
    set(OPTICRAFT_PC_MEDIA_LIBS "")
else()
    set(OPTICRAFT_PC_MEDIA_LIBS OpenAL::OpenAL)
    if(NOT PC_LEGACY_PENTIUM3)
        list(APPEND OPTICRAFT_PC_MEDIA_LIBS SDL3::SDL3)
    endif()
endif()

target_link_libraries(OptiCraft PRIVATE
    glad
    glfw
    ${OPTICRAFT_PC_MEDIA_LIBS}
    zlibstatic
    OpenGL::GL
    Threads::Threads
)

if(PC_RETRO_XP_PROBE)
    target_compile_definitions(OptiCraft PRIVATE
        PC_RETRO_XP_PROBE=1 OPTICRAFT_PC_NO_GAMEPAD=1 NO_SOUND=1 PSAPI_VERSION=1)
    # Header only; the linked imports and real guest execution still must pass.
    if(PC_RETRO_WIN98_PROBE)
        target_compile_definitions(OptiCraft PRIVATE OPTICRAFT_RETRO_ANSI_IO=1
            WINVER=0x0410 _WIN32_WINDOWS=0x0410 _WIN32_WINNT=0x0400)
        target_link_options(OptiCraft PRIVATE
            -Wl,--major-subsystem-version,4,--minor-subsystem-version,0)
    else()
        target_compile_definitions(OptiCraft PRIVATE WINVER=0x0501 _WIN32_WINNT=0x0501)
        target_link_options(OptiCraft PRIVATE
            -Wl,--major-subsystem-version,5,--minor-subsystem-version,1)
    endif()
endif()

# Microsoft login: attach the vendored TLS transport to the desktop target.
# mbedcrypto/mbedx509/mbedtls are the in-tree static libraries from
# external/mbedtls; ws2_32 is linked unconditionally on Windows already
# (native game sockets are Winsock directly), so this only adds the TLS
# libraries themselves, in every build.
if(NOT PC_RETRO_XP_PROBE)
target_sources(OptiCraft PRIVATE "${OPTICRAFT_CA_BUNDLE_DIR}/PcCaBundle.cpp")
target_compile_definitions(OptiCraft PRIVATE
    PLATFORM_MSAUTH=1
    OPTICRAFT_MSA_CLIENT_ID="${OPTICRAFT_MSA_CLIENT_ID}"
    OPTICRAFT_DISCORD_CLIENT_ID="${OPTICRAFT_DISCORD_CLIENT_ID}"
)
target_link_libraries(OptiCraft PRIVATE mbedtls mbedx509 mbedcrypto)
else()
    # Keep the native multiplayer transport; remove optional web-account
    # authentication and Discord IPC only from the isolated retro builds.
    target_compile_definitions(OptiCraft PRIVATE
        PLATFORM_MSAUTH=0 OPTICRAFT_MSA_CLIENT_ID=""
        OPTICRAFT_DISCORD_CLIENT_ID="")
endif()

if(WIN32)
    target_compile_definitions(OptiCraft PRIVATE
        MC_WIN32
        NOMINMAX
        WIN32_LEAN_AND_MEAN
    )
    if(PC_RETRO_XP_PROBE)
        target_link_libraries(OptiCraft PRIVATE shell32 ws2_32)
    else()
        target_link_libraries(OptiCraft PRIVATE shell32 psapi d3d9 ws2_32)
    endif()

    if(MSVC)
        target_compile_options(OptiCraft PRIVATE /MP /bigobj /utf-8)
        # WIN32_EXECUTABLE above makes CMake pass /SUBSYSTEM:WINDOWS, whose
        # default entry (WinMainCRTStartup) does not exist here: the game
        # keeps plain main() on every compiler, so redirect it explicitly.
        target_link_options(OptiCraft PRIVATE /ENTRY:mainCRTStartup)
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_compile_options(OptiCraft PRIVATE
            -Wa,-mbig-obj
            $<$<CONFIG:Release>:-Os>
            $<$<NOT:$<CONFIG:Release>>:-g>
        )
        if(PC_LEGACY_BUILD)
            # Win98 probe is i686/x87. The Pentium III target is SSE1-only.
            if(PC_RETRO_WIN98_PROBE)
                target_compile_options(OptiCraft PRIVATE -march=i686 -mtune=pentium3 -mno-sse -mno-sse2 -mfpmath=387)
            elseif(PC_LEGACY_PENTIUM3)
                target_compile_options(OptiCraft PRIVATE -march=pentium3 -mtune=pentium3 -msse -mno-sse2 -mfpmath=sse)
            else()
                target_compile_options(OptiCraft PRIVATE -mtune=bonnell)
            endif()
            target_compile_options(OptiCraft PRIVATE
                $<$<CONFIG:Release>:-O2>
                $<$<CONFIG:Release>:-fomit-frame-pointer>
                $<$<NOT:$<CONFIG:Release>>:-fno-omit-frame-pointer>
                -fno-math-errno
                -fno-trapping-math
            )
        else()
            target_compile_options(OptiCraft PRIVATE
                -fno-omit-frame-pointer
            )
        endif()
        target_link_options(OptiCraft PRIVATE
            -static
            -fno-ident
            -fno-asynchronous-unwind-tables
            -fvisibility=hidden
            $<$<CONFIG:Release>:-s>
        )
    endif()
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_compile_definitions(OptiCraft PRIVATE MC_LINUX)
endif()

# Put every configuration in a predictable folder instead of beside CMake's
# generated files. Explicit per-config properties avoid an extra Debug/Debug.
foreach(config Debug Release RelWithDebInfo MinSizeRel)
    string(TOUPPER "${config}" config_upper)
    set_target_properties(OptiCraft PROPERTIES
        "RUNTIME_OUTPUT_DIRECTORY_${config_upper}"
        "${CMAKE_CURRENT_SOURCE_DIR}/bin/${config}"
    )
endforeach()

if(PC_RETRO_WIN98_PROBE)
    set_target_properties(OptiCraft PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_RELEASE
        "${CMAKE_CURRENT_SOURCE_DIR}/bin/gcc32-retro-win98-probe"
    )
elseif(PC_RETRO_XP_PROBE)
    set_target_properties(OptiCraft PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_RELEASE
        "${CMAKE_CURRENT_SOURCE_DIR}/bin/gcc32-retro-xp-probe"
    )
elseif(PC_LEGACY_PENTIUM3)
    set_target_properties(OptiCraft PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_RELEASE
        "${CMAKE_CURRENT_SOURCE_DIR}/bin/gcc32-pentium3-release"
    )
elseif(PC_LEGACY_BUILD)
    set_target_properties(OptiCraft PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_RELEASE
        "${CMAKE_CURRENT_SOURCE_DIR}/bin/gcc32-legacy-release"
    )
endif()

# Portable low-spec engine tests.
add_subdirectory(tests/low-spec)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/resources/proto/proto.pak")
    add_custom_command(TARGET OptiCraft POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/resources/proto/proto.pak"
            "$<TARGET_FILE_DIR:OptiCraft>/proto.pak"
        COMMENT "Staging proto.pak beside OptiCraft executable"
        VERBATIM
    )
endif()

if(CMAKE_CONFIGURATION_TYPES)
    set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT OptiCraft)
endif()

source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/src" PREFIX "Source Files"
    FILES ${OPTICRAFT_COMMON_SOURCES} ${OPTICRAFT_HEADERS}
)
source_group("Third Party\\minizip" FILES ${OPTICRAFT_MINIZIP_SOURCES})
