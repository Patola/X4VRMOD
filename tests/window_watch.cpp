// SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
//
// layer/x4vr_window_watch.hpp (issue #6): gamescope's window as the reporter's good start had
// it (four swapchains, one for the size GNOME gave it) and as his two failures did (made anew
// about 35 times a second for minutes), driven through what the layer feeds it. Self-checking.
#include <cstdio>
#include <string>
#include <vector>

#include "../layer/x4vr_window_watch.hpp"

using x4vr::WindowWatch;

static int g_fail = 0;
static void check(bool ok, const std::string &what) {
    printf("%s  %s\n", ok ? "ok   " : "FAIL ", what.c_str());
    if (!ok)
        g_fail++;
}

struct Log {
    std::vector<std::string> lines;
    void add(const std::vector<std::string> &v) { lines.insert(lines.end(), v.begin(), v.end()); }
    int count(const std::string &s) const {
        int n = 0;
        for (const auto &l : lines)
            n += l.find(s) != std::string::npos;
        return n;
    }
    std::string first(const std::string &s) const {
        for (const auto &l : lines)
            if (l.find(s) != std::string::npos)
                return l;
        return "";
    }
};

// gamescope's frames at 60 a second from `t0` to `t1`, each acquiring and presenting with `r`.
static void frames(WindowWatch &w, Log &log, double t0, double t1, VkResult r) {
    for (double t = t0; t < t1; t += 1.0 / 60.0) {
        w.acquired(VK_SUCCESS);
        log.add(w.presented(r, t));
    }
}

// gamescope 3.17's loop: a present that isn't VK_SUCCESS, a new swapchain, `rate` a second.
static void loop(WindowWatch &w, Log &log, double t0, double t1, double rate, VkResult r,
                 uint32_t wd, uint32_t ht) {
    for (double t = t0; t < t1; t += 1.0 / rate) {
        w.acquired(VK_SUCCESS);
        log.add(w.presented(r, t));
        log.add(w.created(wd, ht, t + 0.001));
    }
}

int main() {
    {
        // The good start: two at 5440x2720 (one after an out-of-date present), then GNOME's
        // 2560x1408, then twenty quiet seconds.
        WindowWatch w;
        Log log;
        log.add(w.created(5440, 2720, 0.0));
        frames(w, log, 0.0, 0.09, VK_SUCCESS);
        log.add(w.presented(VK_ERROR_OUT_OF_DATE_KHR, 0.09));
        log.add(w.created(5440, 2720, 0.091));
        frames(w, log, 0.1, 3.0, VK_SUCCESS);
        log.add(w.presented(VK_SUBOPTIMAL_KHR, 3.0));
        log.add(w.created(2560, 1408, 3.17));
        frames(w, log, 3.2, 30.0, VK_SUCCESS);
        check(log.count("gamescope window: swapchain #") == 3, "good start: three told one by one");
        check(log.first("swapchain #2").find("its present 7 returned VK_ERROR_OUT_OF_DATE_KHR") !=
                  std::string::npos,
              "...the second ended by an out-of-date present, its seventh (six frames before it): " +
                  log.first("swapchain #2"));
        check(log.first("swapchain #3").find("size changed from 5440x2720") != std::string::npos &&
                  log.first("swapchain #3").find("VK_SUBOPTIMAL_KHR") != std::string::npos,
              "...the third for GNOME's size, the suboptimal present said too");
        check(log.first("gamescope window (").find("acquires 590, 0 failed") != std::string::npos,
              "...every acquire counted, so the hook shows it is in the path");
        check(log.count("gamescope window (") == 1 &&
                  log.first("gamescope window (").find("3 swapchain(s) made") != std::string::npos,
              "...one count at 10 s, and none after quiet periods: " + log.first("gamescope window ("));
        check(log.count("LOOP") == 0, "...no loop");
    }
    {
        // The failure: suboptimal at every present, 35 swapchains a second for 30.5 s.
        WindowWatch w;
        Log log;
        log.add(w.created(4800, 2400, 0.0));
        loop(w, log, 0.01, 30.5, 35.0, VK_SUBOPTIMAL_KHR, 4800, 2400);
        check(log.count("gamescope window: swapchain #") == WindowWatch::kDetailed,
              "loop: only the first twelve told one by one");
        check(log.first("swapchain #5").find("after 1 present(s): its present 1 returned "
                                             "VK_SUBOPTIMAL_KHR") != std::string::npos,
              "...each ended by its one suboptimal present: " + log.first("swapchain #5"));
        check(log.count("gamescope window (") == 3, "...a count every 10 s");
        const std::string c = log.first("gamescope window (");
        check(c.find("a present 35") != std::string::npos &&
                  c.find("VK_SUBOPTIMAL_KHR") != std::string::npos &&
                  c.find(", 35.") != std::string::npos && c.find(" a second") != std::string::npos,
              "...which names the present and the rate: " + c);
        check(log.count("gamescope window: LOOP") == 1, "...and the loop, once: " + log.first("LOOP"));
    }
    {
        // An acquire that fails ends it as surely (gamescope 3.17's acquire_next_image).
        WindowWatch w;
        Log log;
        log.add(w.created(5440, 2720, 0.0));
        frames(w, log, 0.0, 0.5, VK_SUCCESS);
        w.acquired(VK_ERROR_OUT_OF_DATE_KHR);
        log.add(w.created(5440, 2720, 0.6));
        check(log.first("swapchain #2").find("acquiring its image returned "
                                             "VK_ERROR_OUT_OF_DATE_KHR") != std::string::npos,
              "a failed acquire: named as the end: " + log.first("swapchain #2"));
        w.acquired(VK_SUBOPTIMAL_KHR);
        log.add(w.created(5440, 2720, 0.7));
        check(log.first("swapchain #3").find("none failed") != std::string::npos,
              "...a suboptimal acquire is not a failure there (gamescope takes it): " +
                  log.first("swapchain #3"));
    }
    {
        // The threshold, both sides: 49 in a period is not the loop, 50 is.
        for (int n : {49, 50}) {
            WindowWatch w;
            Log log;
            log.add(w.created(4800, 2400, 0.0));
            for (int i = 1; i < n; i++) {
                log.add(w.presented(VK_SUBOPTIMAL_KHR, i * 0.1));
                log.add(w.created(4800, 2400, i * 0.1 + 0.001));
            }
            log.add(w.presented(VK_SUCCESS, 10.5));
            check(log.count("LOOP") == (n >= 50 ? 1 : 0),
                  std::to_string(n) + " swapchains in a period: " + (n >= 50 ? "the loop" : "no loop"));
        }
    }
    {
        // The fix's hold (PresentHold): a fake clock that each nap moves 1 ms, a flag set at
        // `show` seconds (never, if negative).
        using x4vr::PresentHold;
        auto run = [](double show, int *naps) {
            double t = 0.0;
            *naps = 0;
            double held = -1.0;
            const auto out = PresentHold::wait([&] { return show >= 0.0 && t >= show; },
                                               [&] { return t; },
                                               [&] {
                                                   t += 0.001;
                                                   ++*naps;
                                               },
                                               &held);
            return std::make_pair(out, held);
        };
        int naps = 0;
        auto r = run(0.0, &naps);
        check(r.first == PresentHold::Outcome::AlreadyShown && r.second == 0.0 && naps == 0,
              "hold: shown before the first present, nothing held");
        r = run(0.3, &naps);
        check(r.first == PresentHold::Outcome::Shown && r.second >= 0.3 && r.second < 0.302,
              "hold: shown 0.3 s on, held until then: " + std::to_string(r.second));
        r = run(-1.0, &naps);
        check(r.first == PresentHold::Outcome::TimedOut &&
                  r.second >= PresentHold::kTimeout && r.second < PresentHold::kTimeout + 0.002 &&
                  naps <= 2002,
              "hold: never shown, it gives up at the timeout: " + std::to_string(r.second));
        r = run(1.9995, &naps);
        check(r.first == PresentHold::Outcome::Shown,
              "hold: shown just inside the timeout still counts as shown");
    }
    printf(g_fail ? "%d case(s) FAILED\n" : "all cases passed\n", g_fail);
    return g_fail ? 1 : 0;
}
