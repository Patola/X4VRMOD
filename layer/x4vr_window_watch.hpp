// SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
//
// x4vr_window_watch.hpp -- issue #6: gamescope's window on the desktop, watched from inside
// gamescope's own process, where the layer is loaded too and otherwise leaves it alone.
//
// On GNOME the window sometimes never showed. With it went the keyboard and the mouse, which
// reach X4 only through it (a HOTAS still worked: X4 reads it directly). gamescope then made
// its window's swapchain anew about 35 times a second for the whole session, 8054 times in the
// first report, against 4 in a good start. gamescope 3.17 makes it anew whenever a present
// returns anything but VK_SUCCESS (VK_SUBOPTIMAL_KHR included, which Vulkan counts as a
// present that happened) or an acquire fails. Mesa's Wayland swapchain says suboptimal when
// the compositor's dma-buf hints for the window stop matching its buffers. Which of these
// it was, the logs couldn't say. This says it: for each new swapchain, what ended the one
// before (a present's result, an acquire's, or the window's size), and every 10 s, if
// anything happened, the counts. A loop gets one line of its own, for the bug report.
//
// Logic only: the layer feeds it from its swapchain, present and acquire hooks, and logs the
// lines it returns. tests/window_watch.cpp drives it as a good start and as the loop.
#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace x4vr {

inline std::string vk_result_text(VkResult r) {
    switch (r) {
    case VK_SUCCESS: return "VK_SUCCESS";
    case VK_SUBOPTIMAL_KHR: return "VK_SUBOPTIMAL_KHR";
    case VK_ERROR_OUT_OF_DATE_KHR: return "VK_ERROR_OUT_OF_DATE_KHR";
    case VK_ERROR_SURFACE_LOST_KHR: return "VK_ERROR_SURFACE_LOST_KHR";
    case VK_NOT_READY: return "VK_NOT_READY";
    case VK_TIMEOUT: return "VK_TIMEOUT";
    case VK_ERROR_DEVICE_LOST: return "VK_ERROR_DEVICE_LOST";
    case VK_ERROR_OUT_OF_HOST_MEMORY: return "VK_ERROR_OUT_OF_HOST_MEMORY";
    case VK_ERROR_OUT_OF_DEVICE_MEMORY: return "VK_ERROR_OUT_OF_DEVICE_MEMORY";
    case VK_ERROR_FULL_SCREEN_EXCLUSIVE_MODE_LOST_EXT:
        return "VK_ERROR_FULL_SCREEN_EXCLUSIVE_MODE_LOST_EXT";
    default: return "VkResult " + std::to_string((int)r);
    }
}

class WindowWatch {
  public:
    static constexpr int kDetailed = 12;    // swapchains told one by one
    static constexpr double kPeriod = 10.0; // seconds between the counts
    static constexpr uint64_t kLoop = 50;   // swapchains in a period: 5 a second

    // A new swapchain for the window, `w` x `h`, at `now` seconds.
    std::vector<std::string> created(uint32_t w, uint32_t h, double now) {
        std::vector<std::string> out;
        start(now);
        chains_++;
        period_chains_++;
        char why[256];
        if (chains_ == 1) {
            snprintf(why, sizeof why, "the first");
        } else {
            const bool resized = w != w_ || h != h_;
            std::string what;
            if (ended_ == kPresent)
                what = "its present " + std::to_string(ended_at_) + " returned " +
                       vk_result_text(ended_by_);
            else if (ended_ == kAcquire)
                what = "acquiring its image returned " + vk_result_text(ended_by_);
            Cause c = ended_;
            if (resized) {
                c = kResized;
                snprintf(why, sizeof why, "the window's size changed from %ux%u%s%s", w_, h_,
                         what.empty() ? "" : "; ", what.c_str());
            } else if (!what.empty()) {
                snprintf(why, sizeof why, "the one before, after %llu present(s): %s",
                         (unsigned long long)presents_, what.c_str());
            } else {
                c = kUnseen;
                snprintf(why, sizeof why,
                         "the one before had %llu present(s), none failed, and the same size",
                         (unsigned long long)presents_);
            }
            by_cause_[c]++;
        }
        if (chains_ <= (uint64_t)kDetailed) {
            char line[400];
            snprintf(line, sizeof line, "gamescope window: swapchain #%llu, %ux%u — %s",
                     (unsigned long long)chains_, w, h, why);
            out.push_back(line);
        }
        w_ = w;
        h_ = h;
        presents_ = 0;
        ended_ = kNone;
        period(now, out);
        return out;
    }

    // gamescope presented to it; `r` is what vkQueuePresentKHR returned.
    std::vector<std::string> presented(VkResult r, double now) {
        std::vector<std::string> out;
        start(now);
        presents_++;
        results_[slot(r)]++;
        if (r != VK_SUCCESS) {
            ended_ = kPresent;
            ended_by_ = r;
            ended_at_ = presents_;
        }
        period(now, out);
        return out;
    }

    // gamescope acquired an image of it. gamescope takes VK_SUBOPTIMAL_KHR here.
    void acquired(VkResult r) {
        acquires_++; // all of them: the count says the hook is in gamescope's path at all
        if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) {
            ended_ = kAcquire;
            ended_by_ = r;
            acquire_failed_++;
        }
    }

    uint64_t chains() const { return chains_; }
    bool loop_said() const { return loop_said_; }

  private:
    enum Cause { kNone, kPresent, kAcquire, kResized, kUnseen, kCauses };
    enum { kOk, kSuboptimal, kOutOfDate, kOther, kSlots };
    static int slot(VkResult r) {
        return r == VK_SUCCESS ? kOk
               : r == VK_SUBOPTIMAL_KHR ? kSuboptimal
               : r == VK_ERROR_OUT_OF_DATE_KHR ? kOutOfDate
                                                : kOther;
    }

    void start(double now) {
        if (period_start_ < 0.0)
            period_start_ = now;
    }

    // The counts once a period is over, if the window had anything happen to it.
    void period(double now, std::vector<std::string> &out) {
        const double span = now - period_start_;
        if (span < kPeriod)
            return;
        const uint64_t bad = results_[kSuboptimal] + results_[kOutOfDate] + results_[kOther];
        if (period_chains_ || bad || acquire_failed_) {
            char line[640];
            snprintf(line, sizeof line,
                     "gamescope window (%.0f s): %llu swapchain(s) made, %.1f a second, now "
                     "%ux%u; why: a present %llu, an acquire %llu, the size %llu, nothing "
                     "seen %llu; presents: %llu VK_SUCCESS, %llu VK_SUBOPTIMAL_KHR, %llu "
                     "VK_ERROR_OUT_OF_DATE_KHR, %llu other; acquires %llu, %llu failed",
                     span, (unsigned long long)period_chains_, period_chains_ / span, w_, h_,
                     (unsigned long long)by_cause_[kPresent],
                     (unsigned long long)by_cause_[kAcquire],
                     (unsigned long long)by_cause_[kResized],
                     (unsigned long long)by_cause_[kUnseen],
                     (unsigned long long)results_[kOk],
                     (unsigned long long)results_[kSuboptimal],
                     (unsigned long long)results_[kOutOfDate],
                     (unsigned long long)results_[kOther],
                     (unsigned long long)acquires_, (unsigned long long)acquire_failed_);
            out.push_back(line);
        }
        if (period_chains_ >= kLoop && !loop_said_) {
            loop_said_ = true;
            char line[400];
            snprintf(line, sizeof line,
                     "gamescope window: LOOP — its swapchain was made %llu times in %.0f s. "
                     "The window may never show on the desktop, and then the keyboard and "
                     "the mouse, which reach X4 only through it, don't (issue #6)",
                     (unsigned long long)period_chains_, span);
            out.push_back(line);
        }
        period_start_ = now;
        period_chains_ = 0;
        acquires_ = 0;
        acquire_failed_ = 0;
        for (auto &c : by_cause_)
            c = 0;
        for (auto &r : results_)
            r = 0;
    }

    uint64_t chains_ = 0;
    uint32_t w_ = 0, h_ = 0;
    uint64_t presents_ = 0; // on the swapchain now
    Cause ended_ = kNone;   // what failed on it last
    VkResult ended_by_ = VK_SUCCESS;
    uint64_t ended_at_ = 0;

    double period_start_ = -1.0;
    uint64_t period_chains_ = 0;
    uint64_t by_cause_[kCauses] = {};
    uint64_t results_[kSlots] = {};
    uint64_t acquires_ = 0, acquire_failed_ = 0;
    bool loop_said_ = false;
};

// Issue #6's fix, B: gamescope's presents to its window held until SDL has shown it.
//
// The reports' gamescope output named the cause: `xdg_wm_base#47: error 4: wl_surface@42
// already has a buffer committed`, then `Wayland display connection closed by server`.
// gamescope 3.17 makes its desktop window hidden and shows it from its SDL thread when the
// game's window appears; its paint thread can present a frame into the window first. Under
// SDL3's Wayland (sdl2-compat) a hidden window's surface has no role, SDL_ShowWindow makes
// one, and making one for a surface that already holds a frame is a protocol error. GNOME
// closed the connection; the window never showed, and every present after it failed. One
// start in two, about 3 s in, where the good starts showed the window.
//
// So the layer, in gamescope's process, holds a present to the window until the injector
// has seen SDL_ShowWindow return (Shared::host_window_shown), and gives up after kTimeout,
// presenting as before and holding nothing again: gamescope's paint thread is never held
// longer than that, once. Only the first show: gamescope hides the window when the game
// goes, and holding at the end could only delay its exit.
struct PresentHold {
    static constexpr double kTimeout = 2.0; // seconds
    enum class Outcome { AlreadyShown, Shown, TimedOut };

    // `shown()` reads the flag, `now()` the clock in seconds, `nap()` sleeps briefly.
    // `held` is how long it waited.
    template <class Shown, class Now, class Nap>
    static Outcome wait(Shown shown, Now now, Nap nap, double *held) {
        const double t0 = now();
        *held = 0.0;
        if (shown())
            return Outcome::AlreadyShown;
        for (;;) {
            nap();
            *held = now() - t0;
            if (shown())
                return Outcome::Shown;
            if (*held >= kTimeout)
                return Outcome::TimedOut;
        }
    }
};

} // namespace x4vr
