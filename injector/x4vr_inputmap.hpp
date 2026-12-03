// SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
//
// x4vr_inputmap.hpp — X4's inputmap.xml, forked and rebound for head-look.
//
// #33 drives X4's own free-look from the head pose. X4 gates free-look behind
// a held state, `INPUT_STATE_CAMERA_MOUSELOOK`, bound by default to
// shift+middle-mouse, and takes the look itself from two relative ranges:
//
//   <state id="INPUT_STATE_CAMERA_MOUSELOOK" source="INPUT_SOURCE_MOUSEBUTTONS"
//          code="INPUT_MOUSEBUTTON_MIDDLE_SHIFT"/>
//   <range id="INPUT_RANGE_MOUSELOOK_YAW"  source="INPUT_SOURCE_MOUSEAXES" .../>
//   <range id="INPUT_RANGE_MOUSELOOK_PITCH" source="INPUT_SOURCE_MOUSEAXES" .../>
//
// We rebind only the *state*, and only to a key nothing else can produce. The
// ranges stay on the mouse axes, because that is the channel we feed.
//
// **Why a rebind rather than synthesising shift+middle-mouse.** Patola's
// objection, and it is correct: those go through X4's own binding interpreter,
// where shift is half the standard combos and middle-mouse is zoom. Holding
// them for a session would corrupt every one of those. A binding X4 knows but
// no keyboard can emit collides with nothing.
//
// **Why HOLD and not toggle="1".** X4 honours `toggle="1"` even on bindings its
// UI does not offer it for, and latched free-look does work — the view stops
// recentring entirely. But the latch *desynchronises*: measured in-game, after
// a save reload X4's input state still reads ON while the camera has stopped
// listening, and it takes an off/on cycle to recover. Same for the loot magnet.
// A latch that silently stops working is the worst failure available here,
// because our integrator keeps counting and the view jumps by the whole
// accumulated error when it re-syncs.
//
// A held key is self-healing by construction: re-assert it every frame and
// after a reload X4 simply sees it held again. Note the two are **mutually
// exclusive** — re-asserting a `toggle="1"` binding every frame would flip it
// on and off forever — which is why the rewrite below emits no `toggle`
// attribute and strips any that was there.
#pragma once

#include <cctype>
#include <cstdlib>
#include <cstring>
#include <string>

namespace x4vr {

// The key head-look holds. F13-F15 are in X4's keycode vocabulary (confirmed
// by reading the 584 INPUT_KEYCODE_* strings out of the X4 binary) and absent
// from the shipped inputmap. No physical keyboard has them, so the player
// cannot press one by accident and we never have to share it.
//
// Deliberately a *plain* key. X4 encodes modifier combinations as their own
// codes -- INPUT_KEYCODE_J_CONTROL, INPUT_MOUSEBUTTON_MIDDLE_SHIFT -- so
// picking one of those would mean holding the modifier too, which is the exact
// problem the rebind exists to avoid.
inline const char *headlook_code() { return "INPUT_KEYCODE_F13"; }

// True if `path`'s basename is inputmap.xml or inputmap_<N>.xml. X4 keeps five
// numbered profiles alongside the active one and we do not know from here
// which it will read, so all of them are served.
inline bool is_x4_inputmap(const char *path) {
    if (!path)
        return false;
    const char *slash = strrchr(path, '/');
    const char *base = slash ? slash + 1 : path;
    if (strncmp(base, "inputmap", 8) != 0)
        return false;
    const char *p = base + 8;
    if (*p == '_') {
        p++;
        if (!isdigit((unsigned char)*p))
            return false;
        while (isdigit((unsigned char)*p))
            p++;
    }
    return strcmp(p, ".xml") == 0;
}

// .../inputmap.xml -> .../inputmap-x4vrmod.xml (and inputmap_2-x4vrmod.xml).
// Must not itself satisfy is_x4_inputmap(), or serving it would recurse.
inline std::string inputmap_profile_path(const char *path) {
    std::string p = path ? path : "";
    const size_t dot = p.rfind(".xml");
    if (dot == std::string::npos)
        return {};
    p.replace(dot, 4, "-x4vrmod.xml");
    return p;
}

// Rewrite every binding of `id` to exactly ONE hold binding on source/code.
// Returns how many bindings were found; 0 means nothing was changed.
//
// **Every** binding, not the first. X4's format aliases freely -- in Patola's
// own file INPUT_STATE_LOOTMAGNET and INPUT_STATE_MATCH_SPEED each appear
// twice, on different sources -- and first-match on an aliased binding is a
// mistake this project has already made more than once. A leftover alias would
// leave the original shift+middle-mouse path live alongside ours.
//
// The replacement is built from scratch rather than edited in place, so any
// `toggle="1"` on the original is dropped. That matters concretely: the
// experiment that settled the design left one on CAMERA_MOUSELOOK in the
// player's file, and inheriting it would invert the semantics we just chose.
inline int set_binding(std::string &xml, const char *id, const char *source,
                       const char *code, std::string *old_desc = nullptr) {
    const std::string needle = std::string("id=\"") + id + "\"";
    int found = 0;
    size_t pos = 0;
    while (true) {
        const size_t at = xml.find(needle, pos);
        if (at == std::string::npos)
            break;
        const size_t start = xml.rfind('<', at);
        const size_t end = xml.find("/>", at);
        if (start == std::string::npos || end == std::string::npos)
            break;
        // Guard against a non-self-closing element: if another tag opens
        // before this one closes, we are not looking at what we think.
        const size_t next_open = xml.find('<', at);
        if (next_open != std::string::npos && next_open < end)
            break;
        const size_t stop = end + 2;

        if (found == 0) {
            size_t n = start + 1;
            while (n < xml.size() && !isspace((unsigned char)xml[n]))
                n++;
            const std::string tag = xml.substr(start + 1, n - start - 1);
            if (old_desc)
                *old_desc = xml.substr(start, stop - start);
            const std::string repl = "<" + tag + " id=\"" + id +
                                     "\" source=\"" + source + "\" code=\"" +
                                     code + "\"/>";
            xml.replace(start, stop - start, repl);
            pos = start + repl.size();
        } else {
            // Drop the alias with its indentation and line break, so the file
            // stays well-formed and exactly one binding survives.
            size_t from = start;
            while (from > 0 && (xml[from - 1] == ' ' || xml[from - 1] == '\t'))
                from--;
            size_t to = stop;
            if (to < xml.size() && xml[to] == '\r')
                to++;
            if (to < xml.size() && xml[to] == '\n')
                to++;
            xml.erase(from, to - from);
            pos = from;
        }
        found++;
    }
    return found;
}

// The one rewrite head-look needs. Separate from set_binding so the policy --
// which binding, which key, hold not toggle -- lives in one place and the
// mechanism stays general.
inline int bind_headlook(std::string &xml, std::string *old_desc = nullptr) {
    return set_binding(xml, "INPUT_STATE_CAMERA_MOUSELOOK",
                       "INPUT_SOURCE_KEYBOARD", headlook_code(), old_desc);
}

// ---- on foot: what turns the body's pitch (x4vr_footlevel.hpp) -------------
//
// The leveller pushes mouse y of its own, so it needs what X4 does with mouse
// y on foot: `invert_fp_mouse_pitch` and `sensitivity_fp_mouse_pitch`, params
// of this same file. Take 505 learnt the sign from its own moves instead, and
// Patola's arrow presses during them taught it the wrong one twice. And it
// must step aside while he looks up or down himself: the keys bound to
// INPUT_STATE_FP_LOOK_UP/DOWN (the arrows by default).
struct FpLook {
    bool have_invert = false, invert = false;
    bool have_sens = false;
    float sens = 0.5f;          // take 335's gain was measured at 0.50
    int keys[8] = {};           // SDL scancodes of the keyboard look keys
    int nkeys = 0;
    int unmapped = 0;           // keyboard look bindings with a key not in the table
};

// SDL scancode for an X4 key name (INPUT_KEYCODE_ stripped, modifier suffixes
// too), or -1. Letters, digits, arrows, the keypad, the page keys and F1-F12:
// what a look binding plausibly uses.
inline int sdl_scancode_of_x4_key(std::string k) {
    for (const char *suf : {"_SHIFT_CONTROL", "_CONTROL", "_SHIFT", "_ALT"}) {
        const size_t n = strlen(suf);
        if (k.size() > n && k.compare(k.size() - n, n, suf) == 0) {
            k.erase(k.size() - n);
            break;
        }
    }
    if (k.size() == 1 && k[0] >= 'A' && k[0] <= 'Z')
        return 4 + (k[0] - 'A');
    if (k.size() == 1 && k[0] >= '1' && k[0] <= '9')
        return 30 + (k[0] - '1');
    if (k == "0")
        return 39;
    struct Named {
        const char *name;
        int sc;
    };
    static const Named named[] = {
        {"UP", 82},     {"DOWN", 81},   {"LEFT", 80},     {"RIGHT", 79},
        {"PRIOR", 75},  {"NEXT", 78},   {"HOME", 74},     {"END", 77},
        {"INSERT", 73}, {"DELETE", 76}, {"NUMPAD0", 98},  {"SPACE", 44},
    };
    for (const Named &n : named)
        if (k == n.name)
            return n.sc;
    if (k.size() == 7 && k.compare(0, 6, "NUMPAD") == 0 && k[6] >= '1' && k[6] <= '9')
        return 89 + (k[6] - '1');
    if (k.size() >= 2 && k[0] == 'F' && isdigit((unsigned char)k[1])) {
        const int f = atoi(k.c_str() + 1);
        if (f >= 1 && f <= 12)
            return 58 + (f - 1);
    }
    return -1;
}

// The value of attribute `name` inside the tag [tag, end), or "".
inline std::string xml_attr(const std::string &xml, size_t tag, size_t end, const char *name) {
    const std::string key = std::string(" ") + name + "=\"";
    const size_t a = xml.find(key, tag);
    if (a == std::string::npos || a >= end)
        return "";
    const size_t v = a + key.size();
    const size_t q = xml.find('"', v);
    if (q == std::string::npos || q > end)
        return "";
    return xml.substr(v, q - v);
}

inline FpLook read_fp_look(const std::string &xml) {
    FpLook f;
    size_t pos = 0;
    while ((pos = xml.find('<', pos)) != std::string::npos) {
        const size_t end = xml.find('>', pos);
        if (end == std::string::npos)
            break;
        if (xml.compare(pos, 7, "<param ") == 0) {
            const std::string name = xml_attr(xml, pos, end, "name");
            const std::string val = xml_attr(xml, pos, end, "value");
            if (name == "invert_fp_mouse_pitch" && !val.empty()) {
                f.have_invert = true;
                f.invert = val == "true" || val == "1";
            } else if (name == "sensitivity_fp_mouse_pitch" && !val.empty()) {
                const float v = (float)atof(val.c_str());
                if (v > 0.f && v < 100.f) {
                    f.have_sens = true;
                    f.sens = v;
                }
            }
        } else if (xml.compare(pos, 7, "<state ") == 0) {
            const std::string id = xml_attr(xml, pos, end, "id");
            if ((id == "INPUT_STATE_FP_LOOK_UP" || id == "INPUT_STATE_FP_LOOK_DOWN") &&
                xml_attr(xml, pos, end, "source") == "INPUT_SOURCE_KEYBOARD") {
                const std::string code = xml_attr(xml, pos, end, "code");
                const int sc = code.compare(0, 14, "INPUT_KEYCODE_") == 0
                                   ? sdl_scancode_of_x4_key(code.substr(14))
                                   : -1;
                if (sc < 0) {
                    f.unmapped++;
                } else {
                    bool dup = false;
                    for (int i = 0; i < f.nkeys; i++)
                        dup = dup || f.keys[i] == sc;
                    if (!dup && f.nkeys < 8)
                        f.keys[f.nkeys++] = sc;
                }
            }
        }
        pos = end + 1;
    }
    return f;
}

} // namespace x4vr
