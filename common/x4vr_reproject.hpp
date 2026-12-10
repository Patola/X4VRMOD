// SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
//
// x4vr_reproject.hpp -- issue #3: when the mod turns each picture to the head itself.
//
// X4 renders uncapped and irregularly, and at each headset frame the mod hands over the newest
// picture it has, rendered from a head pose a varying 0-2 refreshes old. The mod declares that
// pose with it, and a runtime or headset that reprojects turns the picture to where the head is
// when it is shown: WiVRn, Monado, and SteamVR's streamed headsets (the Steam Frame and Steam
// Link, which reproject in the headset). SteamVR driving a headset itself doesn't: a Reverb G2
// through its WMR driver showed nothing of a declared pose turned 5 degrees (2026-12-09, the
// Frame showed it plainly), and head turns hitched while X4's own output was smooth.
//
// There the mod does that step itself: at every headset frame it redraws the newest picture
// turned from the pose it was rendered from to the head's pose for that frame's display, and
// declares that pose. Where a runtime does reproject, the declared pose then matches the
// picture and it has nothing left to correct, so a wrong guess costs only the redraw.
//
// X4VR_SELF_REPROJECT: unset or `auto`, the rule below; `on` or `off`, always or never (tests).
#pragma once

#include <cstring>
#include <string>

namespace x4vr {
namespace reproject {

enum class Mode { Auto, On, Off };

inline Mode mode_from(const char *v) {
    if (!v || !*v || !strcmp(v, "auto"))
        return Mode::Auto;
    if (!strcmp(v, "on") || !strcmp(v, "1"))
        return Mode::On;
    if (!strcmp(v, "off") || !strcmp(v, "0"))
        return Mode::Off;
    return Mode::Auto;
}

// SteamVR's system name is "SteamVR/OpenXR : <driver>": `cv` the Steam Frame and Steam Link
// (vrlink), `oculus` a Quest through Steam Link, `alvr` ALVR -- all streamed, reprojected in the
// headset from the declared pose. Anything else under SteamVR is driven by SteamVR's own
// compositor: the G2's "Windows Mixed Reality (holographic)", an Index's lighthouse driver.
inline std::string steamvr_driver(const char *system_name) {
    const char *p = system_name ? strstr(system_name, " : ") : nullptr;
    return p ? std::string(p + 3) : std::string();
}

inline bool streamed_driver(const std::string &d) {
    return d == "cv" || d == "oculus" || d == "alvr" || d.rfind("cv ", 0) == 0;
}

struct Decision {
    bool on = false;
    std::string why;
};

inline Decision decide(Mode m, const char *runtime_name, const char *system_name) {
    const bool steamvr = runtime_name && strncmp(runtime_name, "SteamVR", 7) == 0;
    const std::string drv = steamvr_driver(system_name);
    Decision d;
    if (m == Mode::On) {
        d.on = true;
        d.why = "X4VR_SELF_REPROJECT=on";
    } else if (m == Mode::Off) {
        d.why = "X4VR_SELF_REPROJECT=off";
    } else if (!steamvr) {
        d.why = std::string("the runtime (") + (runtime_name ? runtime_name : "?") +
                ") turns the picture by its declared pose";
    } else if (drv.empty()) {
        d.why = "SteamVR, but its system name names no driver; left to SteamVR";
    } else if (streamed_driver(drv)) {
        d.why = "SteamVR streaming to the headset (" + drv +
                "), which turns the picture by its declared pose";
    } else {
        d.on = true;
        d.why = "SteamVR driving the headset itself (" + drv +
                "), whose compositor doesn't turn the picture by its declared pose";
    }
    return d;
}

} // namespace reproject
} // namespace x4vr
