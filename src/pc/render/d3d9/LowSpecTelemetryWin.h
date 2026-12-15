#pragma once
// Only included in the Windows display implementation. Disabled unless explicitly requested.
#include "pc/render/d3d9/LowSpecTelemetry.h"
#include "pc/render/d3d9/PcD3D9LowSpecPolicy.h"
#include "net/minecraft/src/GameResources.h"
#include <windows.h>
#if defined(PC_RETRO_XP_PROBE)
#include "pc/win32/RetroMemoryWin.h"
#else
#include <psapi.h>
#endif
#include <chrono>
#if defined(OPTICRAFT_RETRO_ANSI_IO)
#include "pc/win32/RetroAnsiIo.h"
#else
#include <filesystem>
#endif
#include <fstream>
#include <cstdlib>
#include <cstring>

namespace lowSpecPerf {
class Recorder {
    using Clock=std::chrono::steady_clock;
    FrameClock clock;
    std::ofstream output;
    std::int64_t lastSample=-1;
    bool enabled=false;
    int profile=-1;
    bool nativeGui=false, greedy=false;
    static bool flag(const char* name) {
        const char* s=std::getenv(name);return s && std::strcmp(s,"1")==0;
    }
public:
    Recorder() {
        if (!flag("OPTICRAFT_LOW_SPEC_CAPTURE")) return;
        try {
#if defined(OPTICRAFT_RETRO_ANSI_IO)
            const auto path=retroAnsi::join(GameResources::getExeDir(),"low-spec-perf.csv");
            if(!retroAnsi::validPath(path)) return;
            output.open(path,std::ios::trunc);
#else
            output.open(std::filesystem::path(GameResources::getExeDir())/"low-spec-perf.csv",std::ios::trunc);
#endif
            if (!output) return;
            profile=d3d9low::activeProfile(); nativeGui=flag("OPTICRAFT_D3D9_NATIVE_GUI"); greedy=flag("OPTICRAFT_D3D9_GREEDY");
            output << "elapsed_us,interval_us,present_ok,working_set_bytes,private_bytes,backbuffer_width,backbuffer_height,profile,native_gui_requested,greedy_requested\n";
            enabled=true;
        } catch (...) { enabled=false; }
    }
    void frame(bool ok,int w,int h) {
        if (!enabled) return;
        auto now=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now().time_since_epoch()).count();
        std::int64_t elapsed=0,interval=0;
        if (!clock.observe(now,elapsed,interval)) return;
        if (elapsed>captureLimitUs) {output.close();enabled=false;return;}
        // -1 means unsampled/unavailable; zero must never impersonate a memory measurement.
        std::int64_t ws=-1,priv=-1;
        const bool sample=sampleDue(elapsed,lastSample);
        if (sample) {
#if defined(PC_RETRO_XP_PROBE)
            const auto memory=retroWinMemory::process();
            ws=memory.workingSet; priv=memory.privateBytes;
#else
            PROCESS_MEMORY_COUNTERS_EX counters{}; counters.cb=sizeof(counters);
            if (GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters),sizeof(counters))) {
                ws=static_cast<std::int64_t>(counters.WorkingSetSize);
                priv=static_cast<std::int64_t>(counters.PrivateUsage);
            }
#endif
            lastSample=elapsed;
        }
        output << elapsed << ',' << interval << ',' << (ok?1:0) << ',' << ws << ',' << priv << ',' << w << ',' << h << ',' << profile << ',' << nativeGui << ',' << greedy << '\n';
        if (sample) output.flush();
        if (!output) enabled=false;
    }
};
inline void record(bool ok,int w,int h) { static Recorder recorder; recorder.frame(ok,w,h); }
}
