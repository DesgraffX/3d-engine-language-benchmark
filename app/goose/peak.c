#include <windows.h>
#include <psapi.h>

long long app_peak_bytes(void) {
    PROCESS_MEMORY_COUNTERS c;
    ZeroMemory(&c, sizeof c);
    if (!GetProcessMemoryInfo(GetCurrentProcess(), &c, sizeof c)) return 0;
    return (long long)c.PeakWorkingSetSize;
}
