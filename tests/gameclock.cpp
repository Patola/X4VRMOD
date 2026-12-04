// SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
//
// x4vr_gameclock.hpp: when X4 is being played. Self-checking. (These cases were
// tests/fieldab.cpp's until the effective-field A/B went, 2026-12-04.)
#include <cstdio>

#include "../injector/x4vr_gameclock.hpp"

using namespace x4vr::gameclock;

static int g_fail = 0;
static void check(bool ok, const char *what) {
    printf("%s  %s\n", ok ? "ok   " : "FAIL ", what);
    if (!ok)
        g_fail++;
}

int main() {
    // ---- the game clock -------------------------------------------------
    {
        GameClock c;
        double wall = 0.0;
        bool ran = false;
        // Load screen: game time frozen for 30 s of wall time.
        for (int i = 0; i < 300; i++, wall += 0.1)
            ran |= game_clock_step(c, 12.0, wall, 5.0, 1.0);
        check(!ran, "frozen game time (a load screen) never reads as running");
        // Play: game time advances with wall time, frame-stepped.
        double g = 12.0;
        int to_run = -1;
        for (int i = 0; i < 100; i++, wall += 0.1) {
            if (i % 2 == 0)
                g += 0.2; // steps every other tick, like a frame clock
            if (game_clock_step(c, g, wall, 5.0, 1.0) && to_run < 0)
                to_run = i;
        }
        check(to_run >= 45 && to_run <= 55,
              "running after ~5 s of play, not before");
        // Pause: frozen again past the gap -> stopped.
        bool still = true;
        for (int i = 0; i < 20; i++, wall += 0.1)
            still = game_clock_step(c, g, wall, 5.0, 1.0);
        check(!still, "a pause past the 1 s gap stops it");
        // A new game: the clock goes backwards; it must count from zero again.
        game_clock_step(c, 1.0, wall, 5.0, 1.0);
        wall += 0.1;
        check(!game_clock_step(c, 1.2, wall, 5.0, 1.0),
              "a clock that went backwards (a load) starts over");
    }

    printf(g_fail ? "%d case(s) FAILED\n" : "all cases passed\n", g_fail);
    return g_fail ? 1 : 0;
}
