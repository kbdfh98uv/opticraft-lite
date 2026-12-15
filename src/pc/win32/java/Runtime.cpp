#include "java/Runtime.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#if defined(__MINGW32__) || defined(__MINGW64__)
#include <windows.h>
#if !defined(PC_RETRO_XP_PROBE)
#include <psapi.h>
#endif
#elif defined(_WIN32) || defined(_WIN64)
#include <Windows.h>
#if !defined(PC_RETRO_XP_PROBE)
#include <Psapi.h>
#endif
#endif

#if defined(PC_RETRO_XP_PROBE)
#include "pc/win32/RetroMemoryWin.h"
#endif

Runtime Runtime::instance;

Runtime &Runtime::getRuntime()
{
	return instance;
}

long_t Runtime::maxMemory()
{
#if defined(PC_RETRO_XP_PROBE)
    auto total=retroWinMemory::totalPhysical();
    return total?static_cast<long_t>(total):1;
#else
	// Get amount of system memory available
	MEMORYSTATUSEX statex;
	statex.dwLength = sizeof(statex);
	if (!GlobalMemoryStatusEx(&statex))
		return 1;
	return statex.ullTotalPhys;
#endif
}

long_t Runtime::totalMemory()
{
#if defined(PC_RETRO_XP_PROBE)
    const auto sample=retroWinMemory::process();
    return sample.privateBytes>=0?sample.privateBytes:0;
#else
	// Show the memory the process is using right now, not PeakWorkingSetSize.
	// PeakWorkingSetSize is the maximum value reached by the process and by
	// definition it never goes down, which made the debug overlay look stuck.
	PROCESS_MEMORY_COUNTERS_EX pmc{};
	if (!GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&pmc), sizeof(pmc)))
		return 0;

	// PrivateUsage is closer to "memory owned by this process" than WorkingSetSize.
	// It also avoids reporting memory shared with system DLLs as if it was game RAM.
	return static_cast<long_t>(pmc.PrivateUsage);
#endif
}

long_t Runtime::freeMemory()
{
	// Java's Runtime.freeMemory() reports free bytes inside the Java heap.
	// This C++ port does not have a managed heap, so returning a fake value based
	// on the peak working set produced negative/misleading numbers. The overlay
	// will therefore show Used == Allocated for native memory.
	return 0;
}
