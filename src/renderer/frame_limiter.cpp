#include "renderer/frame_limiter.h"

#include <windows.h>

#include <algorithm>
#include <atomic>

#include "core/log.h"

#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif

namespace kc::frame_limiter {

namespace {
std::atomic<int> g_fps{0};
std::atomic<float> g_rendered{0};
HANDLE g_timer;
LARGE_INTEGER g_freq;
LONGLONG g_last;  // QPC time the previous frame was released
}  // namespace

void configure(int fps) {
    fps = std::clamp(fps, 0, 1000);
    if (g_fps.exchange(fps) != fps)
        logf(fps ? "frame_limiter: limit %d FPS on screen" : "frame_limiter: off", fps);
}

int fps() { return g_fps.load(); }
float rendered_limit() { return g_rendered.load(); }

void wait(unsigned fg_factor) {
    const int fps = g_fps.load();
    if (fps <= 0) {
        g_rendered = 0;
        g_last = 0;
        return;
    }
    if (!g_freq.QuadPart) {
        QueryPerformanceFrequency(&g_freq);
        g_timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
        if (!g_timer)
            g_timer = CreateWaitableTimerExW(nullptr, nullptr, 0, TIMER_ALL_ACCESS);
        logf("frame_limiter: %s timer", g_timer ? "high-resolution waitable" : "no waitable");
    }
    // One control: the limit is what reaches the screen. Frame generation off: rendered frames; on: presented frames,
    // so rendering is limited to limit / the multiplier DLSS-G is running (follows multiplier changes and dynamic FG).
    const unsigned factor = std::max(fg_factor, 1u);
    const double rendered = double(fps) / factor;
    g_rendered = float(rendered);
    const LONGLONG interval = LONGLONG(double(g_freq.QuadPart) / rendered);
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (!g_last || now.QuadPart - g_last > interval * 4) {  // first frame or after a long stall: start fresh
        g_last = now.QuadPart;
        return;
    }
    const LONGLONG deadline = g_last + interval;
    const LONGLONG spin = g_freq.QuadPart * 3 / 10000;  // last 0.3 ms
    if (g_timer && deadline - now.QuadPart > spin) {
        // Relative due time in 100 ns units.
        LARGE_INTEGER due;
        due.QuadPart = -((deadline - now.QuadPart - spin) * 10000000LL / g_freq.QuadPart);
        if (SetWaitableTimerEx(g_timer, &due, 0, nullptr, nullptr, nullptr, 0))
            WaitForSingleObject(g_timer, 100);
    }
    do {
        YieldProcessor();
        QueryPerformanceCounter(&now);
    } while (now.QuadPart < deadline);
    // On time: keep the exact cadence; late: start from now (no catching up).
    g_last = now.QuadPart - deadline < interval ? deadline : now.QuadPart;
}

}  // namespace kc::frame_limiter
