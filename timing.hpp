#pragma once
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <vector>

inline double milliseconds() {
    static const double toMs = [] {
        LARGE_INTEGER frequency;
        QueryPerformanceFrequency(&frequency);
        return 1000. / frequency.QuadPart;
    }();
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    return counter.QuadPart * toMs;
}

inline double refreshRate(HMONITOR monitor) {
    MONITORINFOEXW info{};
    info.cbSize = sizeof(info);
    if (!GetMonitorInfoW(monitor, &info)) return 60.;
    UINT paths{}, modes{};
    if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &paths, &modes) == ERROR_SUCCESS) {
        std::vector<DISPLAYCONFIG_PATH_INFO> routes(paths);
        std::vector<DISPLAYCONFIG_MODE_INFO> details(modes);
        if (QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &paths, routes.data(), &modes,
                               details.data(), nullptr) == ERROR_SUCCESS) {
            for (UINT i = 0; i < paths; ++i) {
                auto& path = routes[i];
                DISPLAYCONFIG_SOURCE_DEVICE_NAME source{};
                source.header = {DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME, sizeof(source),
                                 path.sourceInfo.adapterId, path.sourceInfo.id};
                auto rate = path.targetInfo.refreshRate;
                if (DisplayConfigGetDeviceInfo(&source.header) == ERROR_SUCCESS &&
                    !lstrcmpiW(source.viewGdiDeviceName, info.szDevice) && rate.Denominator &&
                    rate.Numerator > rate.Denominator) return double(rate.Numerator) / rate.Denominator;
            }
        }
    }
    DEVMODEW mode{};
    mode.dmSize = sizeof(mode);
    if (EnumDisplaySettingsW(info.szDevice, ENUM_CURRENT_SETTINGS, &mode) &&
        mode.dmDisplayFrequency > 1) return mode.dmDisplayFrequency;
    return 60.;
}

class FrameClock {
    HANDLE timer{};
    double deadline{}, period = 1000./60.;
public:
    FrameClock() {
        timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                                       TIMER_MODIFY_STATE | SYNCHRONIZE);
        if (!timer) timer = CreateWaitableTimerW(nullptr, FALSE, nullptr);
    }
    ~FrameClock() { if (timer) CloseHandle(timer); }
    HANDLE handle() const { return timer; }
    bool armed() const { return deadline != 0; }
    void setRate(double hz) { period = 1000./std::clamp(hz, 1., 1000.); }
    void stop() {
        if (armed()) CancelWaitableTimer(timer);
        deadline = 0;
    }
    bool next() {
        double now = milliseconds();
        if (!armed()) deadline = now;
        // Preserve phase across short wakes. Skip missed slots without a burst.
        deadline += period;
        if (deadline <= now)
            deadline += (std::floor((now-deadline)/period)+1)*period;
        LARGE_INTEGER due;
        due.QuadPart = -std::max<LONGLONG>(1, std::llround((deadline-now)*10000.));
        return SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE) != FALSE;
    }
};
