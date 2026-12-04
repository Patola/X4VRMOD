#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
#
# Issue #7: the runtime's Vulkan extension lists, asked by `x4vrmod run` before X4 starts and
# handed to the layer, which on a Vulkan loader older than 1.4.345 must not ask the runtime
# from inside X4's vkCreateInstance: SteamVR answers by creating a Vulkan instance of its own,
# and the loader's lock, not yet re-entrant, hangs X4 there for good (common/x4vr_xr_asked.hpp).
#
# 1. `x4vrmod run` hands the lists over: a fake home and a fake X4 that prints them, against
#    Monado's null compositor and simulated headset in a private XDG_RUNTIME_DIR (as
#    tests/run-xr-exit.sh).
# 2. The layer's choice, in tests/xr_exit.cpp (a program named X4 with a session, twenty
#    frames, then a normal quit) on the same Monado: the lists used when they name the runtime,
#    asked inside otherwise. With X4VR_OLD_VULKAN_LOADER=<dir holding an old libvulkan.so.1>
#    (e.g. 1.4.309 built from Khronos's tag), the old loader too: no lists, no runtime opened.
#    Monado answers without touching Vulkan, so it shows the choices, not the hang.
# 3. The hang itself, with X4VR_TEST_STEAMVR=<SteamVR's steamxr_linux64.json>, SteamVR running
#    and a headset on it, and the old loader: the fixed layer gets its twenty frames and quits;
#    X4VR_OLD_LAYER=<dir of a layer from before the fix> is the control that must hang.
#
# SKIPs what it can't run: no monado-service, no old loader, no SteamVR asked for.
# X4VR_KEEP_LOGS=1 keeps the layer's logs and says where.
set -uo pipefail
CDPATH=
LC_ALL=C
export LC_ALL
cd "$(dirname "$0")/.." || exit 1
BUILD="${X4VR_BUILD:-build}"
case "$BUILD" in /*) ;; *) BUILD="$PWD/$BUILD" ;; esac
CLI="$BUILD/launcher/x4vrmod"
BIN="$BUILD/tests/x4vr_test_xr_exit"
LAYER="$BUILD/layer"
OLD="${X4VR_OLD_VULKAN_LOADER:-}"
fail=0
ok()   { printf 'ok    %s\n' "$1"; }
bad()  { printf 'FAIL  %s\n' "$1"; fail=1; }
skip() { printf 'skip  %s\n' "$1"; }

for f in "$CLI" "$BIN"; do
    [ -x "$f" ] || { echo "FAIL  $f not built"; exit 1; }
done
if [ -n "$OLD" ]; then
    [ -e "$OLD/libvulkan.so.1" ] || { echo "FAIL  no libvulkan.so.1 in X4VR_OLD_VULKAN_LOADER=$OLD"; exit 1; }
    ov=$(LD_LIBRARY_PATH="$OLD" vulkaninfo --summary 2>/dev/null | sed -n 's/.*Vulkan Instance Version: //p')
    case "$ov" in
        1.4.3[0-3]? | 1.4.34[0-4] | 1.3.* | 1.2.*) ;;
        *) echo "FAIL  X4VR_OLD_VULKAN_LOADER is version '${ov:-unknown}', not one older than 1.4.345"; exit 1 ;;
    esac
fi
T=$(mktemp -d)
svc=""
cleanup() {
    [ -n "$svc" ] && kill "$svc" 2>/dev/null && wait "$svc" 2>/dev/null
    if [ -n "${X4VR_KEEP_LOGS:-}" ]; then echo "logs kept in $T"; else rm -rf "$T"; fi
}
trap cleanup EXIT

# The variables, from `x4vrmod probe xr --vulkan`'s lines on stdin, as `run` sets them.
lists_from() {
    sed -n -e 's/^X4VRMOD_XR_RUNTIME=\(.*\)/X4VR_VK_EXTENSIONS_FROM=\1/p' \
        -e 's/^X4VRMOD_XR_VK_INSTANCE=\(.*\)/X4VR_VK_INSTANCE_EXTENSIONS=\1/p' \
        -e 's/^X4VRMOD_XR_VK_DEVICE=\(.*\)/X4VR_VK_DEVICE_EXTENSIONS=\1/p'
}

SERVICE=$(command -v monado-service) || SERVICE=""
JSON=""
for j in /usr/share/openxr/1/openxr_monado.json /usr/local/share/openxr/1/openxr_monado.json; do
    [ -f "$j" ] && { JSON=$j; break; }
done
if [ -n "$SERVICE" ] && [ -n "$JSON" ]; then
    mkdir -m 700 "$T/run"
    XDG_RUNTIME_DIR="$T/run" XRT_COMPOSITOR_NULL=1 SIMULATED_ENABLE=1 XRT_NO_STDIN=1 \
        "$SERVICE" >"$T/service.log" 2>&1 &
    svc=$!
    for _ in $(seq 100); do
        [ -S "$T/run/monado_comp_ipc" ] && break
        kill -0 "$svc" 2>/dev/null || break
        sleep 0.1
    done
    [ -S "$T/run/monado_comp_ipc" ] || { svc_why=$(tail -1 "$T/service.log"); JSON=""; }
fi

# ----------------------------------------------------------------- 1. the handover
G="$T/game"
mkdir -p "$G/extensions"
echo 900 > "$G/version.dat"
cat > "$T/fake.c" <<'SRC'
#include <stdio.h>
#include <stdlib.h>
static const char *v(const char *n) { const char *e = getenv(n); return e ? e : "unset"; }
int main(void) {
    printf("FAKE from=%s|inst=%s|dev=%s\n", v("X4VR_VK_EXTENSIONS_FROM"),
           v("X4VR_VK_INSTANCE_EXTENSIONS"), v("X4VR_VK_DEVICE_EXTENSIONS"));
    return 0;
}
SRC
cc -o "$G/X4" "$T/fake.c" || { echo "FAIL  no compiler"; exit 1; }
H="$T/home"
mkdir -p "$H/.config"
# run [env...]: the fake X4's line and what the launcher said; no gamescope or preload.
run() {
    env -i HOME="$H" PATH="$PATH" LC_ALL=C XDG_RUNTIME_DIR="${RUNDIR:-$T}" \
        XR_RUNTIME_JSON="${XRJSON:-$T/none.json}" X4VR_GAMESCOPE=0 X4VR_NO_INJECT=1 \
        X4VR_LOG="$T/run.log" "$@" "$CLI" run --game "$G" 2>&1
}
STALE=(X4VR_VK_EXTENSIONS_FROM=Elsewhere X4VR_VK_INSTANCE_EXTENSIONS=VK_KHR_old
       X4VR_VK_DEVICE_EXTENSIONS=VK_KHR_older)

out=$(run)
if grep -q '^FAKE from=unset|inst=unset|dev=unset$' <<<"$out" &&
    grep -q "wasn't asked for its Vulkan extensions ahead of X4 (" <<<"$out"; then
    ok "no runtime: nothing handed over, and the launcher says the layer asks"
else
    bad "no runtime: $out"
fi
out=$(run "${STALE[@]}")
grep -q '^FAKE from=Elsewhere|inst=VK_KHR_old|dev=VK_KHR_older$' <<<"$out" \
    && ok "...a replayed run line's lists are kept when there's no answer" \
    || bad "no runtime, replayed lists: $out"

if [ -z "$JSON" ]; then
    skip "no Monado (${svc_why:-no monado-service or openxr_monado.json}): the handover and the layer's choices untried"
else
    export RUNDIR="$T/run" XRJSON="$JSON"
    probe=$(env XDG_RUNTIME_DIR="$T/run" XR_RUNTIME_JSON="$JSON" HOME="$H" \
        "$CLI" probe xr --vulkan 2>/dev/null)
    want=$(lists_from <<<"$probe" | sed 's/^[A-Z0-9_]*=//' | paste -sd'|')
    if [ "$(lists_from <<<"$probe" | wc -l)" -eq 3 ] &&
        ! "$CLI" probe xr 2>/dev/null | grep -q '^X4VRMOD_XR_VK_'; then
        ok "probe xr --vulkan answers both lists, and plain probe xr neither"
    else
        bad "the probe: $probe"
    fi
    clients() { grep -c "Client [0-9]* disconnected" "$T/service.log"; }
    before=$(clients)
    out=$(run)
    sleep 0.5
    got=$(sed -n 's/^FAKE from=\(.*\)|inst=\(.*\)|dev=\(.*\)$/\1|\2|\3/p' <<<"$out")
    if [ -n "$want" ] && [ "$got" = "$want" ] && [ "$(clients)" -eq $((before + 1)) ]; then
        ok "x4vrmod run hands X4 the runtime's lists, asked once: ${got%%|*}"
    else
        bad "the handover: want '$want', got '$got' ($before -> $(clients) clients): $out"
    fi
    out=$(run "${STALE[@]}")
    got=$(sed -n 's/^FAKE from=\(.*\)|inst=\(.*\)|dev=\(.*\)$/\1|\2|\3/p' <<<"$out")
    [ "$got" = "$want" ] && ok "...a replayed run line's lists are replaced by the answer" \
        || bad "replayed lists with a runtime up: $got"
    before=$(clients)
    out=$(run X4VR_VR=0)
    sleep 0.5
    grep -q '^FAKE from=unset|' <<<"$out" && [ "$(clients)" = "$before" ] \
        && ok "X4VR_VR=0: the runtime isn't asked" || bad "X4VR_VR=0: $out"
    before=$(clients)
    out=$(run X4VR_NO_LAYER=1)
    sleep 0.5
    grep -q '^FAKE from=unset|' <<<"$out" && [ "$(clients)" = "$before" ] \
        && ok "X4VR_NO_LAYER=1: nothing to hand them to, so not asked" || bad "X4VR_NO_LAYER=1: $out"
fi

# ----------------------------------------------------------------- 2. the layer's choice
# layer <log> <loader dir or ""> <layer dir> <timeout> [VAR=value...]: the harness, a normal
# quit; sets out and rc. XDG_RUNTIME_DIR and XR_RUNTIME_JSON from RT_DIR and RT_JSON; HBIN
# and HARGS another harness binary and its arguments.
layer() {
    local log=$1 ld=$2 dir=$3 secs=$4
    shift 4
    out=$(env ${ld:+LD_LIBRARY_PATH="$ld"} XDG_RUNTIME_DIR="$RT_DIR" XR_RUNTIME_JSON="$RT_JSON" \
        VK_ADD_LAYER_PATH="$dir" VK_LOADER_LAYERS_ENABLE=VK_LAYER_X4VR_core X4VR_VR=1 \
        X4VR_LOG="$log" "$@" timeout "$secs" "${HBIN:-$BIN}" ${HARGS:-quit} 2>&1)
    rc=$?
}
ASKED="as \`x4vrmod run\` asked them of"
INSIDE="vr: instance extensions — X4 asked for"
SESSION="trace: XR thread, frame 20: xrEndFrame returned"
quit_ok() { [ "$rc" -eq 0 ] && grep -q "the last exit handler returned" <<<"$out" && grep -q "$SESSION" "$1"; }
# The harness as X4 is, a program named X4: the layer then takes every instance in its process
# for a target, as it does in X4, where SteamVR's client makes one when the session starts.
mkdir -p "$T/asx4" && cp "$BIN" "$T/asx4/X4"
OTHER="instance created (app=steamvr_vrclient_interop) ["

if [ -n "$JSON" ]; then
    RT_DIR="$T/run" RT_JSON="$JSON"
    mapfile -t L < <(lists_from <<<"$probe")
    layer "$T/m1.log" "" "$LAYER" 60 "${L[@]}"
    if quit_ok "$T/m1.log" && grep -q "$ASKED" "$T/m1.log" && grep -q "$INSIDE" "$T/m1.log"; then
        ok "Monado, this loader, the lists handed over: used, a session, a clean quit"
    else
        bad "Monado with the lists: exit $rc"; grep -E "vr: |vk: " "$T/m1.log" | head -5 | sed 's/^/        | /'
    fi
    layer "$T/m2.log" "" "$LAYER" 60 X4VR_VK_EXTENSIONS_FROM="Nobody's runtime" \
        X4VR_VK_INSTANCE_EXTENSIONS=VK_KHR_nothing X4VR_VK_DEVICE_EXTENSIONS=
    if quit_ok "$T/m2.log" && grep -q 'came from "Nobody' "$T/m2.log" &&
        ! grep -q "$ASKED" "$T/m2.log" && ! grep -q VK_KHR_nothing "$T/m2.log"; then
        ok "...another runtime's lists: not used, the runtime asked here (this loader takes it)"
    else
        bad "Monado, another runtime's lists: exit $rc"
    fi
    HBIN="$T/asx4/X4" HARGS="quit second" layer "$T/m3.log" "" "$LAYER" 60 "${L[@]}"
    if quit_ok "$T/m3.log" && grep -q "a second instance, another program's" <<<"$out" &&
        grep -qF "$OTHER" "$T/m3.log" && [ "$(grep -c 'vk: the Vulkan loader is' "$T/m3.log")" -eq 1 ]; then
        ok "...another program's instance in X4's process, once the session runs: left as it asked"
    else
        bad "Monado, another program's instance in X4's process: exit $rc"
        grep "app=steamvr_vrclient_interop" "$T/m3.log" | sed 's/^/        | /'
    fi
    if [ -n "${X4VR_OLD_LAYER:-}" ]; then
        HBIN="$T/asx4/X4" HARGS="quit second" layer "$T/m4.log" "" "$X4VR_OLD_LAYER" 60
        grep -q "instance created (app=steamvr_vrclient_interop) — with the OpenXR runtime's extensions merged in" "$T/m4.log" \
            && ok "control, the layer from before the fix: merged the runtime's extensions into it" \
            || bad "control, the old layer: no merge into the other instance — the check above cannot see one"
    fi
    if [ -z "$OLD" ]; then
        skip "no X4VR_OLD_VULKAN_LOADER: the old loader's choices untried"
    else
        layer "$T/o1.log" "$OLD" "$LAYER" 60
        if [ "$rc" -eq 0 ] && grep -q "^SKIP no session" <<<"$out" &&
            grep -q "vk: the Vulkan loader is $ov, older than 1.4.345" "$T/o1.log" &&
            grep -q "NO SESSION THIS RUN — x4vrmod run handed over no Vulkan extension lists" "$T/o1.log" &&
            ! grep -q 'xr: runtime "' "$T/o1.log"; then
            ok "old loader $ov, no lists: no session, and the runtime never opened"
        else
            bad "old loader, no lists: exit $rc"; grep -E "vr: |vk: |xr: runtime" "$T/o1.log" | head -5 | sed 's/^/        | /'
        fi
        layer "$T/o2.log" "$OLD" "$LAYER" 60 "${L[@]}"
        quit_ok "$T/o2.log" && grep -q "$ASKED" "$T/o2.log" \
            && ok "...the lists handed over: used, a session, a clean quit" \
            || bad "old loader with the lists: exit $rc"
        layer "$T/o3.log" "$OLD" "$LAYER" 60 X4VR_VK_EXTENSIONS_FROM="Nobody's runtime" \
            X4VR_VK_INSTANCE_EXTENSIONS=VK_KHR_nothing X4VR_VK_DEVICE_EXTENSIONS=
        [ "$rc" -eq 0 ] && grep -q "NO SESSION THIS RUN — the Vulkan extension lists handed over are another runtime's" "$T/o3.log" \
            && ok "...another runtime's lists: not used, and not asked here either" \
            || bad "old loader, another runtime's lists: exit $rc"
    fi
fi

# ----------------------------------------------------------------- 3. SteamVR's hang
if [ -z "${X4VR_TEST_STEAMVR:-}" ]; then
    skip "no X4VR_TEST_STEAMVR: SteamVR's hang untried"
elif [ -z "$OLD" ]; then
    skip "X4VR_TEST_STEAMVR without X4VR_OLD_VULKAN_LOADER: on this loader SteamVR doesn't hang"
else
    RT_DIR="${XDG_RUNTIME_DIR:-/run/user/$(id -u)}" RT_JSON="$X4VR_TEST_STEAMVR"
    sprobe=$(env XR_RUNTIME_JSON="$RT_JSON" "$CLI" probe xr --vulkan 2>/dev/null)
    mapfile -t S < <(lists_from <<<"$sprobe")
    if [ "${#S[@]}" -ne 3 ] || ! grep -q '^X4VRMOD_XR_RUNTIME=SteamVR' <<<"$sprobe"; then
        bad "SteamVR: the probe didn't answer both lists (is a headset on it?): $(grep STATUS\\\|DETAIL <<<"$sprobe" | paste -sd' ')"
    else
        ok "SteamVR: probe xr --vulkan answered, outside any Vulkan call"
        layer "$T/s1.log" "$OLD" "$LAYER" 90 "${S[@]}"
        if quit_ok "$T/s1.log" && grep -q "$ASKED SteamVR" "$T/s1.log"; then
            ok "SteamVR, old loader $ov, the lists handed over: a session, twenty frames, a clean quit"
        else
            bad "SteamVR, old loader, the lists: exit $rc (124 = hung)"
            tail -3 "$T/s1.log" | sed 's/^/        | /'
        fi
        HBIN="$T/asx4/X4" layer "$T/s3.log" "$OLD" "$LAYER" 90 "${S[@]}"
        if quit_ok "$T/s3.log" && grep -qF "$OTHER" "$T/s3.log"; then
            ok "...as a program named X4: SteamVR's own instance, made when the session starts, left as it asked"
        else
            bad "SteamVR as X4: exit $rc"
            grep "app=steamvr_vrclient_interop" "$T/s3.log" | sed 's/^/        | /'
        fi
        layer "$T/s2.log" "$OLD" "$LAYER" 60
        [ "$rc" -eq 0 ] && grep -q "handed over no Vulkan extension lists" "$T/s2.log" \
            && ok "...no lists: no session, X4 not held" || bad "SteamVR, old loader, no lists: exit $rc"
        if [ -n "${X4VR_OLD_LAYER:-}" ]; then
            layer "$T/c1.log" "$OLD" "$X4VR_OLD_LAYER" 45
            if [ "$rc" -eq 124 ] && [ "$(tail -1 "$T/c1.log" | grep -c 'xr: wants Vulkan')" -eq 1 ]; then
                ok "control, the layer from before the fix: hung after 'xr: wants Vulkan', as in issue #7"
            else
                bad "control, the old layer: exit $rc — the test cannot see the hang"
                tail -2 "$T/c1.log" | sed 's/^/        | /'
            fi
        fi
    fi
fi

exit "$fail"
