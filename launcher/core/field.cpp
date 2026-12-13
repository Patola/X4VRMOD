// SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
//
// X4's field of view, fitted to the headset. X4 draws one symmetric, square field for both
// eyes (X4VR_FOV), 110 degrees by default, and a headset narrower than that shows only part of
// each eye's picture: the rest of its pixels are drawn for nothing. Drawn just wide enough, the
// same eye size puts more of its pixels where the headset shows them: a fifth more across on a
// Quest 2 through WiVRn (50 degrees at its widest), a tenth on a Reverb G2 through SteamVR
// (52.67). The Quest 3 (55.00, through WiVRn and Steam Link alike) and the Steam Frame (59.74)
// need X4's 110 or more, and keep it exactly: the fit only ever narrows (Patola, 2026-12-02).
//
// A headset's field is known only once a session is up, after X4's is set, so it comes from
// the newest session with the same headset: its log has the headset's name and each eye's
// field. A headset's first session has X4's 110.
#include "x4vr_launcher.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace x4vr::launcher {

namespace {
// The layer's `eye0 l=A r=B u=C d=D, eye1 l=... d=H` from `p`: eight numbers with a dot, read
// whatever the locale (sscanf's %f takes a comma in the window, which runs under the player's).
bool eight_angles(const char *p, const char *end, float *d) {
    static const char *const keys[8] = {"eye0 l=",   " r=", " u=", " d=",
                                        ", eye1 l=", " r=", " u=", " d="};
    for (int i = 0; i < 8; i++) {
        const size_t n = strlen(keys[i]);
        if ((size_t)(end - p) < n || memcmp(p, keys[i], n) != 0)
            return false;
        double v = 0.0;
        if (!parse_number(p + n, end, &v, &p))
            return false;
        d[i] = (float)v;
    }
    return true;
}

// What's between the line's first and last double quote.
std::string quoted(const std::string &line, size_t from) {
    const size_t a = line.find('"', from);
    const size_t b = line.rfind('"');
    return a == std::string::npos || b <= a ? "" : line.substr(a + 1, b - a - 1);
}
} // namespace

bool session_field(const std::string &text, HeadsetField *out) {
    HeadsetField h;
    bool named = false, seen = false;
    for (size_t at = 0; at < text.size() && !(named && seen);) {
        size_t end = text.find('\n', at);
        if (end == std::string::npos)
            end = text.size();
        const std::string line = text.substr(at, end - at);
        at = end + 1;
        size_t k;
        if (!named && (k = line.find("layer   xr: system \"")) != std::string::npos) {
            // `xr: system "NAME" — max swapchain ...`: the name ends at the last quote.
            h.system = quoted(line.substr(0, line.find("\" \xe2\x80\x94 ") + 1), k);
            named = !h.system.empty();
        } else if (!seen && (k = line.find("layer   vr fov: runtime reports eye0 ")) !=
                                std::string::npos) {
            const size_t from = k + strlen("layer   vr fov: runtime reports ");
            seen = eight_angles(line.c_str() + from, line.c_str() + line.size(), &h.deg[0][0]);
        }
    }
    if (!named || !seen)
        return false;
    for (int e = 0; e < 2; e++) {
        const float *v = h.deg[e];
        for (int i = 0; i < 4; i++)
            if (!std::isfinite(v[i]) || std::fabs(v[i]) >= 89.f)
                return false;
        if (!(v[0] < v[1]) || !(v[3] < v[2]))
            return false;
    }
    *out = h;
    return true;
}

std::vector<HeadsetField> past_fields(const std::string &home, size_t max) {
    std::vector<HeadsetField> out;
    size_t looked = 0;
    for (const SessionLog &l : session_logs(home)) {
        if (l.flat)
            continue;
        if (out.size() >= max || ++looked > 2 * max)
            break;
        // Both lines come within the session's first seconds.
        HeadsetField h;
        if (session_field(log_excerpt(l.path, 1u << 20, 0), &h))
            out.push_back(h);
    }
    return out;
}

double widest_deg(const HeadsetField &h) {
    double w = 0.0;
    for (const auto &eye : h.deg)
        for (float v : eye)
            w = std::max(w, std::fabs((double)v));
    return w;
}

double fitted_fov(const HeadsetField &h, double margin_deg) {
    // X4's half-field reaches 0.1 degree past the headset's widest angle, so its field stays
    // inside X4's despite rounding: through SteamVR the mod declares the headset's own field,
    // and only where X4's covers it (issue #3).
    const double half = widest_deg(h) + margin_deg;
    const double fov = std::ceil(2.0 * half / kFovDegrees * 1e4) / 1e4;
    if (fov > kDefaultFov - 2.0 * kFitLeastDeg / kFovDegrees)
        return kDefaultFov;
    return std::max(fov, kFitFloorFov);
}

bool any_narrower(const std::vector<HeadsetField> &past) {
    for (const HeadsetField &h : past)
        if (fitted_fov(h) != kDefaultFov)
            return true;
    return false;
}

FovChoice choose_fov(const std::vector<HeadsetField> &past, const std::string &system,
                     double margin_deg) {
    FovChoice c;
    if (system.empty())
        return c;
    for (const HeadsetField &h : past)
        if (h.system == system) {
            c.fov = fitted_fov(h, margin_deg);
            c.widest = widest_deg(h);
            c.system = system;
            return c;
        }
    return c;
}

double fov_degrees(double fov) { return fov * kFovDegrees; }

} // namespace x4vr::launcher
