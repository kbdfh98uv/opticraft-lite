#pragma once
// Optional telemetry on old Windows. The game must still load if PSAPI or
// GlobalMemoryStatusEx are absent. Only load PSAPI from the system directory.
#include <windows.h>
#include <cstdint>
#include <string>

namespace retroWinMemory {
// Locally declared ABI layouts avoid requiring Vista-era headers when
// compiling with older Windows SDKs.
struct MemoryStatus64 {
    DWORD length, load;
    std::uint64_t totalPhys, availPhys, totalPage, availPage, totalVirtual, availVirtual, availExtendedVirtual;
};
struct ProcessCounters {
    DWORD cb, pageFaultCount;
    SIZE_T peakWorkingSet, workingSet, quotaPeakPaged, quotaPaged,
        quotaPeakNonPaged, quotaNonPaged, pagefileUsage, peakPagefileUsage, privateUsage;
};
using StatusExFn=BOOL (WINAPI*)(MemoryStatus64*);
using ProcessInfoFn=BOOL (WINAPI*)(HANDLE,ProcessCounters*,DWORD);
struct Sample { std::int64_t workingSet=-1, privateBytes=-1; };
inline std::uint64_t totalPhysicalWith(StatusExFn query) {
    MemoryStatus64 ex{};ex.length=sizeof(ex);
    if(query && query(&ex) && ex.totalPhys) return ex.totalPhys;
    MEMORYSTATUS legacy{};legacy.dwLength=sizeof(legacy);
    GlobalMemoryStatus(&legacy);
    return legacy.dwTotalPhys;
}
inline std::uint64_t totalPhysical() {
    const auto kernel=GetModuleHandleA("kernel32.dll");
    static const auto query=kernel?reinterpret_cast<StatusExFn>(GetProcAddress(kernel,"GlobalMemoryStatusEx")):nullptr;
    return totalPhysicalWith(query);
}
inline Sample processWith(ProcessInfoFn query) {
    if(!query) return {};
    ProcessCounters pc{};pc.cb=sizeof(pc);
    if(query(GetCurrentProcess(),&pc,pc.cb))
        return {static_cast<std::int64_t>(pc.workingSet),static_cast<std::int64_t>(pc.privateUsage)};
    // Older implementation may accept only the original smaller structure.
    pc={};pc.cb=sizeof(pc)-sizeof(pc.privateUsage);
    if(query(GetCurrentProcess(),&pc,pc.cb)) return {static_cast<std::int64_t>(pc.workingSet),-1};
    return {};
}
template<class Function>
inline Function loadSystemFunction(const char* dll,const char* symbol) {
    char system[MAX_PATH]{};
    const UINT n=GetSystemDirectoryA(system,MAX_PATH);
    if(!n || n>=MAX_PATH) return nullptr;
    std::string path(system,n);
    if(path.back()!='\\') path+='\\';
    path+=dll;
    if(path.size()>=MAX_PATH) return nullptr;
    // A successful module is deliberately retained for the lifetime of the
    // process; this prevents dangling cached function pointers.
    HMODULE module=LoadLibraryA(path.c_str());
    if(!module) return nullptr;
    auto proc=reinterpret_cast<Function>(GetProcAddress(module,symbol));
    if(!proc) FreeLibrary(module);
    return proc;
}
inline Sample process() {
    static const auto fn=loadSystemFunction<ProcessInfoFn>("psapi.dll","GetProcessMemoryInfo");
    return processWith(fn);
}
}
