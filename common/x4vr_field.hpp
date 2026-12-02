// SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
//
// The field of view a frame is declared with. X4 draws a symmetric square field (X4VR_FOV) and
// the mod declares exactly that, with the whole image. OpenXR lets a runtime say it won't have
// it (XrViewConfigurationProperties::fovMutable false): then the field declared must be the one
// it reported. Where X4's covers that field, the same picture serves: the part of the image it
// falls on, by whole pixels, declared with those pixels' own angles.
//
// And how the runtime's two eyes stand to each other, which the mod takes for parallel.
#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>

namespace x4vr {

// Whose field a frame asks to be declared with, before X4's is checked to cover it (issue #3).
// X4VR_DECLARE_FIELD: unset (Auto), the runtime's where it refuses ours, and always with
// SteamVR; own, X4's always; native, the runtime's always; ab, the two in turn.
//
// SteamVR says it takes a field of our own, and through its own direct mode (a Reverb G2 on
// the Oasis driver, 2026-11-28) shows the picture as the headset's own field all the same:
// straight ahead 12 degrees out in each eye, double vision, gone with the runtime's field
// declared. Through a driver that streams (the Steam Frame on vrlink) it honours ours, but
// there the runtime's field is no worse, and the mod can't tell the two paths apart.
enum class DeclField { Auto, Own, Native, Ab };

inline bool is_steamvr(const char *runtime_name) {
    return runtime_name && !strncmp(runtime_name, "SteamVR", 7);
}

// `fov_mutable`: 1 allowed, 0 refused, -1 never answered. `ab_odd`: Ab's second phase.
inline bool runtime_field_asked(DeclField m, const char *runtime_name, int fov_mutable,
                                bool ab_odd) {
    switch (m) {
    case DeclField::Own:
        return false;
    case DeclField::Native:
        return true;
    case DeclField::Ab:
        return ab_odd;
    case DeclField::Auto:
        break;
    }
    return fov_mutable == 0 || is_steamvr(runtime_name);
}

struct FieldRect {
    bool ok = false; // the reported field lies inside X4's
    int x = 0, y = 0, w = 0, h = 0;
    float left = 0.f, right = 0.f, up = 0.f, down = 0.f; // radians, the pixels' own
};

// `half` is X4's half-field in radians on both axes; `view` the runtime's left, right, up and
// down angles; the image's first row is its top.
inline FieldRect field_rect(float half, int w, int h, const float view[4]) {
    FieldRect r;
    const double t = std::tan((double)half);
    const double l = std::tan((double)view[0]), rr = std::tan((double)view[1]);
    const double u = std::tan((double)view[2]), d = std::tan((double)view[3]);
    if (!(t > 0.0) || w <= 0 || h <= 0 || !(l < rr) || !(d < u) || l < -t || rr > t || u > t ||
        d < -t)
        return r;
    // Outwards to whole pixels: never less than the runtime asked for.
    const double px = (double)w / (2.0 * t), py = (double)h / (2.0 * t);
    int x0 = (int)std::floor((l + t) * px + 1e-6), x1 = (int)std::ceil((rr + t) * px - 1e-6);
    int y0 = (int)std::floor((t - u) * py + 1e-6), y1 = (int)std::ceil((t - d) * py - 1e-6);
    if (x0 < 0)
        x0 = 0;
    if (y0 < 0)
        y0 = 0;
    if (x1 > w)
        x1 = w;
    if (y1 > h)
        y1 = h;
    if (x1 <= x0 || y1 <= y0)
        return r;
    r.x = x0;
    r.y = y0;
    r.w = x1 - x0;
    r.h = y1 - y0;
    r.left = (float)std::atan(-t + x0 / px);
    r.right = (float)std::atan(-t + x1 / px);
    r.up = (float)std::atan(t - y0 / py);
    r.down = (float)std::atan(t - y1 / py);
    r.ok = true;
    return r;
}

// Eye 1's orientation from eye 0's, in degrees: in all, and by axis (small angles). Positions
// in metres from the middle of the two, in eye 0's axes: x right, y up, z back.
struct EyePair {
    float deg = 0.f, yaw = 0.f, pitch = 0.f, roll = 0.f;
    float at[2][3] = {};
};
inline EyePair eye_pair(const float q0[4], const float q1[4], const float p0[3],
                        const float p1[3]) {
    EyePair r;
    // conj(q0) * q1, quaternions as x, y, z, w
    const float a[4] = {-q0[0], -q0[1], -q0[2], q0[3]};
    float d[4] = {a[3] * q1[0] + a[0] * q1[3] + a[1] * q1[2] - a[2] * q1[1],
                  a[3] * q1[1] - a[0] * q1[2] + a[1] * q1[3] + a[2] * q1[0],
                  a[3] * q1[2] + a[0] * q1[1] - a[1] * q1[0] + a[2] * q1[3],
                  a[3] * q1[3] - a[0] * q1[0] - a[1] * q1[1] - a[2] * q1[2]};
    if (d[3] < 0.f)
        for (float &v : d)
            v = -v;
    const float k = 57.2957795130823f;
    const float s = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    r.deg = 2.f * std::atan2(s, d[3]) * k;
    const float f = s > 1e-7f ? r.deg / s : 0.f;
    r.pitch = d[0] * f;
    r.yaw = d[1] * f;
    r.roll = d[2] * f;
    for (int e = 0; e < 2; e++) {
        const float *p = e ? p1 : p0;
        const float v[3] = {p[0] - 0.5f * (p0[0] + p1[0]), p[1] - 0.5f * (p0[1] + p1[1]),
                            p[2] - 0.5f * (p0[2] + p1[2])};
        // v turned by conj(q0): v + 2 w (a x v) + 2 a x (a x v)
        const float c[3] = {a[1] * v[2] - a[2] * v[1], a[2] * v[0] - a[0] * v[2],
                            a[0] * v[1] - a[1] * v[0]};
        const float cc[3] = {a[1] * c[2] - a[2] * c[1], a[2] * c[0] - a[0] * c[2],
                             a[0] * c[1] - a[1] * c[0]};
        for (int i = 0; i < 3; i++)
            r.at[e][i] = v[i] + 2.f * a[3] * c[i] + 2.f * cc[i];
    }
    return r;
}

} // namespace x4vr
