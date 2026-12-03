// SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
//
// On foot the body is kept level (x4vr_footlevel.hpp). X4's view is built here
// with the full matrix composition in X4's convention (rows_for's), not with the
// header's formula, and a simulated body takes the mouse with X4's lag.
// Self-checking.
#include <cmath>
#include <cstdio>
#include <deque>

#include "../injector/x4vr_footlevel.hpp"

using namespace x4vr::footlevel;

static int g_fail = 0;
static void check(bool ok, const char *what) {
    printf("%s  %s\n", ok ? "ok   " : "FAIL ", what);
    if (!ok)
        g_fail++;
}

// X4's rows for (psi, theta) as GetCameraRotation reports them (x4vr_camwrite.hpp).
struct M3 {
    double m[3][3];
};
static M3 rows(double psi, double th) {
    const double cy = std::cos(psi), sy = std::sin(psi), cp = std::cos(th), sp = std::sin(th);
    return {{{cy, 0, -sy}, {-sy * sp, cp, -cy * sp}, {sy * cp, sp, cy * cp}}};
}
static M3 mul(const M3 &a, const M3 &b) {
    M3 r{};
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            for (int k = 0; k < 3; k++)
                r.m[i][j] += a.m[i][k] * b.m[k][j];
    return r;
}
// X4's composed reading on foot: the head (head-look's yaw negated, pitch) then
// the body. Returns (yaw, pitch) in radians as GetCameraRotation would.
static void x4_reading(double head_yaw_deg, double head_pitch_deg, double body_yaw_deg,
                       double body_pitch_deg, bool wrong_order, float *yaw, float *pitch) {
    const M3 h = rows(-head_yaw_deg * kD2R, head_pitch_deg * kD2R);
    const M3 b = rows(body_yaw_deg * kD2R, body_pitch_deg * kD2R);
    const M3 c = wrong_order ? mul(b, h) : mul(h, b);
    *yaw = (float)std::atan2(c.m[2][0], c.m[2][2]);
    *pitch = (float)std::asin(c.m[2][1]);
}

// ---- the simulated X4 -------------------------------------------------------
struct Plant {
    double body = 0.0, body_yaw = 37.0; // degrees
    double gain = kGainDegPerCount;     // X4's real response per count
    int lag = 3;                        // ticks before a push shows
    bool ignores = false;               // X4 does not follow our motion
    bool frozen = false;                // X4's reading stops updating
    float fy = 0.f, fp = 0.f;           // the frozen reading
    std::deque<int> queue;
    void push(int dy) {
        queue.push_back(dy);
    }
    void tick() {
        while ((int)queue.size() > lag) {
            if (!ignores)
                body += gain * queue.front();
            queue.pop_front();
        }
    }
};

struct Run {
    int pushes = 0;           // ticks that pushed
    long counts = 0;          // |dy| summed
    double first_push_t = -1; // seconds
    double level_at = -1;     // first time |body| < 1 after the start
    double body_end = 0;
    double body_yaw_end = 0;
    bool gave_up_wrong_way = false;
    Leveller L;
};

// No hands on the look keys.
static bool nobody(double, Plant &) { return false; }

// 60 Hz ticks for `secs`; the head sways; `eligible(t)` says when levelling may
// act; `player(t, plant)` is his own looking: it moves the body itself and says
// whether a look key (or the stick) is held this tick.
template <class Eligible, class Head, class Player = bool (*)(double, Plant &)>
static Run simulate(Plant &p, double secs, Eligible eligible, Head head,
                    Player player = nobody, bool invert_setting = false,
                    float sens_setting = 0.5f) {
    Run r;
    r.L.set_mouse(invert_setting, sens_setting);
    Liveness live;
    for (int i = 0; i <= (int)(secs * 60); i++) {
        const double t = i / 60.0;
        const bool held = player(t, p);
        p.tick();
        double hy = 0, hp = 0;
        head(t, &hy, &hp);
        float ry = 0, rpch = 0;
        if (p.frozen) {
            ry = p.fy;
            rpch = p.fp;
        } else {
            x4_reading(hy, hp, p.body_yaw, p.body, false, &ry, &rpch);
        }
        Input in;
        in.now = t;
        in.eligible = eligible(t);
        in.live = live.update(t, ry, rpch, (float)hy, (float)hp);
        float b = 0.f;
        in.have = body_pitch_deg(rpch, (float)hy, (float)hp, &b);
        in.body_deg = b;
        in.player = held;
        const Out o = step(r.L, in);
        if (o.ev == Event::GaveUp)
            r.gave_up_wrong_way = o.wrong_way;
        if (o.dy) {
            r.pushes++;
            r.counts += o.dy < 0 ? -o.dy : o.dy;
            if (r.first_push_t < 0)
                r.first_push_t = t;
        }
        // Every tick, zero too: X4's lag is in frames, not in our pushes.
        p.push(o.dy);
        if (r.level_at < 0 && std::fabs(p.body) < 1.0)
            r.level_at = t;
    }
    r.body_end = p.body;
    r.body_yaw_end = p.body_yaw;
    return r;
}
static void sway(double t, double *hy, double *hp) {
    *hy = 25.0 * std::sin(t * 1.3);
    *hp = -10.0 + 12.0 * std::sin(t * 0.7);
}
static void still(double, double *hy, double *hp) {
    *hy = 4.0;
    *hp = -6.0;
}
static auto always = [](double) { return true; };

int main() {
    // ---- the measurement ------------------------------------------------
    {
        // Everywhere: an answer is right or absent, never wrong.
        double worst = 0;
        int solved = 0, total = 0;
        for (int hy = -55; hy <= 55; hy += 5)
            for (int hp = -60; hp <= 60; hp += 10)
                for (int bp = -40; bp <= 40; bp += 5) {
                    float ry, rp, b;
                    x4_reading(hy, hp, 120.0, bp, false, &ry, &rp);
                    total++;
                    if (!body_pitch_deg(rp, (float)hy, (float)hp, &b))
                        continue;
                    solved++;
                    worst = std::fmax(worst, std::fabs(b - bp));
                }
        char msg[200];
        snprintf(msg, sizeof msg,
                 "the body's pitch from X4's reading: %d of %d grid points answered, worst "
                 "error %.4f deg (head yaw +-55, pitch +-60, body +-40)",
                 solved, total, worst);
        check(worst < 0.02, msg);
        // Where a head usually is, always answered.
        int miss = 0, n = 0;
        for (int hy = -40; hy <= 40; hy += 5)
            for (int hp = -30; hp <= 30; hp += 5)
                for (int bp = -30; bp <= 30; bp += 5) {
                    float ry, rp, b;
                    x4_reading(hy, hp, -75.0, bp, false, &ry, &rp);
                    n++;
                    if (!body_pitch_deg(rp, (float)hy, (float)hp, &b) || std::fabs(b - bp) > 0.02)
                        miss++;
                }
        snprintf(msg, sizeof msg,
                 "...and with the head within 40 deg sideways and 30 up or down, a body within "
                 "30: %d of %d answered right", n - miss, n);
        check(miss == 0, msg);
        // The other order must NOT be solved by it: the test can tell them apart.
        double wrong = 0;
        for (int hy = -55; hy <= 55; hy += 5)
            for (int bp = -30; bp <= 30; bp += 10) {
                float ry, rp, b;
                x4_reading(hy, -20.0, 0.0, bp, true, &ry, &rp);
                if (body_pitch_deg(rp, (float)hy, -20.f, &b))
                    wrong = std::fmax(wrong, std::fabs(b - bp));
            }
        snprintf(msg, sizeof msg,
                 "control: the body applied first is misread (by up to %.1f deg) — the "
                 "order is what the solve encodes", wrong);
        check(wrong > 3.0, msg);
        float b = 0;
        float ry, rp;
        x4_reading(90.0, 0.0, 0.0, -12.0, false, &ry, &rp);
        check(!body_pitch_deg(rp, 90.f, 0.f, &b),
              "the head 90 deg sideways and level: the body's pitch is not observable");
        check(!body_pitch_deg(NAN, 0.f, 0.f, &b), "a non-finite reading: nothing");
        check(!body_pitch_deg(1.2f, 55.f, 0.f, &b),
              "a reading no body pitch can give with this head (69 deg up, the head 55 "
              "sideways): nothing");
    }
    // ---- liveness ---------------------------------------------------------
    {
        Liveness lv;
        bool ok = lv.update(0.0, 1.f, 0.1f, 0.f, 0.f);
        ok = ok && lv.update(0.1, 1.f, 0.1f, 2.f, 0.f);   // head moved, within 0.25 s
        const bool stale = !lv.update(0.4, 1.f, 0.1f, 3.f, 0.f);
        check(ok && stale, "X4's reading still while the head moved 3 deg for 0.4 s: not believed");
        Liveness lv2;
        lv2.update(0.0, 1.f, 0.1f, 0.f, 0.f);
        const bool held = lv2.update(0.6, 1.f, 0.1f, 0.1f, 0.f);
        const bool expired = !lv2.update(1.2, 1.f, 0.1f, 0.1f, 0.f);
        check(held && expired,
              "still head, still reading: believed for 1 s, not after (a frozen reading must "
              "show itself by changing)");
    }
    // ---- the leveller -----------------------------------------------------
    {
        // A conversation leaves the body at -13 deg: closed at 2 s.
        Plant p;
        p.body = -13.0;
        auto conv = [](double t) { return t >= 2.0; };
        Run r = simulate(p, 8.0, conv, sway);
        char msg[240];
        snprintf(msg, sizeof msg,
                 "-13 deg after a conversation: level (%.2f deg) %.2f s after it closed, in %llu "
                 "move(s), first push at %.2f s",
                 r.body_end, r.level_at - 2.0, (unsigned long long)r.L.moves, r.first_push_t);
        check(std::fabs(r.body_end) < 0.3 && r.level_at > 2.0 && r.level_at < 4.0 &&
                  r.first_push_t >= 2.0 + kEntryS,
              msg);
        check(std::fabs(r.body_yaw_end - 37.0) < 1e-9, "the body's yaw is left as X4 put it");
        snprintf(msg, sizeof msg, "the scorer's measure: off level %.2f s at most (under 5)",
                 r.L.off_longest_s);
        check(r.L.off_longest_s < 5.0 && r.L.off_longest_s > 0.2, msg);
    }
    {
        Plant p;
        p.body = -27.0;
        Run r = simulate(p, 10.0, [](double) { return false; }, sway);
        check(r.pushes == 0 && p.body == -27.0,
              "while a conversation is open (not eligible): nothing pushed, X4 keeps the view");
    }
    {
        Plant p;
        p.body = -27.0;
        Run r = simulate(p, 6.0, always, sway);
        char msg[200];
        snprintf(msg, sizeof msg, "-27 deg (take 503): level, %.2f deg, by %.2f s",
                 r.body_end, r.level_at);
        check(std::fabs(r.body_end) < 0.3 && r.level_at < 3.5, msg);
    }
    {
        Plant p;
        p.body = 0.8;
        Run r = simulate(p, 5.0, always, sway);
        check(r.pushes == 0, "0.8 deg, inside the dead band: left alone");
    }
    {
        // Take 504 after its load: X4's reading frozen while the head moves.
        Plant p;
        p.body = -10.0;
        p.frozen = true;
        x4_reading(0.0, 0.0, 37.0, 0.0, false, &p.fy, &p.fp);
        Run r = simulate(p, 15.0, always, sway);
        check(r.pushes == 0, "X4's reading frozen while the head moves (take 504's load): "
                             "nothing pushed");
    }
    {
        Plant p;
        p.body = -12.0;
        p.ignores = true;
        Run r = simulate(p, 10.0, always, sway);
        char msg[200];
        snprintf(msg, sizeof msg,
                 "X4 ignores our motion: one move (%ld count(s)), then it gives up; off level "
                 "%.1f s, which the scorer FAILs", r.counts, r.L.off_longest_s);
        check(r.L.moves == 1 && r.L.give_ups == 1 && r.counts < 200 &&
                  r.L.off_longest_s > 5.0,
              msg);
    }
    {
        // X4's setting says inverted, and it is: levelled the right way at once.
        Plant p;
        p.body = -12.0;
        p.gain = -kGainDegPerCount;
        Run r = simulate(p, 10.0, always, sway, nobody, true, 0.5f);
        char msg[200];
        snprintf(msg, sizeof msg,
                 "invert_fp_mouse_pitch true: level (%.2f deg) in %llu move(s), never the "
                 "wrong way", r.body_end, (unsigned long long)r.L.moves);
        check(std::fabs(r.body_end) < 0.3 && r.L.moves == 1 && r.L.give_ups == 0, msg);
    }
    {
        // The setting says not inverted but X4 is (changed in-game, unread):
        // one move the wrong way, then it stops -- never a second.
        Plant p;
        p.body = -12.0;
        p.gain = -kGainDegPerCount;
        Run r = simulate(p, 10.0, always, sway);
        char msg[200];
        snprintf(msg, sizeof msg,
                 "the setting wrong about inversion: one move the wrong way (body %.1f), "
                 "then it gives up, the other way said", r.body_end);
        check(r.L.moves == 1 && r.L.give_ups == 1 && r.gave_up_wrong_way &&
                  std::fabs(r.body_end + 24.0) < 1.0,
              msg);
    }
    {
        // Sensitivity 1.0: X4 moves twice as far per count; the setting says so.
        Plant p;
        p.body = -15.0;
        p.gain = kGainDegPerCount * 2.0;
        Run r = simulate(p, 8.0, always, sway, nobody, false, 1.0f);
        char msg[160];
        snprintf(msg, sizeof msg,
                 "sensitivity_fp_mouse_pitch 1.0: level (%.2f deg) in %llu move(s)",
                 r.body_end, (unsigned long long)r.L.moves);
        check(std::fabs(r.body_end) < 0.3 && r.L.moves == 1, msg);
    }
    {
        // Take 505: levelling from -18.6, and he taps the down arrow during the
        // move and again while it settles. Each press: the body down 5 deg.
        Plant p;
        p.body = -18.6;
        auto taps = [](double t, Plant &pl) {
            for (double at : {1.30, 1.60, 2.20, 2.45}) {
                if (t >= at && t < at + 0.08) {
                    pl.body -= 5.0 / (0.08 * 60.0);
                    return true;
                }
            }
            return false;
        };
        Run r = simulate(p, 10.0, always, sway, taps);
        char msg[240];
        snprintf(msg, sizeof msg,
                 "take 505: arrow taps during a move and its settle — it steps aside (%llu "
                 "yield(s)), learns nothing wrong (step %.4f), then levels (%.2f deg), no "
                 "give-up",
                 (unsigned long long)r.L.yields, r.L.gain, r.body_end);
        check(r.L.yields >= 1 && r.L.give_ups == 0 && std::fabs(r.body_end) < 0.3 &&
                  r.L.gain < 0.f,
              msg);
    }
    {
        // Holding the key: nothing pushed while it is held, levelled after.
        Plant p;
        bool pushed_while_held = false;
        Leveller L;
        L.set_mouse(false, 0.5f);
        Liveness live;
        for (int i = 0; i <= 8 * 60; i++) {
            const double t = i / 60.0;
            const bool held = t >= 1.0 && t < 2.5;
            if (held)
                p.body += 30.0 / 60.0; // looking up at 30 deg/s
            p.tick();
            double hy, hp;
            sway(t, &hy, &hp);
            float ry, rp;
            x4_reading(hy, hp, p.body_yaw, p.body, false, &ry, &rp);
            Input in;
            in.now = t;
            in.eligible = true;
            in.live = live.update(t, ry, rp, (float)hy, (float)hp);
            float b = 0.f;
            in.have = body_pitch_deg(rp, (float)hy, (float)hp, &b);
            in.body_deg = b;
            in.player = held;
            const Out o = step(L, in);
            if (o.dy && held)
                pushed_while_held = true;
            p.push(o.dy);
        }
        char msg[160];
        snprintf(msg, sizeof msg,
                 "holding look-up for 1.5 s: nothing pushed while held, level after (%.2f "
                 "deg); not counted off level while his (%.1f s)",
                 p.body, L.off_longest_s);
        check(!pushed_while_held && std::fabs(p.body) < 0.3 && L.off_longest_s < 5.0, msg);
    }
    for (double k : {0.5, 1.5, 2.0}) {
        // X4 answering differently from what its sensitivity setting gives:
        // within the step's bounds, levelled.
        Plant p;
        p.body = -15.0;
        p.gain = kGainDegPerCount * k;
        Run r = simulate(p, 12.0, always, sway);
        char msg[200];
        snprintf(msg, sizeof msg,
                 "X4 %.1fx what its setting gives: level at %.2f deg in %llu move(s), no "
                 "give-up",
                 k, r.body_end, (unsigned long long)r.L.moves);
        check(std::fabs(r.body_end) < kDeadbandDeg && r.L.give_ups == 0 &&
                  r.L.moves <= (uint64_t)kMaxRounds,
              msg);
    }
    {
        // 3x: past the step's bound (2x). Each move overshoots by half; it
        // closes in, never diverges, and after its rounds it stops -- a
        // give-up the scorer FAILs, which is how a wrong model gets reported.
        Plant p;
        p.body = -15.0;
        p.gain = kGainDegPerCount * 3.0;
        Run r = simulate(p, 12.0, always, sway);
        char msg[200];
        snprintf(msg, sizeof msg,
                 "X4 3.0x what its setting gives (past the 2x bound): closes in to %.2f deg "
                 "from -15, never diverging, then stops after %d rounds (%llu give-up)",
                 r.body_end, kMaxRounds, (unsigned long long)r.L.give_ups);
        check(std::fabs(r.body_end) < 5.0 && r.L.give_ups == 1 && r.L.moves == (uint64_t)kMaxRounds,
              msg);
    }
    {
        // The arrows pitch him +10 at 3 s, while eligible: eased back.
        Plant p;
        Liveness live;
        Leveller L;
        bool pushed_before = false;
        for (int i = 0; i <= 8 * 60; i++) {
            const double t = i / 60.0;
            if (i == 3 * 60)
                p.body += 10.0;
            p.tick();
            double hy, hp;
            sway(t, &hy, &hp);
            float ry, rp;
            x4_reading(hy, hp, p.body_yaw, p.body, false, &ry, &rp);
            Input in;
            in.now = t;
            in.eligible = true;
            in.live = live.update(t, ry, rp, (float)hy, (float)hp);
            float b;
            in.have = body_pitch_deg(rp, (float)hy, (float)hp, &b);
            in.body_deg = b;
            const Out o = step(L, in);
            if (o.dy && t < 3.0)
                pushed_before = true;
            p.push(o.dy);
        }
        check(!pushed_before && std::fabs(p.body) < kDeadbandDeg,
              "the arrows tilt him 10 deg while on foot: eased back to level");
    }
    {
        Plant p;
        p.body = -12.0;
        Run r = simulate(p, 5.0, always, [](double, double *hy, double *hp) {
            *hy = 88.0;
            *hp = 0.0;
        });
        check(r.pushes == 0, "the head turned 88 deg sideways: unobservable, nothing pushed");
    }
    {
        // Eligibility drops mid-move (a conversation starts): the move stops.
        Plant p;
        p.body = -40.0;
        Run r = simulate(p, 3.0, [](double t) { return t < 1.2; }, still);
        check(r.L.aborted == 1 && r.pushes > 0,
              "a conversation opening mid-move: the move stops there");
    }
    printf(g_fail ? "%d case(s) FAILED\n" : "all cases passed\n", g_fail);
    return g_fail ? 1 : 0;
}
