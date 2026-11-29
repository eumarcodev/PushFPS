#pragma once
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 DosukaSOL and the PushFPS contributors. Part of PushFPS, a modified version of Veyra.
// Whether a fixed output cap holds back the frames being shown.
//
// The cap runs on an absolute grid (PresentationCadence::rateDue: the first present, then whole cap
// intervals), so the long-run rate stays exactly at the cap. When the frames already come no faster than
// the cap, the grid limits nothing, but it still waits: every frame is held until the grid's next slot, a
// phase fixed by the session's first present, anywhere between 0 and one cap interval after the frame is
// due. Quick setup sets exactly that case for a 30 FPS game, 2X and a target of 60 FPS (FSR stops at 2X),
// so a session could show every frame up to 16.7 ms late, and another with the same settings none; a
// frame whose wait would pass a whole interval was dropped as over the cap ("fg-drops cap=").
// Measured on 29 November 2026 (RX 9070 XT, 4K 165 Hz, FSR 4 at 2X, 30 FPS content, 60->30, Lowest
// latency, a fresh data folder each run): real frames reached Present 24.8 ms after arriving with a
// target of 120, and 24.8 to 27.1 ms with a target of 60, with up to 3 frames dropped by the cap in 25 s.
//
// A cap binds when the frames' own interval is shorter than the cap's, with a margin of half a percent so
// a 59.94 or 60.05 FPS source under a 60 FPS cap counts as reaching it exactly: a cap that does not bind
// is treated as no cap at all (the frames keep their media time; a cap the frames reach still paces them).
#include <cstdint>

namespace veyra::engine {
inline constexpr int64_t kPushCapBindsPerMille = 995;
// candidateInterval / capInterval: 100 ns units, as EngineController's presentation step uses them.
constexpr bool pushOutputCapBinds(int64_t candidateInterval, int64_t capInterval) {
    if (capInterval <= 0) return false;
    if (candidateInterval <= 0) return true;
    return candidateInterval * 1000 < capInterval * kPushCapBindsPerMille;
}
}
