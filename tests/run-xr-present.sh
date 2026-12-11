#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
#
# X4 presenting into a VR session, through the loading panel: tests/xr_present.cpp against a real
# runtime, Monado's, with its null compositor and simulated headset (which moves, so the picture
# has turns to follow) -- no display, no headset. Each case gets a service of its own, in a
# private XDG_RUNTIME_DIR, so a WiVRn or Monado the player has running is never touched. SKIP
# without monado-service or a session.
#
# Take 516 (2026-12-10): self-reprojection forced on, and the loading panel stood all session --
# its gate counted runtime releases, which self-reprojection makes only once the panel is down.
#   left alone: X4VR_SELF_REPROJECT unset, so off on Monado as on every runtime that turns the
#               picture itself: the panel comes down, X4's pictures are released as before, and
#               nothing of self-reprojection runs.
#   forced on:  the panel comes down, and every headset frame after it is a redraw.
# X4VR_OLD_LAYER=<dir of a layer build from before the fix> adds the control that must FAIL:
# forced on, its panel never comes down.
set -uo pipefail
CDPATH=
LC_ALL=C
export LC_ALL
cd "$(dirname "$0")/.." || exit 1
BUILD="${X4VR_BUILD:-build}"
BIN="$BUILD/tests/x4vr_test_xr_present"
fail=0
ok()  { printf 'ok    %s\n' "$1"; }
bad() { printf 'FAIL  %s\n' "$1"; fail=1; }

[ -x "$BIN" ] || { echo "FAIL  $BIN not built"; exit 1; }
SERVICE=$(command -v monado-service) || { echo "SKIP  no monado-service"; exit 0; }
JSON=""
for j in /usr/share/openxr/1/openxr_monado.json /usr/local/share/openxr/1/openxr_monado.json; do
    [ -f "$j" ] && { JSON=$j; break; }
done
[ -n "$JSON" ] || { echo "SKIP  no openxr_monado.json"; exit 0; }

tmp=$(mktemp -d)
svc=""
stop_service() {
    [ -n "$svc" ] || return 0
    kill "$svc" 2>/dev/null
    for _ in $(seq 30); do kill -0 "$svc" 2>/dev/null || break; sleep 0.1; done
    kill -0 "$svc" 2>/dev/null && kill -9 "$svc" 2>/dev/null
    wait "$svc" 2>/dev/null
    svc=""
}
cleanup() {
    stop_service
    rm -rf "$tmp"
}
trap cleanup EXIT

# run <name> <layer dir> [VAR=value...]: a fresh service, the program, its output in $out and its
# log in $tmp/<name>.log.
run() {
    local name="$1" layer="$2"
    shift 2
    mkdir -m 700 "$tmp/run-$name"
    XDG_RUNTIME_DIR="$tmp/run-$name" XRT_COMPOSITOR_NULL=1 SIMULATED_ENABLE=1 XRT_NO_STDIN=1 \
        "$SERVICE" >"$tmp/service-$name.log" 2>&1 &
    svc=$!
    for _ in $(seq 100); do
        [ -S "$tmp/run-$name/monado_comp_ipc" ] && break
        kill -0 "$svc" 2>/dev/null || break
        sleep 0.1
    done
    if [ ! -S "$tmp/run-$name/monado_comp_ipc" ]; then
        out="SKIP monado-service did not come up: $(tail -1 "$tmp/service-$name.log")"
        stop_service
        return
    fi
    out=$(env XDG_RUNTIME_DIR="$tmp/run-$name" XR_RUNTIME_JSON="$JSON" VK_ADD_LAYER_PATH="$layer" \
        VK_LOADER_LAYERS_ENABLE=VK_LAYER_X4VR_core X4VR_VR=1 X4VR_SBS=1 X4VR_STEREO=1 X4VR_MV=1 \
        X4VR_SBS_LAYERS=2 X4VR_SBS_RIGHT_LAYER=1 X4VR_RES=256x256 X4VR_W=512 X4VR_H=256 \
        X4VR_LOG="$tmp/$name.log" "$@" timeout -k 5 60 "$BIN" 256 20 2>&1 | grep -E '^(test|SKIP|FAIL)')
    stop_service
}
# field <log> <regex with one group>: the first match's group, or empty.
field() { sed -nE "s/.*$2.*/\1/p" "$1" | head -1; }

# --- left alone ----------------------------------------------------------------------------
run alone "$BUILD/layer"
if grep -q '^SKIP' <<<"$out"; then
    grep '^SKIP' <<<"$out" | sed 's/^SKIP /SKIP  /'
    exit 0
fi
L="$tmp/alone.log"
rel=$(field "$L" 'vr copy \(final\): .* released=([0-9]+)')
if grep -q "reproject: off — the runtime (Monado" "$L" && grep -q "panel down after" <<<"$out" &&
    ! grep -q "reproject (final)" "$L" && ! grep -q "copyring: ON for self-reprojection" "$L" &&
    [ "${rel:-0}" -ge 20 ]; then
    ok "left alone: off on Monado, the panel came down, $rel pictures released as before, no redraw"
else
    bad "left alone: $(grep -E '^(test|FAIL)' <<<"$out" | tail -1); released ${rel:-none}"
    grep -E "reproject|loading panel:|copyring: ON" "$L" | head -4 | cut -c1-160 | sed 's/^/        | /'
fi

# --- forced on -----------------------------------------------------------------------------
run on "$BUILD/layer" X4VR_SELF_REPROJECT=on
L="$tmp/on.log"
red=$(field "$L" 'reproject \(final\): ([0-9]+) headset frame')
miss=$(field "$L" 'reproject \(final\): .*; ([0-9]+) frame\(s\) without a redraw')
rel=$(field "$L" 'vr copy \(final\): .* released=([0-9]+)')
if grep -q "reproject: ON" "$L" && grep -q "panel down after" <<<"$out"; then
    ok "forced on: the panel came down ($(sed -nE 's/^test: (panel down after [0-9.]+ s).*/\1/p' <<<"$out"))"
else
    bad "forced on: $(grep -E '^(test|FAIL)' <<<"$out" | tail -1) — take 516's defect"
    grep -E "reproject:|loading panel:" "$L" | head -3 | cut -c1-160 | sed 's/^/        | /'
fi
if [ "${red:-0}" -ge 20 ] && [ "$((${miss:-1} * 100))" -le "$((${red:-0} + ${miss:-0}))" ] &&
    [ "${rel:-0}" = "$red" ]; then
    ok "forced on: $red headset frames redrawn, $miss without a redraw, each release a redraw"
else
    bad "forced on: ${red:-no} headset frames redrawn, ${miss:-?} without, ${rel:-?} released"
    grep -E "reproject \(final|vr copy \(final" "$L" | cut -c1-200 | sed 's/^/        | /'
fi

if [ -n "${X4VR_OLD_LAYER:-}" ]; then
    run old "$X4VR_OLD_LAYER" X4VR_SELF_REPROJECT=on
    if grep -q '^SKIP' <<<"$out"; then
        bad "control, old layer: no session ran, so it shows nothing"
    elif grep -q "never came down" <<<"$out"; then
        ok "control, old layer: the panel never came down, as in take 516"
    else
        bad "control, old layer: $(tail -1 <<<"$out") — the test cannot see the defect"
    fi
fi

exit "$fail"
