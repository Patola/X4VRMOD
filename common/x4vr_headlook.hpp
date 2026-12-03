// SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
//
// x4vr_headlook.hpp — head pose to X4 free-look, the arithmetic.
//
// Pure and dependency-free so it can be tested without X4, a headset or a GPU.
// The plumbing around it (the share channel, the SDL hooks) is elsewhere; what
// is here is the part that has to be *right*, because every failure mode #33
// has is in this arithmetic rather than in the wiring.
//
// **Head-look is a camera write** (x4vr_camwrite.hpp): the head's angle goes
// straight into X4's free-look matrix, so there is no mouse channel to
// integrate and nothing here commands X4. What is left is the pose arithmetic
// (head_angles, the yaw weight, the head shift), where we believe X4's camera
// points (`cmd`, the last write), its limits, and the read-back guard.
//
// The mouse-look servo that stood here -- deltas integrated into an estimate,
// a proportional step with lead, rate fix, dead zone and stall watch, takes up
// to 328B -- went with that path in the knob cleanup of 2026-12-03. Its
// history is in docs/x4-quirks.md and the git log.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

namespace x4vr {

// A head orientation reduced to the two angles X4 can be driven in. Roll is
// dropped on purpose: free-look has no roll axis, so carrying it would invite
// someone to try.
struct HeadAngles {
    float yaw_deg = 0.0f;   // + = turning left (right-handed, Y up)
    float pitch_deg = 0.0f; // + = looking up
    // How much of the yaw reading to believe, 0..1, fading to zero as the head
    // approaches vertical. NOT a flag, and that matters: the flag it replaces
    // switched yaw tracking off in one step, so crossing the region froze the
    // yaw and re-crossing resumed it — the "jumps of rotations" Patola hit at
    // 85 deg of pitch in take 204.
    //
    // **Quaternions do not remove this.** X4's mouselook is a two-axis yaw/
    // pitch channel, so whatever representation the pose arrives in has to
    // land on (yaw, pitch), and that map is degenerate at the poles however it
    // is computed. Near vertical a tiny head wobble genuinely does swing the
    // yaw through a large angle, and the honest response is to stop believing
    // it — smoothly, rather than at a cliff.
    float yaw_weight = 1.0f;
    // Kept for callers that only need the yes/no. Derived, never set alone.
    bool yaw_reliable = true;
    // Rotation about the forward axis, + = tilting the head to the LEFT ear.
    // NOT for driving X4 -- free-look has no roll axis and never will. This
    // exists because the STEREO needs it: see head_angles() and task #77.
    // Shares yaw's singularity, and yaw_weight is the guard for both.
    float roll_deg = 0.0f;
};

// How much of the yaw reading to believe, from cos(pitch).
//
// A pure function of pitch, deliberately: the LAYER computes the head angles
// and only yaw/pitch cross the shared block, so the injector rebuilds
// HeadAngles from those two numbers alone. When the weight lived only inside
// head_angles() the injector's brace-init left it at its default 1.0 and the
// guard was never active in a real run at ALL -- not the fade, and not the
// hard `yaw_reliable` cliff before it. It ran in tests and nowhere else, which
// is why take 204 gimbal-locked: the servo was chasing raw noisy yaw all the
// way to vertical with nothing damping it.
//
// horiz is cos(pitch) exactly -- the forward vector is unit length, so
// sqrt(fx^2+fz^2) == sqrt(1 - fy^2) == cos(asin(fy)) -- and that is what makes
// the injector able to recover it without a wider channel.
//
// Full confidence to 70 deg of pitch (0.342), none at 84.8 (0.09). Smoothstep,
// so the derivative is continuous at both ends and not just the value.
inline float yaw_weight_of_horiz(float horiz) {
    const float lo = 0.09f, hi = 0.342f;
    float t = (horiz - lo) / (hi - lo);
    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    return t * t * (3.0f - 2.0f * t);
}

inline float yaw_weight_of_pitch_deg(float pitch_deg) {
    return yaw_weight_of_horiz(std::cos(pitch_deg * 0.01745329251994330f));
}

// OpenXR poses are right-handed, Y up, -Z forward. Decompose the forward axis
// rather than converting to Euler angles generally: we want "where is the nose
// pointing", which is exactly the forward vector, and a general decomposition
// would drag roll back in through gimbal choices nobody needs to reason about.
inline HeadAngles head_angles(float qx, float qy, float qz, float qw) {
    // forward = q * (0, 0, -1) * q^-1
    const float fx = -2.0f * (qx * qz + qw * qy);
    const float fy = -2.0f * (qy * qz - qw * qx);
    const float fz = -(1.0f - 2.0f * (qx * qx + qy * qy));
    HeadAngles a;
    a.yaw_deg = std::atan2(-fx, -fz) * 57.2957795130823f;
    const float s = fy < -1.0f ? -1.0f : (fy > 1.0f ? 1.0f : fy);
    a.pitch_deg = std::asin(s) * 57.2957795130823f;

    // **Yaw is a singularity when the nose points at the ceiling.** Both fx and
    // fz collapse to zero there, so atan2 returns whatever the noise in the
    // tracker happens to be, swinging through the whole circle for a head that
    // is barely moving.
    //
    // Take 128 found it the expensive way: Patola looked up at the roof, the
    // garbage yaw drove the estimate somewhere arbitrary, and it STAYED there --
    // he came back to level and the world was leaned down and to the left.
    // Clamping the commanded angle does not help, because the corrupt value is
    // inside the clamp.
    a.yaw_weight = yaw_weight_of_horiz(std::sqrt(fx * fx + fz * fz));
    a.yaw_reliable = a.yaw_weight > 0.0f;

    // **Roll, which this function dropped for six months and should not have.**
    //
    // The comment above says a general Euler decomposition "would drag roll back
    // in through gimbal choices nobody needs to reason about", and that was
    // right for driving X4: free-look has no roll axis, so there was nothing to
    // send it to. But the STEREO needs it. The disparity is baked along image-x
    // and the compositor rotates the image by the head's full orientation, so
    // at roll phi a sin(phi) share of the disparity becomes vertical, which the
    // eye cannot fuse (task #77 -- Patola found it at 90 deg by closing one eye
    // at a time, and it is already a quarter of the disparity at 15).
    //
    // Measured about the FORWARD axis, against the roll-free frame, so it is
    // exactly the angle the eye offset has to be turned by:
    //
    //   u   = the head's own up,  q * (0,1,0)
    //   r0  = normalise(f x worldUp)   -- the roll-free right
    //   u0  = r0 x f                   -- the roll-free up
    //   roll = atan2(u . r0, u . u0)
    //
    // Degenerate exactly where yaw is, and for the same reason: pointing at the
    // ceiling, yaw and roll are the same rotation and the split between them is
    // arbitrary. yaw_weight already fades that region and is reused rather than
    // given a second spelling -- one predicate, one place.
    const float ux = 2.0f * (qx * qy - qw * qz);
    const float uy = 1.0f - 2.0f * (qx * qx + qz * qz);
    const float uz = 2.0f * (qy * qz + qw * qx);
    // r0 = f x worldUp, with worldUp = (0,1,0): (fy*0 - fz*1, fz*0 - fx*0, fx*1 - fy*0)
    float r0x = -fz, r0y = 0.0f, r0z = fx;
    const float r0n = std::sqrt(r0x * r0x + r0z * r0z);
    if (r0n > 1e-6f) {
        r0x /= r0n;
        r0z /= r0n;
        // u0 = r0 x f
        const float u0x = r0y * fz - r0z * fy;
        const float u0y = r0z * fx - r0x * fz;
        const float u0z = r0x * fy - r0y * fx;
        a.roll_deg = std::atan2(ux * r0x + uy * r0y + uz * r0z,
                                ux * u0x + uy * u0y + uz * u0z) *
                     57.2957795130823f;
    }
    return a;
}

// The inverse of head_angles(): the orientation X4's camera is at, given the
// yaw and pitch we drove it to. The layer needs this because the composition
// layer must declare the pose the image was RENDERED from -- see the submission
// site for why identity was right until head-look existed and is wrong now.
inline void quat_of_angles(float yaw_deg, float pitch_deg, float q[4]) {
    const float cy = std::cos(yaw_deg * 0.008726646f);   // half angle, degrees
    const float sy = std::sin(yaw_deg * 0.008726646f);
    const float cp = std::cos(pitch_deg * 0.008726646f);
    const float sp = std::sin(pitch_deg * 0.008726646f);
    q[0] = cy * sp;  // x
    q[1] = sy * cp;  // y
    q[2] = -sy * sp; // z
    q[3] = cy * cp;  // w
}

struct HeadLook {
    // **Both measured directly, from X4's own readback.** Take 136 drove the
    // camera into its stops on both axes and GetCameraRotation reported exactly
    // +-65.00 and +-35.00 -- X4's parameters.xml. The x4vrmod extension raises
    // them to 180/75 and the injector sets these to match
    // (X4VR_HEADLOOK_YAW_LIMIT / _PITCH_LIMIT); the write clamps to them.
    float yaw_limit_deg = 65.0f;
    float pitch_limit_deg = 35.0f;

    // Where we believe X4 is pointing: the last angle written, or X4's own
    // read-back when it moved the camera itself (head_look_observe).
    float cmd_yaw_deg = 0.0f;
    float cmd_pitch_deg = 0.0f;

    // **Task #75, take 294: the read-back is a sensor and sensors glitch.**
    //
    // Measured: one tick of exactly 0,0 followed by 104.12 and 119.04 deg while
    // the head sat at 18 and moved 2 deg. Those frames carried draws=4 out of
    // arena block #25 against the usual 34-35: X4 was rendering a different
    // camera for about 150 ms while our own view gate still said cockpit. A
    // reading further than this from where we put the camera did not come from
    // us. 36 deg was three ticks of the old servo's largest step (take 291's
    // dead time); honest motion between two reads stays well inside it.
    float observe_max_jump_deg = 36.0f; // 0 disables the guard entirely

    // **A guard that can never yield is worse than the glitch.** If X4 really
    // does move the camera -- a cutscene, a teleport, something we have not
    // characterised -- refusing forever would hold a belief X4 no longer
    // shares. So the guard gives up after this many consecutive refusals and
    // resynchronises to whatever X4 says. At 50 Hz, 8 refusals is 160 ms.
    // head_look_recentre stays the explicit path for the events we DO know
    // about (seat change, save load).
    int observe_max_refusals = 8;

    // Set by head_look_observe so the caller can log what it did.
    int observe_refused_run = 0;   // consecutive refusals right now
    uint64_t observe_refused = 0;  // total, for the run summary
    uint64_t observe_resyncs = 0;  // times the refusal budget ran out
    bool observe_have_last = false;
};

inline float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// X4's camera, as X4 reports it: a recentre on a seat change or save load
// corrects the belief on the next frame instead of leaving an offset.
// Returns true if the reading was accepted. See observe_max_jump_deg for why
// one can be refused, and observe_max_refusals for why refusal is bounded.
inline bool head_look_observe(HeadLook &s, float yaw_deg, float pitch_deg) {
    if (s.observe_max_jump_deg > 0.0f && s.observe_have_last) {
        // Against cmd, not against the previous READING: cmd is where our
        // write put the camera, so the comparison does not charge us for our
        // own motion.
        float dy = yaw_deg - s.cmd_yaw_deg;
        while (dy > 180.0f)
            dy -= 360.0f;
        while (dy < -180.0f)
            dy += 360.0f;
        const float dp = pitch_deg - s.cmd_pitch_deg;
        const bool jumped = std::fabs(dy) > s.observe_max_jump_deg ||
                            std::fabs(dp) > s.observe_max_jump_deg;
        if (jumped) {
            s.observe_refused++;
            if (++s.observe_refused_run <= s.observe_max_refusals)
                return false; // hold the last believed position
            // Budget spent: X4 means it. Resynchronise and start again.
            s.observe_resyncs++;
        }
    }
    s.observe_refused_run = 0;
    s.observe_have_last = true;
    s.cmd_yaw_deg = yaw_deg;
    s.cmd_pitch_deg = pitch_deg;
    return true;
}

// X4 has put its own camera back to centre -- a seat change or a save load,
// both measured in-game. Our estimate has to follow it there, and no amount of
// arithmetic here can notice: it must be called from whatever detects the
// event.
inline void head_look_recentre(HeadLook &s) {
    s.cmd_yaw_deg = 0.0f;
    s.cmd_pitch_deg = 0.0f;
    // The explicit path for a move we KNOW about, so the plausibility guard
    // must not then refuse the readings that follow it -- they will legitimately
    // be far from where cmd was a moment ago.
    s.observe_refused_run = 0;
    s.observe_have_last = false;
}

// **Task #74: the head's displacement, resolved into the head's OWN axes.**
//
// The eye offset is applied in the camera's frame, so a room-space vector would
// have to be re-resolved every time the head turned -- lean left, then turn 90
// degrees, and an unrotated shift would push the view sideways in a direction
// that no longer means "left". Rotating by the inverse of the head orientation
// is what makes "I leaned left" mean the same thing at every heading.
//
// The caller supplies the displacement already measured from a neutral point;
// recentring, clamping and scaling all stay in the layer, because doing any of
// them here as well would put one number in two places.
struct HeadShift {
    float x = 0.0f, y = 0.0f, z = 0.0f;
};

// Head axes -> world. The inverse of head_shift, and it exists for #74's neck
// model: the pivot offset is stated in head axes and has to be rotated OUT to
// be subtracted from a world-space eye position.
//
// tests/headlook.cpp deliberately keeps its own copy of this arithmetic rather
// than calling here, so the round-trip case is an independent oracle instead of
// a function checked against itself.
inline HeadShift head_to_world(float qx, float qy, float qz, float qw, float vx,
                               float vy, float vz) {
    const float tx = 2.0f * (qy * vz - qz * vy);
    const float ty = 2.0f * (qz * vx - qx * vz);
    const float tz = 2.0f * (qx * vy - qy * vx);
    HeadShift r;
    r.x = vx + qw * tx + (qy * tz - qz * ty);
    r.y = vy + qw * ty + (qz * tx - qx * tz);
    r.z = vz + qw * tz + (qx * ty - qy * tx);
    return r;
}

inline HeadShift head_shift(float qx, float qy, float qz, float qw, float dx,
                            float dy, float dz) {
    // v' = v + 2w(u x v) + 2u x (u x v), with u the CONJUGATE vector part --
    // that is the inverse rotation, world-into-head, not head-into-world.
    // Getting it the other way round would still look like tracking, because
    // it moves when the head moves; it would just move wrongly the moment the
    // head is not facing forward, which is exactly the case a level-headed
    // test never reaches.
    const float ux = -qx, uy = -qy, uz = -qz;
    const float tx = 2.0f * (uy * dz - uz * dy);
    const float ty = 2.0f * (uz * dx - ux * dz);
    const float tz = 2.0f * (ux * dy - uy * dx);
    HeadShift r;
    r.x = dx + qw * tx + (uy * tz - uz * ty);
    r.y = dy + qw * ty + (uz * tx - ux * tz);
    r.z = dz + qw * tz + (ux * ty - uy * tx);
    return r;
}

} // namespace x4vr
