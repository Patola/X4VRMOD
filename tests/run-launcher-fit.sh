#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
#
# X4's field fitted to the headset (launcher/core/field.cpp), through `x4vrmod run`, under a
# fake home and a fake X4 that says what it was started with. The rule under test first is what
# must NOT change: a player whose headsets all need X4's 110 degrees (Patola's Quest 3 and
# Steam Frame) starts exactly as before, and the runtime isn't even asked. Then, against
# Monado's null compositor and simulated headset in a private XDG_RUNTIME_DIR (as
# tests/run-xr-exit.sh), a headset seen narrower in an earlier session gets X4 narrowed to it.
set -uo pipefail
CDPATH=
LC_ALL=C
export LC_ALL
cd "$(dirname "$0")/.." || exit 1
BUILD="${X4VR_BUILD:-build}"
case "$BUILD" in /*) ;; *) BUILD="$PWD/$BUILD" ;; esac
CLI="$BUILD/launcher/x4vrmod"
fail=0
ok()  { printf 'ok    %s\n' "$1"; }
bad() { printf 'FAIL  %s\n' "$1"; fail=1; }

[ -x "$CLI" ] || { echo "FAIL  $CLI not built"; exit 1; }
T=$(mktemp -d)
svc=""
cleanup() {
    [ -n "$svc" ] && kill "$svc" 2>/dev/null && wait "$svc" 2>/dev/null
    rm -rf "$T"
}
trap cleanup EXIT

G="$T/game"
mkdir -p "$G/extensions"
echo 900 > "$G/version.dat"
cat > "$T/fake.c" <<'SRC'
#include <stdio.h>
#include <stdlib.h>
int main(void) {
    const char *f = getenv("X4VR_FOV"), *w = getenv("X4VR_FOV_FITTED");
    printf("FAKE fov=%s fitted=%s\n", f ? f : "unset", w ? w : "unset");
    return 0;
}
SRC
cc -o "$G/X4" "$T/fake.c" || { echo "FAIL  no compiler"; exit 1; }
H="$T/home"
LOGS="$H/.local/state/x4vrmod/logs"
mkdir -p "$LOGS" "$H/.config"

# A session's log, as the layer writes its first lines: <file> <headset> <field>.
session() {
    printf '%s\n' \
        "[  217.3] layer   xr: runtime \"Whatever 'v1'\" 1.0.0, instance at api 1.0" \
        "[  217.3] layer   xr: system \"$2\" — max swapchain 8192x8192, 16 layer(s), orientation=1 position=1" \
        "[  217.6] layer   vr fov: runtime reports $3 deg — latched as the off-axis target for this run" \
        > "$LOGS/$1"
}
QUEST3="eye0 l=-54.00 r=40.00 u=44.00 d=-55.00, eye1 l=-40.00 r=54.00 u=44.00 d=-55.00"
FRAME="eye0 l=-59.08 r=50.48 u=49.84 d=-59.74, eye1 l=-50.38 r=59.08 u=49.95 d=-59.48"
G2="eye0 l=-52.67 r=41.47 u=46.32 d=-46.28, eye1 l=-41.47 r=52.67 u=46.32 d=-46.28"

# run [env...]: the fake X4's line, plus what the launcher said, with no gamescope, preload or
# layer. A runtime manifest that isn't there unless one is given: asking it would fail.
run() {
    env -i HOME="$H" PATH="$PATH" LC_ALL=C XDG_RUNTIME_DIR="${RUNDIR:-$T}" \
        XR_RUNTIME_JSON="${XRJSON:-$T/none.json}" X4VR_GAMESCOPE=0 X4VR_NO_INJECT=1 \
        X4VR_NO_LAYER=1 X4VR_LOG="$T/x4vr.log" "$@" "$CLI" run --game "$G" 2>&1
}

out=$(run)
grep -q '^FAKE fov=1.4917 fitted=unset$' <<<"$out" \
    && ok "no session yet: X4's 110 (1.4917), as before" || bad "first session: $out"

session x4vrmod-20261201-100000.log "Meta Quest 3 on WiVRn" "$QUEST3"
session x4vrmod-20261201-110000.log "SteamVR/OpenXR : cv" "$FRAME"
session x4vrmod-20261201-120000.log "SteamVR/OpenXR : oculus" "$QUEST3"
out=$(run)
grep -q '^FAKE fov=1.4917 fitted=unset$' <<<"$out" && ! grep -q "fitted to" <<<"$out" \
    && ok "Patola's headsets seen: X4's 110 exactly, and nothing said" || bad "Quest 3 + Frame: $out"

# A narrower headset seen once: now the runtime is asked which is on. None answers here.
session x4vrmod-20261202-090000.log "Monado: Simulated HMD" "$G2"
out=$(run)
grep -q '^FAKE fov=1.4917 fitted=unset$' <<<"$out" \
    && ok "a narrower one seen, and no runtime to say which is on: X4's 110" || bad "no runtime: $out"

# Set by hand (Advanced) or in the environment: that one, never the fit.
out=$(run X4VR_FOV=1.80)
grep -q '^FAKE fov=1.80 fitted=unset$' <<<"$out" && ok "X4VR_FOV set: that, not the fit" || bad "env: $out"
mkdir -p "$H/.config/x4vrmod"
printf 'fov = "1.6000"\n' > "$H/.config/x4vrmod/profile.toml"
out=$(run)
grep -q '^FAKE fov=1.6000 fitted=unset$' <<<"$out" && ok "Advanced's own: that, not the fit" || bad "profile: $out"
rm -f "$H/.config/x4vrmod/profile.toml"
out=$(run X4VR_DEFAULTS=0)
grep -q 'fitted=unset$' <<<"$out" && ok "an old take's line without the defaults: no fit" || bad "defaults=0: $out"

# Monado's simulated headset, answering.
SERVICE=$(command -v monado-service) || { echo "SKIP  no monado-service: the fit itself untried"; exit $fail; }
JSON=""
for j in /usr/share/openxr/1/openxr_monado.json /usr/local/share/openxr/1/openxr_monado.json; do
    [ -f "$j" ] && { JSON=$j; break; }
done
[ -n "$JSON" ] || { echo "SKIP  no openxr_monado.json: the fit itself untried"; exit $fail; }
mkdir -m 700 "$T/run"
XDG_RUNTIME_DIR="$T/run" XRT_COMPOSITOR_NULL=1 SIMULATED_ENABLE=1 XRT_NO_STDIN=1 \
    "$SERVICE" >"$T/service.log" 2>&1 &
svc=$!
for _ in $(seq 100); do
    [ -S "$T/run/monado_comp_ipc" ] && break
    kill -0 "$svc" 2>/dev/null || break
    sleep 0.1
done
if [ ! -S "$T/run/monado_comp_ipc" ]; then
    echo "SKIP  monado-service did not come up: the fit itself untried"
    exit $fail
fi
export RUNDIR="$T/run" XRJSON="$JSON"
clients() { grep -c "Client [0-9]* disconnected" "$T/service.log"; }

# Patola's headsets only: the runtime is never asked. Monado counts every client it had, and
# the control is the same count going up once a narrower headset has been seen.
mv "$LOGS/x4vrmod-20261202-090000.log" "$T/narrow.log"
before=$(clients)
out=$(run)
sleep 0.5
grep -q '^FAKE fov=1.4917 fitted=unset$' <<<"$out" && [ "$(clients)" = "$before" ] \
    && ok "Patola's headsets, a runtime up: it isn't even asked" \
    || bad "asked with only Patola's headsets seen: $before -> $(clients) clients, $out"
mv "$T/narrow.log" "$LOGS/x4vrmod-20261202-090000.log"
before=$(clients)
out=$(run)
sleep 0.5
[ "$(clients)" -gt "$before" ] && ok "...the control: a narrower one seen, it's asked which is on" \
    || bad "control: not asked with a narrower headset seen ($before -> $(clients))"
if grep -q '^FAKE fov=1.4313 fitted=52.67$' <<<"$out" &&
    grep -q "fitted to the Monado: Simulated HMD: 105.5 degrees" <<<"$out"; then
    ok "the headset on is the narrower one seen: X4 narrowed to it (1.4313, 105.5 degrees)"
else
    bad "the fit: $out"
fi
# Its newest session wins, and a headset needing all 110 gets it back.
session x4vrmod-20261202-100000.log "Monado: Simulated HMD" "$QUEST3"
out=$(run)
grep -q '^FAKE fov=1.4917 fitted=unset$' <<<"$out" \
    && ok "...its newest session needed all 110: back to X4's own" || bad "newest: $out"
rm -f "$LOGS/x4vrmod-20261202-100000.log"
session x4vrmod-20261202-100000.log "Another headset" "$QUEST3"
session x4vrmod-20261202-110000.log "Yet another" "$G2"
out=$(run)
grep -q '^FAKE fov=1.4313 fitted=52.67$' <<<"$out" \
    && ok "...other headsets' newer sessions don't count for this one" || bad "others: $out"

exit $fail
