#pragma once
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 DosukaSOL and the PushFPS contributors. Part of PushFPS, a modified version of Veyra.
// How far back the live capture timings look (EngineController's liveAges, liveWaits, liveReady: the
// capture-timing log line's callbackToPresentReturnP95Ms, schedulingWaitP95Ms and gpuReadyP95Ms, and the
// snapshot's captureAgeP95Ms / schedulingWaitP95Ms).
//
// They had no time limit, only 1200 samples: at 30 pairs a second that is 40 s, so the seconds after a
// start or a settings change, when a pair still waits the legacy delay of one content interval plus the
// allowance (about 40 ms at 30 FPS), stayed in the p95 for 40 s after the pair delay had settled near
// 25 ms. Measured on 29 November 2026 (fresh data folder each run, 30 FPS content in a 60 Hz capture,
// FSR 4 at 2X, Lowest latency): the line said 34 to 42 ms while every real frame after the first 12 s
// reached Present in 25 to 27 ms (p95, from the per-frame log). A per-second line that holds 40 s is not
// a per-second figure, and two sessions with the same settings differed by 10 ms on it alone.
#include <chrono>

namespace veyra::engine {
inline constexpr std::chrono::seconds kPushLiveTimingWindow{5};
}
