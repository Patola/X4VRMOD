#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
#
# Issue #6's race, made on demand: gamescope draws into its hidden desktop window before its
# SDL thread has shown it. On GNOME that frame got gamescope's Wayland connection closed
# ("wl_surface already has a buffer committed"): no window, no keyboard and mouse for X4. The
# fix (layer/x4vr_window_watch.hpp, PresentHold) holds gamescope's first present until
# SDL_ShowWindow has returned.
#
# gamescope runs vkcube here with the layer and the injector, and X4VR_TEST_SHOW_DELAY_MS holds
# the show back, as a slow SDL thread would:
#   - the fix, the show 800 ms late: the first present held about that long, then the window
#     shown, and no loop;
#   - the fix, a normal start: nothing held for long, no loop;
#   - X4VR_OLD_LAYER=<dir of a layer from before the fix>, the show late: frames go into the
#     window before it is shown -- the race itself, which KDE tolerates and GNOME refused.
#
# It opens gamescope windows on the desktop for a few seconds each, so it runs only with
# X4VR_TEST_GAMESCOPE=1, in a Wayland session with gamescope and vkcube; otherwise SKIP.
set -uo pipefail
CDPATH=
LC_ALL=C
export LC_ALL
cd "$(dirname "$0")/.." || exit 1
BUILD="${X4VR_BUILD:-build}"
case "$BUILD" in /*) ;; *) BUILD="$PWD/$BUILD" ;; esac
fail=0
ok()  { printf 'ok    %s\n' "$1"; }
bad() { printf 'FAIL  %s\n' "$1"; fail=1; }

[ "${X4VR_TEST_GAMESCOPE:-0}" = 1 ] || { echo "SKIP  X4VR_TEST_GAMESCOPE=1 not set: this opens windows on the desktop"; exit 0; }
[ -n "${WAYLAND_DISPLAY:-}" ] || { echo "SKIP  not a Wayland session"; exit 0; }
for c in gamescope vkcube; do
    command -v "$c" >/dev/null || { echo "SKIP  no $c"; exit 0; }
done
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT

# game <layer dir> <log> <delay ms or 0>: gamescope with vkcube for 6 s; sets out.
game() {
    out=$(env X4VR_TEST_SHOW_DELAY_MS="$3" VK_ADD_LAYER_PATH="$1" \
        VK_LOADER_LAYERS_ENABLE=VK_LAYER_X4VR_core LD_PRELOAD="$BUILD/injector/libx4vr_inject.so" \
        X4VR_LOG="$2" X4VR_VR=0 timeout -k 5 6 gamescope --backend sdl -b -w 1280 -h 640 \
        -W 1280 -H 640 -- vkcube 2>&1)
}
# gamescope's own lines: the process that held its show back or showed its window.
gs_lines() {
    local pid
    pid=$(grep -m1 -E "SDL_ShowWindow (held back|returned)" "$1" | grep -o 'pid [0-9]*')
    [ -n "$pid" ] && grep "$pid)" "$1"
}

game "$BUILD/layer" "$T/late.log" 800
g=$(gs_lines "$T/late.log")
held=$(sed -n 's/.*its first present held \([0-9]*\) ms.*/\1/p' <<<"$g")
if [ -n "$held" ] && [ "$held" -ge 600 ] && [ "$held" -le 1100 ] &&
    grep -q "SDL says SHOWN" <<<"$g" && ! grep -q "LOOP" <<<"$g"; then
    ok "the fix, the show 800 ms late: the first present held $held ms, the window shown, no loop"
else
    bad "the fix, the show late: held '${held:-not at all}'"
    grep -E "gamescope window: (its|SDL had|SDL hadn't|LOOP)" <<<"$g" | sed 's/^/        | /'
fi

game "$BUILD/layer" "$T/normal.log" 0
g=$(gs_lines "$T/normal.log")
held=$(sed -n 's/.*its first present held \([0-9]*\) ms.*/\1/p' <<<"$g")
if { grep -q "had shown it before its first present" <<<"$g" || [ "${held:-9999}" -le 200 ]; } &&
    grep -q "SDL says SHOWN" <<<"$g" && ! grep -q "LOOP\|hadn't shown" <<<"$g"; then
    ok "the fix, a normal start: ${held:+held $held ms}${held:-nothing held}, the window shown"
else
    bad "the fix, a normal start"
    grep -E "gamescope window: (its|SDL had|SDL hadn't|LOOP)" <<<"$g" | sed 's/^/        | /'
fi

if [ -n "${X4VR_OLD_LAYER:-}" ]; then
    game "$X4VR_OLD_LAYER" "$T/old.log" 800
    g=$(gs_lines "$T/old.log")
    # The swapchain gamescope made just after the show says how many presents the one before
    # had; with the show 800 ms late at 60 a second, most went in before it.
    n=$(sed -n 's/.*swapchain #3, .* the one before had \([0-9]*\) present(s).*/\1/p' <<<"$g")
    if [ -n "$n" ] && [ "$n" -ge 5 ]; then
        ok "control, the layer from before the fix: $n presents into the window around its late show"
    else
        bad "control, the old layer: '${n:-no count}' presents — the test cannot see the race"
    fi
fi

exit "$fail"
