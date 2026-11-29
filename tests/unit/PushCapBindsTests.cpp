// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 DosukaSOL and the PushFPS contributors. Part of PushFPS, a modified version of Veyra.
// A fixed output cap binds only when the frames come faster than it (engine/PushCapBinds.h), and a cap
// that does not bind no longer holds frames on its grid: a simulation of PresentationCadence's grid with
// a 30 FPS game at 2X under a 60 FPS cap, the way EngineController's presentation step uses it.
#include "veyra/engine/PresentationSettings.h"
#include "veyra/engine/PushCapBinds.h"

#include <algorithm>
#include <cstdio>

using namespace veyra::engine;
static int failures = 0;
static void check(bool ok, const char* what) {
    if (!ok) { ++failures; std::printf("FAIL: %s\n", what); }
}
static int64_t interval(double fps) { return int64_t(10000000.0 / fps); }

// Presents one frame every candidate interval from `first`, as the engine does: due = media deadline,
// held to the cap grid when the cap is in force; returns the mean wait past the media deadline (ms).
static double meanWait(double frameFps, double capFps, int64_t firstPresentLate, bool useRule, int* dropped) {
    PresentationCadence cadence;
    const int64_t step = interval(frameFps), cap = interval(capFps);
    const int64_t capInterval = useRule && !pushOutputCapBinds(step, cap) ? 0 : cap;
    double total = 0; int shown = 0; *dropped = 0;
    for (int i = 0; i < 600; ++i) {
        const int64_t deadline = 1'000'000'000 + i * step;
        int64_t now = deadline + (i == 0 ? firstPresentLate : 0);
        if (capInterval > 0 && cadence.rateSkipsCandidate(now, deadline, step, capInterval)) { ++*dropped; continue; }
        const int64_t due = capInterval > 0 ? std::max(deadline, cadence.rateDue(now, capInterval)) : deadline;
        now = std::max(now, due);
        total += double(now - deadline) / 10000; ++shown;
        cadence.submitted(now); cadence.rateSubmitted(now, capInterval);
    }
    return shown ? total / shown : 0;
}

int main() {
    // The rule.
    check(!pushOutputCapBinds(interval(30) / 2, interval(60)), "30 FPS at 2X does not reach past a 60 FPS cap");
    check(pushOutputCapBinds(interval(30) / 3, interval(60)), "30 FPS at 3X is held to a 60 FPS cap");
    check(pushOutputCapBinds(interval(30) / 4, interval(60)), "30 FPS at 4X is held to a 60 FPS cap");
    check(!pushOutputCapBinds(interval(60) / 2, interval(120)), "60 FPS at 2X under a 120 FPS cap");
    check(!pushOutputCapBinds(interval(30) / 2, interval(120)), "30 FPS at 2X under a 120 FPS cap");
    check(!pushOutputCapBinds(interval(59.94), interval(60)), "59.94 FPS under a 60 FPS cap");
    check(!pushOutputCapBinds(interval(60.05), interval(60)), "60.05 FPS counts as reaching a 60 FPS cap exactly");
    check(pushOutputCapBinds(interval(61), interval(60)), "61 FPS is held to a 60 FPS cap");
    check(pushOutputCapBinds(interval(45) * 2 / 3, interval(60)), "45 FPS at 1.5 per frame (67.5) is held to 60");
    check(!pushOutputCapBinds(interval(60), 0), "no cap binds nothing");
    check(pushOutputCapBinds(0, interval(60)), "an unknown frame interval keeps the cap");

    // The grid it replaces: a session whose first present came 10 ms after its deadline.
    int dropOld = 0, dropNew = 0;
    const double before = meanWait(60.0, 60.0, 100000, false, &dropOld);
    const double after = meanWait(60.0, 60.0, 100000, true, &dropNew);
    std::printf("30 FPS at 2X, 60 FPS cap, first present 10 ms late: mean wait %.2f ms on the grid, %.2f ms now\n", before, after);
    check(before > 9.0, "on the grid every frame keeps the first present's 10 ms");
    check(after < 10.0 / 600 + 1e-6, "without a binding cap every frame keeps its media time");   // only the late first one waits
    check(dropNew == 0, "nothing is dropped as over a cap the frames never reach");
    // A binding cap still holds the long-run rate: 90 FPS of frames under a 60 FPS cap.
    int drop90 = 0;
    meanWait(90.0, 60.0, 0, true, &drop90);
    check(drop90 > 150, "a binding cap still drops frames to stay at 60 FPS");
    if (failures == 0) std::printf("veyra_push_cap_binds_tests: 0 failures\n");
    return failures == 0 ? 0 : 1;
}
