// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 DosukaSOL and the PushFPS contributors. Part of PushFPS, a modified version of Veyra.
// The live capture timings forget a start-up transient: 10 s of 40 ms pairs, then 30 s at 25 ms.
// Without a time limit (the window before this change: 1200 samples) the p95 still says 40 ms.
#include "veyra/engine/PushLiveTiming.h"
#include "veyra/engine/TimingWindow.h"

#include <cmath>
#include <cstdio>

using veyra::engine::TimingWindow;
static int failures = 0;
static void check(bool ok, const char* what) {
    if (!ok) { ++failures; std::printf("FAIL: %s\n", what); }
}

int main() {
    const auto t0 = TimingWindow::Clock::time_point{} + std::chrono::hours(1);
    const auto step = std::chrono::microseconds(33333);
    TimingWindow live{veyra::engine::kPushLiveTimingWindow}, before;
    auto t = t0;
    for (int i = 0; i < 300; ++i, t += step) { live.add(40.0, t); before.add(40.0, t); }   // 10 s settling
    check(std::abs(live.p95(t) - 40.0) < 1e-9, "a transient shows while it lasts");
    double liveAt5 = 0, beforeAt5 = 0;
    for (int i = 0; i < 900; ++i, t += step) {                                               // 30 s settled
        live.add(25.0, t); before.add(25.0, t);
        if (i == 150) { liveAt5 = live.p95(t); beforeAt5 = before.p95(t); }
    }
    check(std::abs(liveAt5 - 25.0) < 1e-9, "5 s after the transient the p95 is the settled value");
    check(std::abs(beforeAt5 - 40.0) < 1e-9, "without a time limit the transient still shows 5 s later");
    check(std::abs(live.p95(t) - 25.0) < 1e-9, "the settled p95 after 30 s");
    check(std::abs(before.p95(t) - 40.0) < 1e-9, "without a time limit 1200 samples still hold the transient after 30 s");
    // A hitch inside the window still shows: 10 slow pairs in the last 5 s are more than 5 %.
    for (int i = 0; i < 10; ++i, t += step) live.add(41.0, t);
    check(live.p95(t + std::chrono::milliseconds(300)) > 40.0, "a recent hitch still raises the p95");
    check(veyra::engine::kPushLiveTimingWindow == std::chrono::seconds(5), "the window is five seconds");
    if (failures == 0) std::printf("veyra_push_live_timing_tests: 0 failures\n");
    return failures == 0 ? 0 : 1;
}
