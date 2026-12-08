// SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
//
// layer/x4vr_declare_nudge.hpp (issue #3's test): the phases, and the yaw turn applied to a
// declared orientation. Self-checking.
#include <cmath>
#include <cstdio>
#include <string>

#include "../layer/x4vr_declare_nudge.hpp"

using namespace x4vr::declnudge;

static int g_fail = 0;
static void check(bool ok, const std::string &what) {
    printf("%s  %s\n", ok ? "ok   " : "FAIL ", what.c_str());
    if (!ok)
        g_fail++;
}

// v rotated by q (x, y, z, w).
static void rot(const float q[4], const float v[3], float out[3]) {
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    const float tx = 2.f * (y * v[2] - z * v[1]);
    const float ty = 2.f * (z * v[0] - x * v[2]);
    const float tz = 2.f * (x * v[1] - y * v[0]);
    out[0] = v[0] + w * tx + (y * tz - z * ty);
    out[1] = v[1] + w * ty + (z * tx - x * tz);
    out[2] = v[2] + w * tz + (x * ty - y * tx);
}

static float angle_deg(const float a[3], const float b[3]) {
    const float d = a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
    const float na = std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
    const float nb = std::sqrt(b[0] * b[0] + b[1] * b[1] + b[2] * b[2]);
    return std::acos(std::fmin(1.f, std::fmax(-1.f, d / (na * nb)))) * 57.29578f;
}

int main() {
    check(phase(100.0, 100.0) == 0 && phase(100.0, 109.99) == 0 && phase(100.0, 110.0) == 1 &&
              phase(100.0, 125.0) == 2 && phase(100.0, 99.0) == 0,
          "phases: 10 s each from the first X4 frame");
    check(!nudged(0) && nudged(1) && !nudged(2) && nudged(3),
          "the first phase is the declaration as built, then every other one is turned");

    const float fwd[3] = {0.f, 0.f, -1.f}, up[3] = {0.f, 1.f, 0.f};
    float q[4] = {0.f, 0.f, 0.f, 1.f};
    yaw_turn(q, 5.f);
    float f[3], u[3];
    rot(q, fwd, f);
    rot(q, up, u);
    check(std::fabs(angle_deg(fwd, f) - 5.f) < 0.01f && angle_deg(up, u) < 0.01f,
          "identity turned 5 deg: forward moved 5 deg, up stayed up");

    // A declared orientation already pitched and rolled: the turn is about the space's up,
    // so every direction the view had turns by 5 deg about +y.
    const float h = 0.5f * 0.2f, k = 0.5f * 0.3f;
    float p[4] = {std::sin(h), 0.f, 0.f, std::cos(h)}; // pitch
    float r[4] = {0.f, 0.f, std::sin(k), std::cos(k)}; // roll
    float pr[4] = {p[3] * r[0] + p[0] * r[3] + p[1] * r[2] - p[2] * r[1],
                   p[3] * r[1] - p[0] * r[2] + p[1] * r[3] + p[2] * r[0],
                   p[3] * r[2] + p[0] * r[1] - p[1] * r[0] + p[2] * r[3],
                   p[3] * r[3] - p[0] * r[0] - p[1] * r[1] - p[2] * r[2]};
    float before[3], after[3], turned[3];
    rot(pr, fwd, before);
    float pq[4] = {pr[0], pr[1], pr[2], pr[3]};
    yaw_turn(pq, 5.f);
    rot(pq, fwd, after);
    const float y5[4] = {0.f, std::sin(2.5f * 0.0174533f), 0.f, std::cos(2.5f * 0.0174533f)};
    rot(y5, before, turned);
    check(angle_deg(after, turned) < 0.01f,
          "a pitched and rolled view: its forward turned 5 deg about the space's up axis");
    float zq[4] = {pr[0], pr[1], pr[2], pr[3]};
    yaw_turn(zq, 0.f);
    check(zq[0] == pr[0] && zq[1] == pr[1] && zq[2] == pr[2] && zq[3] == pr[3],
          "0 deg changes nothing");

    printf(g_fail ? "%d case(s) FAILED\n" : "all cases passed\n", g_fail);
    return g_fail ? 1 : 0;
}
