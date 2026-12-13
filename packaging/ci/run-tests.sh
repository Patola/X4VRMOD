#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
#
# Everything that can run with neither X4 nor a GPU, for CI. What checks patch sites against
# X4's bytes skips itself with no copy here. What drives the layer runs on Mesa's software
# Vulkan (lavapipe) when it's installed; run-xr-probe needs a VR runtime and isn't run.
#     packaging/ci/run-tests.sh [build dir]
set -uo pipefail
ROOT="$(CDPATH= cd -- "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(realpath "${1:-$ROOT/build}")"
cd "$ROOT"
export LC_ALL=C QT_QPA_PLATFORM=offscreen X4VR_BUILD="$BUILD"
failed=()

run() { # run <name> <command...>
    local name=$1 out rc
    shift
    out=$("$@" 2>&1)
    rc=$?
    if [ "$rc" = 0 ]; then
        printf 'ok    %-36s %s\n' "$name" "$(tail -1 <<<"$out" | cut -c1-60)"
    else
        printf 'FAIL  %s\n' "$name"
        grep -E '^(FAIL|bad)|FAIL ' <<<"$out" | head -20 | sed 's/^/      /'
        tail -5 <<<"$out" | sed 's/^/      | /'
        failed+=("$name")
    fi
}

# Every self-checking program, leaving out those that want a GPU, a runtime or arguments. The
# scripts below run the GPU ones.
for t in "$BUILD"/tests/x4vr_test_*; do
    [ -x "$t" ] && [ -f "$t" ] || continue
    case "${t##*/}" in
        x4vr_test_cursor_render | x4vr_test_menu_warp_render | x4vr_test_sbs_menu_warp | \
            x4vr_test_exit_teardown | x4vr_test_multiview_* | \
            x4vr_test_readback_speed | x4vr_test_spirv_patch | x4vr_test_wgate_patch | \
            x4vr_test_xr_probe | x4vr_test_xr_bundled | x4vr_test_march_smoke | \
            x4vr_test_gpu_timer | x4vr_test_xr_exit | x4vr_test_xr_present) continue ;;
    esac
    run "${t##*/}" timeout 120 "$t"
done

# The launcher's window again, its numbers in a decimal-comma locale: Qt puts the C library in
# the player's, where strtod and printf take a comma (2026-12-13; LC_ALL=C above hid it). Only
# the numbers' category, so the window's language and the text its checks read stay the same.
comma=$(locale -a 2>/dev/null | grep -m1 -E '^(de_DE|fr_FR|ru_RU|pt_BR|pl_PL)\.(UTF-8|utf8)$')
if [ ! -x "$BUILD/tests/x4vr_test_launcher_gui" ]; then
    :
elif [ -n "$comma" ]; then
    run "x4vr_test_launcher_gui ($comma)" env -u LC_ALL LANG=C LC_NUMERIC="$comma" \
        timeout 120 "$BUILD/tests/x4vr_test_launcher_gui"
else
    echo "skip  the launcher's window under a decimal-comma locale: none installed (locale -a)"
fi

# The shader patches, run in the interpreter: no GPU.
P="$BUILD/tests/x4vr_test_spirv_patch"
if [ -f "$BUILD/tests/sample_camera_block.vert.spv" ]; then
    run "spirv vert-eye-check" "$P" vert-eye-check "$BUILD/tests/sample_camera_block.vert.spv"
    run "spirv eye-roundtrip-check" "$P" eye-roundtrip-check \
        "$BUILD/tests/sample_camera_block.vert.spv" "$BUILD/tests/sample_invproj_clip.frag.spv"
fi

run check-exports tests/check-exports.sh "$BUILD/injector/libx4vr_inject.so"
for s in census-scorer config-fork content-fork deploy-extensions \
    extension-selectors i18n launch-defaults launch-gamescope-env launcher-install launcher-package launcher-x4-bytes \
    make-extension pace-scorer png-reader rfab-scorer watch-relay x4-call-guards \
    xr-bundled-loader; do
    run "$s" timeout 600 bash "tests/run-$s.sh"
done
# On the machine's own GPU, against Monado's null compositor: skips without monado-service.
run xr-exit timeout 300 bash tests/run-xr-exit.sh
# X4 presenting into a session through the loading panel, self-reprojection unset and forced on
# (take 516: forced on, the panel stood all session).
run xr-present timeout 300 bash tests/run-xr-present.sh
# Issue #7: the runtime's Vulkan lists through `x4vrmod run`, and the layer's choice (an old
# loader's part with X4VR_OLD_VULKAN_LOADER, SteamVR's with X4VR_TEST_STEAMVR).
run xr-asked-lists timeout 600 bash tests/run-xr-asked-lists.sh
# X4's field fitted to the headset, through `x4vrmod run`; its last part wants Monado too.
run launcher-fit timeout 300 bash tests/run-launcher-fit.sh
# Issue #6's race in a real gamescope: opens desktop windows, so only with X4VR_TEST_GAMESCOPE=1.
run gamescope-show-race timeout 120 bash tests/run-gamescope-show-race.sh

lvp=$(ls /usr/share/vulkan/icd.d/lvp_icd*.json 2>/dev/null | head -1)
if [ -n "$lvp" ]; then
    export VK_DRIVER_FILES="$lvp" VK_ICD_FILENAMES="$lvp"
    for s in multiview-enable multiview-double multiview-render cursor menu-warp wgate \
        dump-format no-exit-destructors offaxis-bringup march-smoke gpu-timer; do
        run "$s (lavapipe)" timeout 600 bash "tests/run-$s.sh"
    done
else
    echo "skip  no lavapipe: the layer's GPU tests aren't run"
fi

echo
if [ "${#failed[@]}" -gt 0 ]; then
    echo "${#failed[@]} failed: ${failed[*]}"
    exit 1
fi
echo "all passed"
