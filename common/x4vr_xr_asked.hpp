// SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
//
// x4vr_xr_asked.hpp -- the runtime's Vulkan extension lists, asked by `x4vrmod run` before
// X4 starts and handed to the layer. Apart from x4vr_xr.hpp so the launcher's core, which
// builds without the OpenXR headers, shares the variables' names and format with the layer.
#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

namespace x4vr {
namespace xr {

// Extension names as OpenXR gives them: space-separated in a single buffer.
inline bool split_names(const char *s, std::vector<std::string> &out) {
    out.clear();
    if (!s)
        return false;
    std::string cur;
    for (; *s; s++) {
        if (*s == ' ') {
            if (!cur.empty())
                out.push_back(cur);
            cur.clear();
        } else {
            cur += *s;
        }
    }
    if (!cur.empty())
        out.push_back(cur);
    return true;
}

// ------------------------------------- the two lists, asked before X4 starts
//
// Issue #7 (Debian 13, SteamVR): X4 hung for good, with no window, in the first of
// x4vr_xr.hpp's vk_instance_extensions and vk_device_extensions. The layer asked both from
// inside X4's own vkCreateInstance and vkCreateDevice, because their answers go into those
// create-infos. SteamVR answers the instance one by creating a Vulkan instance of its own,
// on the same thread. The Vulkan loader holds its
// global lock across the whole of vkCreateInstance, the layers included, and until
// Khronos's 5ee27b30c0 (February 2026, first released in 1.4.345) that lock was a plain
// mutex: the inner vkCreateInstance waits for a lock its own thread holds, before any layer
// is reached. Debian 13 ships 1.4.309. Loaders from 1.4.345 on take it again and go on, as
// on every machine this was developed on. vkCreateDevice holds the same lock.
//
// So `x4vrmod run` asks both in a process of its own (`probe xr --vulkan`), where nothing
// holds the loader's lock, and hands the answers to the layer in three variables: the
// runtime that answered, and the two lists, space-separated as OpenXR gives them. The
// layer uses them only if the runtime it opened has that same name. They are what the
// runtime said, not a setting: an empty list is an answer (it needs none).
constexpr char kAskedOfEnv[] = "X4VR_VK_EXTENSIONS_FROM";
constexpr char kAskedInstanceEnv[] = "X4VR_VK_INSTANCE_EXTENSIONS";
constexpr char kAskedDeviceEnv[] = "X4VR_VK_DEVICE_EXTENSIONS";

struct AskedLists {
    bool present = false; // all three variables set
    std::string from;     // the runtime's name, as xrGetInstanceProperties gives it
    std::vector<std::string> instance, device;
};

inline AskedLists asked_lists_from_env() {
    AskedLists a;
    const char *from = getenv(kAskedOfEnv);
    const char *inst = getenv(kAskedInstanceEnv);
    const char *dev = getenv(kAskedDeviceEnv);
    if (!from || !*from || !inst || !dev)
        return a;
    a.from = from;
    split_names(inst, a.instance);
    split_names(dev, a.device);
    a.present = true;
    return a;
}

inline std::string join_names(const std::vector<std::string> &names) {
    std::string s;
    for (const auto &n : names) {
        if (!s.empty())
            s += ' ';
        s += n;
    }
    return s;
}

// The loader whose lock a runtime can take again from inside vkCreateInstance: 1.4.345 and
// later (5ee27b30c0, "Use recursive mutexes to fix deadlocks in loader"). `version` is what
// vkEnumerateInstanceVersion returns, which is the loader's own; 0 = not known.
inline bool loader_lock_reentrant(uint32_t version) {
    return version >= VK_MAKE_API_VERSION(0, 1, 4, 345);
}

} // namespace xr
} // namespace x4vr
