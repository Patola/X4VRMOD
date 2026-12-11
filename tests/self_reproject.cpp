// SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
//
// common/x4vr_reproject.hpp (issue #3): which headsets the mod turns each picture for itself.
// The point of the rule is what it leaves alone: every runtime and headset that already turns
// the picture by its declared pose -- the names here are the ones real sessions reported.
// Self-checking.
#include <cstdio>
#include <string>

#include "../common/x4vr_reproject.hpp"

using namespace x4vr::reproject;

static int g_fail = 0;
static void check(bool ok, const std::string &what) {
    printf("%s  %s\n", ok ? "ok   " : "FAIL ", what.c_str());
    if (!ok)
        g_fail++;
}

int main() {
    const Mode a = Mode::Auto;
    // Left alone: as every take and tester's session so far ran, apart from the G2's.
    struct Off {
        const char *rt, *sys, *who;
    } off[] = {
        {"SteamVR/OpenXR", "SteamVR/OpenXR : cv", "the Steam Frame through SteamVR (vrlink)"},
        {"SteamVR/OpenXR in Meta compatibility mode", "SteamVR/OpenXR : oculus",
         "a Quest 3 through Steam Link"},
        {"SteamVR/OpenXR", "SteamVR/OpenXR : alvr", "ALVR"},
        {"WiVRn", "SteamVR/OpenXR : cv on WiVRn", "the Steam Frame through WiVRn"},
        {"WiVRn", "Meta Quest 3 on WiVRn", "a Quest 3 through WiVRn"},
        {"Monado(XRT) by Collabora et al 'v25.1.0'", "Monado: HP Reverb Virtual Reality Headset G2",
         "a Reverb G2 through Monado"},
        {"SteamVR/OpenXR", "SteamVR/OpenXR", "SteamVR naming no driver"},
        // SteamVR's other direct drivers: not shown to have the G2's quirk (2026-12-11).
        {"SteamVR/OpenXR", "SteamVR/OpenXR : lighthouse", "an Index or a Vive (lighthouse)"},
        {"SteamVR/OpenXR", "SteamVR/OpenXR : null", "SteamVR's null driver"},
        {nullptr, nullptr, "no runtime"},
    };
    for (const Off &o : off)
        check(!decide(a, o.rt, o.sys).on, std::string("auto, left alone: ") + o.who + " — " +
                                              decide(a, o.rt, o.sys).why);
    // Turned by the mod: SteamVR's Windows Mixed Reality driver only, as ShotBotv13's G2 names it.
    check(decide(a, "SteamVR/OpenXR", "SteamVR/OpenXR : Windows Mixed Reality (holographic)").on,
          "auto, turned by the mod: a Reverb G2 through SteamVR's WMR driver");
    check(decide(a, "SteamVR/OpenXR", "SteamVR/OpenXR : Windows Mixed Reality").on,
          "auto, turned by the mod: the WMR driver without its suffix");
    // The variable, both ways, wins over the rule.
    check(decide(mode_from("on"), "WiVRn", "Meta Quest 3 on WiVRn").on &&
              !decide(mode_from("off"), "SteamVR/OpenXR",
                      "SteamVR/OpenXR : Windows Mixed Reality (holographic)")
                   .on,
          "X4VR_SELF_REPROJECT=on and off win over the rule");
    check(mode_from(nullptr) == Mode::Auto && mode_from("") == Mode::Auto &&
              mode_from("auto") == Mode::Auto && mode_from("1") == Mode::On &&
              mode_from("0") == Mode::Off && mode_from("bogus") == Mode::Auto,
          "the variable's values; anything else is auto");
    printf(g_fail ? "%d case(s) FAILED\n" : "all cases passed\n", g_fail);
    return g_fail ? 1 : 0;
}
