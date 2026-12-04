// SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
//
// x4vr_gameclock.hpp -- is X4 being played? Waits on X4's own game clock, so a
// message or a patch's first act happens once play runs rather than on the
// loading screen. (It lived in x4vr_fieldab.hpp, with the effective-field A/B,
// until that experiment went in the knob cleanup of 2026-12-04.)
#pragma once

namespace x4vr {
namespace gameclock {

// "Playing": game time advancing. X4's clock (GetCurrentGameTime) holds still
// while loading and in pause; it steps once per frame, so equal readings
// between frames are normal. Running = it has advanced by `need_s` without
// standing still for more than `gap_s` of wall time. A stall or a clock that
// went BACKWARDS (a new game loaded) starts the count over.
struct GameClock {
    double last_game = -1.0;  // game time at its last change
    double last_change = 0.0; // wall time of that change
    double ran = 0.0;         // game seconds advanced in the current stretch
    bool running = false;
};
inline bool game_clock_step(GameClock &c, double game_s, double wall_s,
                            double need_s, double gap_s) {
    if (c.last_game < 0.0) {
        c.last_game = game_s;
        c.last_change = wall_s;
    } else if (game_s > c.last_game) {
        const double dg = game_s - c.last_game;
        c.ran = (wall_s - c.last_change <= gap_s) ? c.ran + dg : dg;
        c.last_game = game_s;
        c.last_change = wall_s;
    } else if (game_s < c.last_game) {
        c.ran = 0.0;
        c.last_game = game_s;
        c.last_change = wall_s;
    } else if (wall_s - c.last_change > gap_s) {
        c.ran = 0.0;
    }
    c.running = c.ran >= need_s;
    return c.running;
}

} // namespace gameclock
} // namespace x4vr
