// SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
//
// On foot the body is kept level (Patola, 2026-12-03; the first case of issue
// #1's list of places X4 takes the camera over).
//
// **Why it tilts.** On foot X4's view is the head (the camera's own rows, which
// head-look writes) composed with the body (the player object, which the mouse
// and the arrow keys turn). A conversation turns the body to face the NPC, and
// that includes pitching it: take 503 was left at -27 deg, take 504 at -13. The
// mouse's up/down is zeroed on foot ("head alone for pitch on foot", 2026-10-27),
// so nothing brought it back but the arrow keys: take 503 played on at -8.5 deg
// with the head tilted up 10-17 deg to make up for it. A tilted body tilts the
// whole world against the inner ear, and with the head turned sideways it reads
// as a roll -- the "leaned" camera.
//
// **What this does.** Whenever he is on foot with head-look writing, the
// pointer captured (relative mouse) and no conversation open, a body pitched
// more than kDeadbandDeg is brought back to level at kRateDegS, with mouse
// motion of our own (only y: the body's YAW, turned to face the NPC, stays as
// X4 left it -- "that part is ok"). Always, not only after conversations: the
// arrows' up/down ease back too, as the mouse's already does (his choice). While
// a conversation is open X4 keeps the view; it levels once the conversation ends.
//
// **The measurement.** GetCameraRotation reports the composed view's forward
// only (yaw, pitch; roll is dropped), and the forward alone fixes the body's
// pitch -- see body_pitch_deg. The composition order (head first, then body:
// C = H . B in X4's row convention) was chosen on takes 497, 503 and 504's
// camread samples: with it the body's pitch is flat while the head moves
// (correlation with head pitch ~0), with the other order it follows the head
// (+0.7 to +0.8).
//
// **Not trusted blindly.** After take 504's load X4's reading stayed frozen
// for 13 s on foot while the head moved; a loop believing it would have pushed
// the whole time and released it at once. So: Liveness says when the reading
// can be believed, a move is planned only from an estimate that held steady,
// each move is checked when it settles, and a move X4 did not follow ends it.
// The direction and the base step come from X4's own settings
// (invert_fp_mouse_pitch, sensitivity_fp_mouse_pitch: set_mouse), scaled from
// take 335's 0.1055 deg of pitch per count at 0.50; the step is then corrected
// within bounds by what each move achieved.
//
// **He comes first** (take 505). While he turns the view himself -- the keys
// bound to look up/down on foot, or the pad's right stick -- a move stops and
// teaches nothing; levelling resumes once he lets go and the view holds still.
// Take 505 learnt from moves his arrow presses had cut short: twice it took
// them for an inverted mouse, turned its sign, and threw the body 61 deg the
// wrong way. The sign is no longer learnt at all, and only a move he did not
// touch corrects the step.
#pragma once

#include <cmath>
#include <cstdint>

namespace x4vr::footlevel {

constexpr float kD2R = 0.01745329251994330f;
constexpr float kR2D = 57.29577951308232f;

// Below this the body's pitch axis is too close to the line of sight to be
// read: the head turned about 60 deg or more sideways while level.
constexpr float kMinObservable = 0.5f;
// The forward's height has two solutions, symmetric about an axis the head
// sets. With the head near level they are a body pitch and its mirror past the
// vertical (theta and 180 - theta), and only one is a body. With the head
// pitched well up or down AND turned, the mirror comes within reach: a body
// could be either. A body pitched further than this is not believed (X4's
// conversations left 27 at most), so a pose whose second solution is inside it
// is ambiguous and gives no estimate.
constexpr float kMaxBodyDeg = 70.f;

inline float wrap_pi(float a) {
    while (a > 3.14159265f)
        a -= 6.28318531f;
    while (a < -3.14159265f)
        a += 6.28318531f;
    return a;
}
inline float wrap180(float d) {
    while (d > 180.f)
        d -= 360.f;
    while (d < -180.f)
        d += 360.f;
    return d;
}

// The body's pitch (degrees, up positive) from X4's composed pitch (radians, as
// GetCameraRotation reports it) and the head's angles as written (head-look's
// convention: yaw positive LEFT, which rows_for negates). With psi_h = -head yaw
// and theta the pitches, the forward's y component gives
//
//   sin(theta_C) = sin(theta_h) cos(theta_b) + cos(psi_h) cos(theta_h) sin(theta_b)
//
// solved as rho cos(theta_b - phi) = sin(theta_C). False when unobservable,
// when both roots could be a body (kMaxBodyDeg), or when the reading cannot
// come from this head at any body pitch (a reading of something else).
inline bool body_pitch_deg(float x4_pitch_rad, float head_yaw_deg,
                           float head_pitch_deg, float *out) {
    const float psi = -head_yaw_deg * kD2R, th = head_pitch_deg * kD2R;
    const float a = std::sin(th), b = std::cos(psi) * std::cos(th);
    const float s = std::sin(x4_pitch_rad);
    const float rho = std::hypot(a, b);
    if (!(rho >= kMinObservable) || !std::isfinite(s))
        return false;
    float q = s / rho;
    if (q > 1.02f || q < -1.02f)
        return false;
    q = q > 1.f ? 1.f : (q < -1.f ? -1.f : q);
    const float phi = std::atan2(b, a);
    const float d = std::acos(q);
    const float c1 = wrap_pi(phi + d), c2 = wrap_pi(phi - d);
    const float near = std::fabs(c1) <= std::fabs(c2) ? c1 : c2;
    const float far = std::fabs(c1) <= std::fabs(c2) ? c2 : c1;
    if (std::fabs(far) * kR2D <= kMaxBodyDeg || std::fabs(near) * kR2D > kMaxBodyDeg)
        return false;
    *out = near * kR2D;
    return true;
}

// When X4's reading can be believed: it has changed within kLiveS, and it has
// not stood still for kStaleS while the head moved more than kStaleHeadDeg.
// Exact float compares on purpose: X4's reading is bit-identical while frozen,
// and a tracked head is never still to the last bit.
constexpr double kLiveS = 1.0;
constexpr double kStaleS = 0.25;
constexpr float kStaleHeadDeg = 0.5f;

struct Liveness {
    bool have = false;
    float yaw = 0.f, pitch = 0.f;           // X4's last reading
    float head_yaw = 0.f, head_pitch = 0.f; // the head's when it last changed
    double changed_at = 0.0;
    bool update(double now, float x4_yaw, float x4_pitch, float hy, float hp) {
        if (!have || x4_yaw != yaw || x4_pitch != pitch) {
            have = true;
            yaw = x4_yaw;
            pitch = x4_pitch;
            head_yaw = hy;
            head_pitch = hp;
            changed_at = now;
            return true;
        }
        if (now - changed_at > kLiveS)
            return false;
        const float moved = std::fabs(wrap180(hy - head_yaw)) + std::fabs(hp - head_pitch);
        return !(moved > kStaleHeadDeg && now - changed_at > kStaleS);
    }
};

// The tuning, as constants (the knob cleanup's batch 3 rule: no variable).
constexpr float kDeadbandDeg = 1.0f;      // a body within this of level is left alone
constexpr double kEntryS = 0.5;           // eligible this long before the first estimate
constexpr double kStableS = 0.3;          // the estimate held this long before a move...
constexpr float kStableRangeDeg = 0.75f;  // ...within this
constexpr float kRateDegS = 20.f;         // how fast the body is brought level
constexpr double kSettleS = 0.25;         // after a move, X4's reading given this long
constexpr float kGainDegPerCount = -0.1055f; // body pitch per +1 of mouse y (take 335)
constexpr int kMaxRounds = 4;             // moves in a row that may fall short
constexpr float kMaxMoveDeg = 60.f;       // one move never asks for more
constexpr float kOffLevelDeg = 3.0f;      // the scorer's "off level"
constexpr float kLearnDeg = 3.0f;         // a move smaller than this teaches nothing

enum class State { Idle, Moving, Settling, GaveUp };
enum class Event { None, Started, Settled, GaveUp, Aborted };

struct Input {
    double now = 0.0;
    bool eligible = false; // on foot, head-look writing, relative mouse, no conversation
    bool live = false;     // Liveness
    bool have = false;     // body_pitch_deg solved
    float body_deg = 0.f;
    bool player = false;   // he is turning the view's pitch himself (a look key, the pad)
};

struct Out {
    int dy = 0;         // mouse y to push this tick
    Event ev = Event::None;
    float a = 0.f, b = 0.f; // Started: from, by | Settled: at, moved | GaveUp: at, moved
    float of = 0.f;     // Settled/GaveUp: the move's own size
    double dur = 0.0;   // Started (or Settled with `again`): over how long
    int counts = 0;     // ...in how many counts
    bool again = false; // Settled: a further move started, by `by`
    float by = 0.f;
    bool yielded = false; // Aborted: because he turned the view himself
    bool wrong_way = false; // GaveUp: the body went the other way
};

struct Leveller {
    State state = State::Idle;
    double eligible_since = -1.0;
    // The window an estimate must hold steady over.
    double win_t0 = -1.0;
    float win_min = 0.f, win_max = 0.f;
    double win_sum = 0.0;
    int win_n = 0;
    // The move in progress.
    float start_deg = 0.f, planned_deg = 0.f;
    int counts_total = 0, counts_sent = 0;
    double move_t0 = 0.0, move_dur = 0.0, settle_until = 0.0;
    int rounds = 0;
    float base_gain = kGainDegPerCount; // from X4's settings (set_mouse)
    float gain = kGainDegPerCount;
    float gave_up_at = 0.f;
    // Off level (|estimate| > kOffLevelDeg while eligible and believed).
    double off_since = -1.0, last_t = -1.0;
    // The run's account.
    uint64_t moves = 0, settled = 0, give_ups = 0, aborted = 0, yields = 0;
    uint64_t counts_pushed = 0;
    double moved_deg = 0.0, off_s = 0.0, off_longest_s = 0.0;
    float worst_deg = 0.f;

    // X4's on-foot mouse pitch: inverted or not, and its sensitivity (0.50 is
    // what take 335 measured at). Resets the step to it.
    void set_mouse(bool invert, float sens) {
        if (!(sens > 0.01f && sens < 100.f))
            sens = 0.5f;
        base_gain = kGainDegPerCount * (sens / 0.5f) * (invert ? -1.f : 1.f);
        gain = base_gain;
    }
    void window_reset() {
        win_t0 = -1.0;
        win_n = 0;
        win_sum = 0.0;
    }
    // True when the estimates have held within kStableRangeDeg for kStableS;
    // *mean is their mean.
    bool window_add(double now, float v, float *mean) {
        if (win_n > 0) {
            const float lo = v < win_min ? v : win_min;
            const float hi = v > win_max ? v : win_max;
            if (hi - lo <= kStableRangeDeg) {
                win_min = lo;
                win_max = hi;
                win_sum += v;
                win_n++;
                *mean = (float)(win_sum / win_n);
                return now - win_t0 >= kStableS;
            }
        }
        // The first estimate, or one outside the range: the window starts here.
        win_t0 = now;
        win_min = win_max = v;
        win_sum = v;
        win_n = 1;
        return false;
    }
    void off_level_tick(double now, bool counted, float v) {
        const bool off = counted && std::fabs(v) > kOffLevelDeg;
        if (off) {
            if (off_since < 0.0)
                off_since = now;
            else if (last_t >= 0.0)
                off_s += now - last_t;
            if (now - off_since > off_longest_s)
                off_longest_s = now - off_since;
        } else {
            off_since = -1.0;
        }
        last_t = now;
    }
    void plan(double now, float mean, Out &o) {
        float by = -mean;
        if (by > kMaxMoveDeg)
            by = kMaxMoveDeg;
        if (by < -kMaxMoveDeg)
            by = -kMaxMoveDeg;
        start_deg = mean;
        planned_deg = by;
        counts_total = (int)std::lround(by / gain);
        counts_sent = 0;
        move_t0 = now;
        move_dur = std::fabs(by) / kRateDegS;
        if (move_dur < 0.05)
            move_dur = 0.05;
        state = State::Moving;
        moves++;
        moved_deg += std::fabs(by);
        if (std::fabs(mean) > worst_deg)
            worst_deg = std::fabs(mean);
        o.ev = Event::Started;
        o.a = mean;
        o.b = by;
        o.dur = move_dur;
        o.counts = counts_total;
    }
};

// One tick. Returns the mouse y to push now, and what happened.
inline Out step(Leveller &L, const Input &in) {
    Out o;
    // While he tilts the view himself it is his, not "off level".
    const bool counted = in.eligible && in.live && in.have && !in.player;
    L.off_level_tick(in.now, counted && L.eligible_since >= 0.0 &&
                                 in.now - L.eligible_since >= kEntryS,
                     in.body_deg);
    if (!in.eligible) {
        if (L.state == State::Moving) {
            L.aborted++;
            o.ev = Event::Aborted;
        }
        // Leaving (a conversation, a menu, the seat) re-arms a give-up too.
        L.state = State::Idle;
        L.rounds = 0;
        L.eligible_since = -1.0;
        L.window_reset();
        return o;
    }
    if (L.eligible_since < 0.0)
        L.eligible_since = in.now;
    if (in.player) {
        // He is turning the view: stop, learn nothing, start over once he
        // lets go and the view holds still.
        if (L.state == State::Moving) {
            L.aborted++;
            L.yields++;
            o.ev = Event::Aborted;
            o.yielded = true;
        }
        L.state = State::Idle;
        L.rounds = 0;
        L.window_reset();
        return o;
    }
    if (in.now - L.eligible_since < kEntryS)
        return o;

    if (L.state == State::Moving) {
        if (!in.live) {
            // The reading stopped answering mid-move: stop, believe nothing.
            L.aborted++;
            o.ev = Event::Aborted;
            L.state = State::Idle;
            L.rounds = 0;
            L.window_reset();
            return o;
        }
        double f = (in.now - L.move_t0) / L.move_dur;
        if (f > 1.0)
            f = 1.0;
        const int want = (int)std::lround(L.counts_total * f);
        o.dy = want - L.counts_sent;
        L.counts_sent = want;
        L.counts_pushed += (uint64_t)(o.dy < 0 ? -o.dy : o.dy);
        if (f >= 1.0) {
            L.state = State::Settling;
            L.settle_until = in.now + kSettleS;
            L.window_reset();
        }
        return o;
    }
    if (L.state == State::Settling && in.now < L.settle_until)
        return o;

    if (!(in.live && in.have)) {
        L.window_reset();
        return o;
    }
    float mean = 0.f;
    if (!L.window_add(in.now, in.body_deg, &mean))
        return o;
    L.window_reset();

    if (L.state == State::GaveUp) {
        // Re-armed when the body has moved well away from where it gave up
        // (another conversation, the arrows).
        if (std::fabs(mean - L.gave_up_at) > 2.f * kDeadbandDeg) {
            L.state = State::Idle;
            L.rounds = 0;
        } else {
            return o;
        }
    }
    if (L.state == State::Settling) {
        const float moved = mean - L.start_deg;
        const float ratio = L.planned_deg != 0.f ? moved / L.planned_deg : 0.f;
        L.settled++;
        o.of = L.planned_deg;
        if (std::fabs(L.planned_deg) < kLearnDeg) {
            // Too small to tell X4's response from the estimate's noise.
            o.ev = Event::Settled;
        } else if (ratio < 0.2f) {
            // A move he did not touch, and X4 did not follow it -- or went the
            // other way, against its own inversion setting. Stop pushing.
            L.state = State::GaveUp;
            L.gave_up_at = mean;
            L.give_ups++;
            o.ev = Event::GaveUp;
            o.wrong_way = ratio < 0.f;
            o.a = mean;
            o.b = moved;
            return o;
        } else {
            // The step, corrected by what this move achieved, kept within
            // half and twice what X4's settings give, with their sign.
            const float r = ratio < 0.5f ? 0.5f : (ratio > 2.f ? 2.f : ratio);
            const float lo = 0.5f * std::fabs(L.base_gain);
            const float hi = 2.f * std::fabs(L.base_gain);
            float mag = std::fabs(L.gain) * r;
            mag = mag < lo ? lo : (mag > hi ? hi : mag);
            L.gain = L.base_gain < 0.f ? -mag : mag;
            o.ev = Event::Settled;
        }
        o.a = mean;
        o.b = moved;
        if (std::fabs(mean) <= kDeadbandDeg) {
            L.state = State::Idle;
            L.rounds = 0;
            return o;
        }
        if (L.rounds >= kMaxRounds) {
            L.state = State::GaveUp;
            L.gave_up_at = mean;
            L.give_ups++;
            o.ev = Event::GaveUp;
            return o;
        }
        L.rounds++;
        Out next;
        L.plan(in.now, mean, next);
        o.again = true;
        o.by = next.b;
        o.dur = next.dur;
        o.counts = next.counts;
        return o;
    }
    // Idle.
    if (std::fabs(mean) > kDeadbandDeg) {
        L.rounds = 1;
        L.plan(in.now, mean, o);
    }
    return o;
}

} // namespace x4vr::footlevel
