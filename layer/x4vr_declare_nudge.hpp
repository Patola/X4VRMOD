// SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
//
// x4vr_declare_nudge.hpp -- issue #3's test: does the runtime use the pose declared with each
// picture? X4VR_TEST_DECLARE_NUDGE=<degrees> (a test build's lever, for a tester).
//
// On a Reverb G2 through SteamVR's own direct mode, head turns hitch while X4's own output (the
// desktop window) moves in regular ~90 Hz steps. The Steam Frame and the Quest 3, which
// reproject in the headset from the declared pose, never showed it. If SteamVR's compositor
// doesn't correct each picture by its declared pose on the G2, any mismatch between X4's frames
// and the display shows on head turns. This tests that directly: every other kPeriod seconds,
// from the first frame that carries X4's picture, the declared orientation is turned by the
// given yaw. A runtime that uses the declared pose shows the whole picture jumping sideways
// at each switch; one that ignores it shows nothing.
#pragma once

#include <cmath>

namespace x4vr {
namespace declnudge {

constexpr double kPeriod = 10.0; // seconds per phase

// The phase at `now` for a run whose first X4 frame was at `t0`: 0, 1, 2, ...; the odd ones
// carry the nudge, so the first stretch shows the declaration as built.
inline long phase(double t0, double now) {
    return now <= t0 ? 0 : (long)((now - t0) / kPeriod);
}
inline bool nudged(long phase) { return phase % 2 == 1; }

// q (x, y, z, w), turned by `deg` of yaw about the reference space's up axis (+y): q' = r * q.
inline void yaw_turn(float q[4], float deg) {
    const float h = deg * 0.5f * 0.017453292519943295f;
    const float s = std::sin(h), c = std::cos(h);
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    q[0] = c * x + s * z;
    q[1] = c * y + s * w;
    q[2] = c * z - s * x;
    q[3] = c * w - s * y;
}

} // namespace declnudge
} // namespace x4vr
