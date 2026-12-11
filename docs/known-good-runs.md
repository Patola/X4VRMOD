<!-- SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception -->
# Known-good runs

A working state is **code plus knobs**. The project has tagged code since the
beginning and never recorded the knobs, so `stage2-sbs-working` preserves half a
state: take forty-two proved that tree still behaves exactly as this one, and
neither reproduces take thirty-three, because what was lost was the command.

This file closes that gap. **A run is not "known good" until its `env: run =`
line is pasted here**, verbatim, from the log it produced. The injector prints
that line at X4 startup (since take thirty-four); copy it, do not retype it.

Tag the code at the same moment and name the tag here, so the pair can be
restored together.

| date | tag | verified by | `env: run =` |
|---|---|---|---|
| 2026-07-29 | `stage2-sbs-working` | true SBS on screen, framerate acceptable | **LOST** — predates the run-recording line |
| 2026-07-31 | `stage2-duplicate-restored` | `score_run.py` exit 0, grade DUPLICATE, 19/19 settled samples bit-identical; Patola: "two complete side-by-side screens again … no black screen" | `X4VR_TAKE=46-B3 X4VR_STEREO=1 X4VR_RES=1408x1408 X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_SBS_LAYERS=2 X4VR_MV=1 X4VR_SBS=1 X4VR_LOG=/tmp/x4vr-take46.log X4VR_MV_PROBE=1 X4VR_MASK_PRESENT=1 X4VR_BINDLESS_MIRROR=1 X4VR_MV_INVENTORY=1` |

`X4VR_RES` is set by `launch/x4vr-launch.sh` from the SBS geometry, not typed;
it appears in the line because the injector dumps every `X4VR_` variable in the
environment. The knobs actually typed were:

```
X4VR_TAKE=46-B3 X4VR_LOG=/tmp/x4vr-take46.log \
X4VR_GAMESCOPE=1 X4VR_SBS=1 X4VR_SBS_LAYERS=2 X4VR_SBS_RIGHT_LAYER=1 \
X4VR_MV=1 X4VR_STEREO=1 X4VR_MASK_PRESENT=1 X4VR_BINDLESS_MIRROR=1 \
X4VR_MV_PROBE=1 X4VR_MV_INVENTORY=1 \
./launch/x4vr-launch.sh
```

| 2026-07-31 | `stage2-stereo-first` | `score_run.py` exit 0, layer 1 at 100% fill with 16 of 23 settled samples carrying a real difference; Patola confirms parallax on screen | `X4VR_TAKE=49-P57 X4VR_STEREO=1 X4VR_BINDLESS_PATCH=1 X4VR_RES=1408x1408 X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_SBS_LAYERS=2 X4VR_MV=1 X4VR_SBS=1 X4VR_LOG=/tmp/x4vr-take49.log X4VR_MV_PROBE=1 X4VR_MASK_PRESENT=1 X4VR_BINDLESS_MIRROR=1 X4VR_MV_INVENTORY=1` |

**`stage2-stereo-first` is the first run with real stereo on screen.** It is
`stage2-duplicate-restored` plus `X4VR_BINDLESS_PATCH=1`, on the build that
fixes the aliased-variable patch (take forty-eight). The grade reads `MIXED`
rather than `STEREO` only because the splash-screen frames are legitimately
bit-identical — X4 draws the same pixels to both layers there.

| 2026-07-31 | `stage2-stereo-verified` | `score_run.py` exit 0; take 50 control proves the per-view sampling bit-exact and take 51 proves the remaining per-eye difference is geometric; Patola: "the shadows are only slightly different, as I would expect from stereo view" | `X4VR_TAKE=51-P58 X4VR_STEREO=1 X4VR_BINDLESS_PATCH=1 X4VR_RES=1408x1408 X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_SBS_LAYERS=2 X4VR_MV=1 X4VR_SBS=1 X4VR_LOG=/tmp/x4vr-take51.log X4VR_MV_PROBE=1 X4VR_MASK_PRESENT=1 X4VR_IPD=0.016 X4VR_BINDLESS_MIRROR=1 X4VR_MV_INVENTORY=1` |

**`stage2-stereo-verified` is the state to resume from.** Same code and same
knobs as `stage2-stereo-first`, plus `X4VR_IPD=0.016`, and it is the tag to
prefer because two controls stand behind it rather than one screenshot:

* **take 50** — the shear off (`X4VR_STEREO` **omitted**, not set to 0 —
  see below) with the patch on: every probed image
  `IDENTICAL`, 19 of 19 settled swapchain samples bit-exact. The mirror, the
  offset and the aliased-variable fix are provably not a variable.
* **take 51** — quarter IPD: every image's `DIFFER` drops, screen-space buffers
  hardest (`#97` by 37×). The remaining per-eye difference is geometric.

**Correction, found while writing task #23's shader patch.** This file used to
describe take 50's control as `X4VR_STEREO=0`. It was not: that run **omitted**
the variable, and the layer tested `getenv("X4VR_STEREO")` for *presence*, so
`X4VR_STEREO=0` would have baked the shear and made the control look broken.
Fifteen other knobs in the layer test the value; this one did not. The check is
now value-sensitive, so both spellings do what they read as — but the recorded
command is the authority, which is the reason this file demands the verbatim
`env: run =` line rather than a description of it.

`X4VR_IPD=0.016` is **not** a calibrated value — it is a quarter of the default,
chosen to test whether the artifact scaled. It does. The right value is unknown
until `sx` and the near plane are measured from X4's projection instead of
assumed (task #23), and that is the next work.

The earlier note here recorded the cockpit lighting difference as an open
defect. It was not a defect: takes 50 and 51 closed task #22 with no code
change. Keeping the correction visible, because "we saw something odd and it
turned out to be correct" is as worth recording as a bug.

Known defects that do ride along: the cursor is confined to a centred square
(tasks #17, #19) and X4's logo is clipped at its right edge (task #21).

| 2026-07-31 | `stage2-sx-measured` | `score_run.py` exit 0 on both sessions; `proj SHEAR` reports `baked is 1.000x` against X4's live projection | `X4VR_TAKE=53-P60 X4VR_STEREO=1 X4VR_BINDLESS_PATCH=1 X4VR_DUMP_MATRICES=1 X4VR_RES=1408x1408 X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_SBS_LAYERS=2 X4VR_PROJ_SX=1.3333 X4VR_MV=1 X4VR_SBS=1 X4VR_LOG=/tmp/x4vr-take53.log X4VR_MV_PROBE=1 X4VR_MASK_PRESENT=1 X4VR_IPD=0.016 X4VR_BINDLESS_MIRROR=1 X4VR_MV_INVENTORY=1` |

**`stage2-sx-measured` supersedes `stage2-stereo-verified` as the resume
point.** Same code path, plus `X4VR_PROJ_SX=1.3333` — read out of X4's own
projection matrix rather than inherited from a 2816×1408 measurement.

**Correction from take 54: 1.3333 is the *menu's* projection.** Reconstructing
that session shows `sx = 1.33333` holds only for the first ninety-six seconds,
before the savegame loads; gameplay reads 3.78085. Takes 52 and 53 both sampled
that early window, so this tag is calibrated against the menu and is roughly
2.8× too small in flight. It is still a real, scoring, reproducible state and
still better than `stage2-stereo-verified` — but the sentence this replaces
claimed it matched X4's camera, and it matched the wrong one.

It is tagged because the next change is the riskiest in a while (a new SPIR-V
transform), and the rule is that a good state gets tagged before the risk, not
after. It is emphatically *not* the finished article:

* `sx` moves by 33× when the player zooms, and this tag does not track it. At
  full zoom the baked shear is 28× too small. It is correct at rest and wrong
  in motion, where `stage2-stereo-verified` was wrong by 1.5× everywhere.
* `X4VR_IPD=0.016` is still not a calibrated value, for the same reason as
  before: it was a quarter of the default, chosen to test scaling.

Both sessions in that log score PASS/MIXED independently — the file holds two
X4 runs and must be split before scoring, which `score_run.py` will insist on
anyway.

**What `stage2-duplicate-restored` is and is not.** Both eyes have a picture and
the framerate is acceptable; the right eye is a bit-exact copy of the left, so
there is no parallax in it. It is the state this project had in take
thirty-three and lost for twelve takes. It is a floor to return to, not the
goal. Two known defects ride along with it: the cursor is confined to a centred
square (task #19), and X4's logo is clipped at its right edge (task #21).

## Retracted: "the knobs are not enough either"

This file previously said the masked set was content-dependent — 3
`+PRESENT-CAND` in take thirty-three against 6 in take forty-three, same knobs
— and concluded that a recorded command could not restore a state.

**That was one log file holding two X4 sessions.** `X4VR_LOG` appends;
take forty-three's file has two `mv: X4 uses vkCreateRenderPass` lines. Per
session the count is 3, the same as take thirty-three. The distinct render-pass
serials are 59 and 58 across those runs — the pass population is *stable*.

So the configuration **is** restorable, and the pessimism above was an artifact
of a miscount. Score every run with `tools/score_run.py`, which refuses to read
a log containing more than one session before it looks at anything else.

Use a fresh `X4VR_LOG` per run. Always.

## `stage2-stereo-shading-correct` — take 83

The first state in this project where both eyes are **correctly lit** and the
parallax is real. Patola, on the screen: both frames bright, and the IPD shift
visible.

    X4VR_TAKE=83-UJ X4VR_STEREO=1 X4VR_BINDLESS_PATCH=1 X4VR_RES=1408x1408
    X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_SBS_LAYERS=2
    X4VR_PROJ_SX=1.3333 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1
    X4VR_MASK_PRESENT=1 X4VR_IPD=0.064 X4VR_BINDLESS_MIRROR=1
    X4VR_LOG=/tmp/x4vr-take83.log
    ./launch/x4vr-launch.sh

`X4VR_PROJ_INVPROJ=1` was passed explicitly on the run itself; it is **on by
default from this commit**, so the line above omits it. `X4VR_MV_DUMP`,
`X4VR_MV_DUMP_IMG`, `X4VR_MV_PROBE` and `X4VR_MV_INVENTORY` were measurement
only and are dropped here.

**What to check in the log:**

    invproj final: per-eye M_invprojection — 224 modules corrected
    invproj final: per-eye M_invprojection_uj — 2 modules corrected

The second line is the one that matters. A `0` there is the pre-83 defect, and
it will not show up in the first line, which stays healthy at ~224 either way.

**Scored, not described:** `#57` whole-frame tile ratio `p1/p50/p99 =
0.573/0.993/1.536` against take 82's `0.662/1.016/4.078`; confidently-matched
flagged area 1.8% against 14.4%; worst blob median `1.00` against `1.33` and p90
`1.85` against `28.91`.

**Known defects riding along**, none of them new: the cursor is confined to a
centred square (task #19), X4's logo is clipped at its right edge (task #21),
the doubling overshoot is untightened, and `run-multiview-render.sh` has 10
pre-existing failures. The residual 1.8% is above the `IPD=0` control's 0.0%,
part of which is genuine one-eye occlusion.

**Reproducing an older X4 take needs `X4VR_PROJ_INVPROJ=0`.** The default
changed here, and every earlier take ran with the correction off by omitting the
variable.

**That caveat does not extend to the offline test suite.** `run-multiview-render.sh`
was run both ways and the pass/fail set is byte-identical (`md5 634f9b7c…`),
including its 10 pre-existing failures. The suite drives `have_k` through
`X4VR_CLIP_K`/`X4VR_CLIP_K_RIGHT`, so the invproj code does execute — but its
synthetic shaders declare no camera block at `set 1, binding 0`, so the patch
matches nothing and returns false. The knob is inert there.

This holds only while that is true. **If a render-test case is ever given a
shader with a camera block at `set 1, binding 0`, the default starts mattering
and that case must pin `X4VR_PROJ_INVPROJ` explicitly** rather than inherit it.

## `stage3-cursor-in-eye` — takes 95 and 96

Correct stereo, plus a pointer that is part of the frame. Everything
`stage2-stereo-shading-correct` had, and the mouse now works in side-by-side:
one cursor per eye, X4's own bitmap, changing shape with context, selecting on
its exact location. Patola exercised the map exhaustively — icons, pull-downs,
text, collapsible sections, and the 3D map rotated — with every hitbox landing.

    X4VR_TAKE=96-CURSOR X4VR_STEREO=1 X4VR_BINDLESS_PATCH=1 X4VR_RES=1408x1408
    X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_SBS_LAYERS=2
    X4VR_PROJ_SX=1.3333 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1
    X4VR_MASK_PRESENT=1 X4VR_IPD=0.064 X4VR_BINDLESS_MIRROR=1
    X4VR_LOG=/tmp/x4vr-take96.log
    ./launch/x4vr-launch.sh

**What to check in the log:**

    cursor: overlay pipeline built for a B8G8R8A8_UNORM eye
    cursor: drawing 32x32 hot=(h,v) into 2 layer(s) of the 1408x1408 eye
    sdl: SDL_HideCursor() -> 1

`into 2 layer(s)` is the one to read. A `1` there means the pointer reaches one
eye only — the same class of defect as a black right eye, in a new place. The
`hot=` pair must also vary as X4 switches cursor; a hot spot stuck at one value
would mean `SDL_SetCursor` stopped publishing and the shim is drawing a stale
bitmap.

`X4VR_CURSOR=1 X4VR_HIDE_CURSOR=1` were passed explicitly on the run itself;
both are **on by default from the commit that follows**, so the line above omits
them. See the dated decision at the end of this file for why hiding defaults on
despite leaving no pointer at all when the overlay fails — that is the intended
signal, not an oversight.

The invproj check from `stage2-stereo-shading-correct` still applies unchanged.

## `stage4-ui-canvas` — takes 98, 99 and 100

Everything `stage3-cursor-in-eye` had, plus the UI on a floating canvas at a
chosen distance instead of pinned at infinity. The knob is **off by default**;
this state is the one it produces when asked for.

    X4VR_TAKE=100-AIM X4VR_CANVAS_M=2 X4VR_STEREO=1 X4VR_BINDLESS_PATCH=1
    X4VR_RES=1408x1408 X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1
    X4VR_SBS_LAYERS=2 X4VR_PROJ_SX=1.3333 X4VR_MV=1 X4VR_PROJ_LIVE=1
    X4VR_SBS=1 X4VR_MASK_PRESENT=1 X4VR_IPD=0.064 X4VR_BINDLESS_MIRROR=1
    X4VR_MV_INVENTORY=1 X4VR_LOG=/tmp/x4vr-take100.log
    ./launch/x4vr-launch.sh

**What to check in the log:**

    canvas: 2.000 m -> s=0.02133 NDC (L=+s R=-s), 15.0 px per eye
    canvas final: N variant(s) built, 0 REFUSED, swapped into 18 pipeline stage(s)
    cursor: ... canvas shift 0.02133 NDC (15.0 px per eye)

**The swap count is the line to read, and 0 is the failure that looks like
success.** Variants built with nothing bound reproduces the pre-canvas frame
exactly, so a run that "looks like take 96" is either a working canvas or an
absent one and only this number tells them apart. `N` is the number of World
modules X4 happened to compile — 340, 346 and 348 across the three takes, all
near the 320 the offline sweep over the dumps predicted.

The cursor's shift must equal the canvas's. They are set from one variable, so a
mismatch means the overlay read it before it was published — and the symptom
would be a pointer a fixed distance from every button it activates, in a run
where both features report success.

**This is an interaction-safe configuration.** No `X4VR_MV_PROBE`, no
`X4VR_MV_DUMP`, no `X4VR_MV_DUMP_PRESENT`: each of those drains the GPU queue,
and take 99 stuttered on the probe's 4.87 s period badly enough that aiming at a
target was impractical. Add them only to a take whose evidence is a dump.

The invproj and `into 2 layer(s)` checks from the two stages below still apply
unchanged.

## `stage5-wide-field` — takes 106, 107 and 108

Everything `stage4-ui-canvas` had, plus a **chosen field of view** and a baked
`sx` that matches the camera the player looks through. X4's `<fov>` config tag
multiplies the horizontal field as an angle, linearly:

    horizontal FOV = fov x 73.7399 deg   =>   fov = target / 73.7399

so 1.437 is 106 degrees. The injector already owns every read of `config.xml`,
so this is an override rather than a request that the player change a setting.

    X4VR_TAKE=108-BAKED-SX X4VR_FOV=1.437 X4VR_PROJ_SX=0.75405
    X4VR_DUMP_MATRICES=1 X4VR_STEREO=1 X4VR_BINDLESS_PATCH=1 X4VR_GAMESCOPE=1
    X4VR_SBS_RIGHT_LAYER=1 X4VR_SBS_LAYERS=2 X4VR_MV=1 X4VR_PROJ_LIVE=1
    X4VR_SBS=1 X4VR_MASK_PRESENT=1 X4VR_IPD=0.064 X4VR_BINDLESS_MIRROR=1
    X4VR_MV_INVENTORY=1 X4VR_LOG=/tmp/x4vr-take108.log
    ./launch/x4vr-launch.sh

**The two knobs move together.** `X4VR_PROJ_SX` is the value the world modules
with no camera block bake, and it must be the scene camera's `sx` at the field
being asked for -- `cot(fov x 73.7399 / 2)` at a 1:1 eye:

    fov 1.1111  ->  sx 1.15174        fov 1.437  ->  sx 0.75405
    fov 1.356   ->  sx 0.83923        fov 1.500  ->  sx 0.69231

The 1.437 entry is the value X4 was *measured* at in takes 105, 106 and 108; the
formula gives 0.75404. They agree to the five decimals the log prints, and the
measured one is written here because that is what the comparison in the score is
against. The other three are computed and the two that were measured -- 1.15174
and 0.69231 -- came back exact.

Leaving `X4VR_PROJ_SX=1.3333` while widening the field is not a stale constant
but a depth conflict: at fov 1.437 those modules separate 1.77x too much, which
places their geometry at 0.57x its true distance while everything around it is
correct.

**What to check in the log** -- `python3 tools/score_run.py` prints all of it:

    proj  sx=... = fov 1.437   <- honours X4VR_FOV
    proj  sy tracks sx on the fov camera -- |sy/sx|=1.0000 against an eye aspect
          of 1.0000, so the field is widened, not stretched
    stereo  X4VR_PROJ_SX=0.75405 against a scene sx of 0.75405: ... matches the
            scene camera

The `<- honours X4VR_FOV` marker is the one that says the tag was accepted at
all. A value X4's XML reader rejects leaves the options menu on "--" and the
engine on its default, and the run then looks exactly like a measurement.

**Interaction-safe**, on the same grounds as `stage4-ui-canvas`: no probe, no
dumps. `X4VR_DUMP_MATRICES=1` is the exception and stays -- it costs no queue
wait and no readback, and it is what produces every line above.

**Not verified in this state:** whether the depth and scale feel right. That
needs the two array layers submitted to an OpenXR projection layer, which does
not exist yet. A side-by-side pair on a flat monitor cannot answer it.

## `stage6-sx-per-draw` — takes 109 and 110

Everything `stage5-wide-field` had, and **no module shears by a constant any
more**. The twelve World modules that declare no camera block recover `sx` from
their own `M_worldviewprojection`:

    sx = |row0(MVP).xyz| / |row3(MVP).xyz|

`X4VR_PROJ_MVP` is on by default from this state; `=0` restores stage5 exactly.

    X4VR_TAKE=110-MVP-ON X4VR_FOV=1.437 X4VR_DUMP_MATRICES=1 X4VR_STEREO=1
    X4VR_BINDLESS_PATCH=1 X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1
    X4VR_SBS_LAYERS=2 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1
    X4VR_MASK_PRESENT=1 X4VR_IPD=0.064 X4VR_BINDLESS_MIRROR=1
    X4VR_MV_INVENTORY=1 X4VR_LOG=/tmp/x4vr-take110.log
    ./launch/x4vr-launch.sh

**`X4VR_PROJ_SX` is gone from that line, and that is the point.** stage5 required
it to be kept in step with `X4VR_FOV` by hand -- 0.75405 for fov 1.437, 1.15174
for 1.1111 -- because twelve modules baked it. Nothing bakes it now, so the pair
that had to agree no longer exists. It remains readable as insurance: if a future
X4 build ships a World module that refuses *both* patches, `baked-sx=` stops
being 0 and the scorer says so.

**What to check in the log** -- `python3 tools/score_run.py` prints all of it:

    patched vertex shader #400 (world, per-view)
      [world=338 nonworld=62 stereo=338 live-sx=326 mvp-sx=12 baked-sx=0]
    stereo  X4VR_PROJ_SX=... is unused — no module fell back to it, every one
            reads sx per draw (task #23)
    extents X4 renders 1408x1408, eye 1408x1408 (from X4VR_RES),
            composite 2816x1408, window 2816x1408

`baked-sx=0` is the state. `mvp-sx=` should carry what stage5's `baked-sx=`
carried at the same module index, and **`live-sx=` must be unchanged** -- if it
moved, the fallback patch ran on a module that could already see the camera,
which is not what it is for.

Also required: **no `WARNING: driver rejected patched module`**. `spirv-val`
accepts 328 of take 74's 397 modules offline, but the driver is what compiles
them, and this transform is newer than every other one in the layer.

**Interaction-safe**, same as the two stages below: no probe, no dumps.

**Not verified in this state, and not verifiable on a flatscreen:** whether the
correction is visible. What it changes is disparity -- 0.34 px to 13.15 px per
eye at 50 m at the zoom stop -- which is a depth cue and no monoscopic
difference at all. Takes 109 and 110 were run back to back on the same scenario
and Patola could not tell them apart, which is what a flat side-by-side pair can
be expected to show. Settling it needs `X4VR_MV_DUMP_PRESENT` at high zoom read
through `tools/eye_stereo.py`, or VR.

## `stage7-xr-session-proven` — 2026-08-09, in a headset

**Not an X4 take.** X4 does not run in this state and there is no `env: run =`
line, because nothing of this has reached the layer yet. It is recorded here
anyway, under the same rule as the rest: it is a state that worked, it is code
plus knobs, and the way back to it must not depend on remembering.

What is proven: an `XrSession` on a `VkDevice` the *runtime* created from an
X4-shaped `VkInstanceCreateInfo`, a 2-layer swapchain at the runtime's own
recommended extent, and a projection layer with per-view pose and FOV accepted
by the compositor and displayed correctly in a Quest 3 over WiVRn.

    cmake --build build -j8
    ./tests/run-xr-probe.sh 20

with WiVRn running and the headset connected. Output tees to
`/tmp/x4vr-xrprobe.txt`; run 1 is kept as `/tmp/x4vr-xrprobe-run1.txt`.

**What to check in the output** — the card half runs with no runtime at all and
must print `KEY_SELFTEST_FAILURES=0` with all three cases going the right way
(one correct, two caught). The live half:

    KEY_VIEWS=2                 KEY_PHYSICAL_CHOSEN=0      KEY_SPACE=STAGE
    KEY_FOV_ASYMMETRIC=1        KEY_IPD_M=0.0630
    KEY_FOV0=-54.0000,40.0000,44.0000,-55.0000
    KEY_FOV1=-40.0000,54.0000,44.0000,-55.0000
    KEY_FRAMES / KEY_LOCATED / KEY_SUBMITTED   all within one of each other
    KEY_HEAD_SPAN_M                            non-zero on every axis

`KEY_LOCATED` far below `KEY_FRAMES` means the tracking dropped out;
`KEY_SUBMITTED` far below `KEY_LOCATED` means the compositor was rejecting
layers. A `KEY_HEAD_SPAN_M` of zeros means the pose never moved, which is the
failure this whole task exists to avoid and which an average would hide.

**And the part only a person can check** — P5's gate, confirmed 2026-08-09:

* left eye: **blue** background, wide marker bar off to the **left**
* right eye: **green** background, wide marker bar off to the **right**
* both eyes: the thin centre bar fuses into **one** bar, floating **about 2 m
  away** — nearer than the background, not further

Patola confirmed all three. That settles eye order (`imageArrayIndex` N = view
N = the runtime's own view N), the disparity **sign** (converged reads as
nearer), and the scale: the bar was painted at ±0.9°, which for the measured
0.0630 m IPD is 2.0 m, and it was seen at about 2 m.

**Not proven by this state:** anything inside X4. The layer does not create a
session, X4's frames do not reach a swapchain, and the per-eye frustum
correction (#35) is not written — the card sidesteps it by placing itself in
the runtime's own angular space, which X4's renderer cannot do.

## `stage8-xr-session-in-x4` — take 113

An `XrSession` on **X4's own** `VkInstance`, `VkDevice` and queue, running a
90 Hz frame loop and reading the head pose, while X4 plays normally in SBS on
the flatscreen. It **submits nothing**: the headset shows the runtime's idle
scene. That is the state, not a shortfall — it is what separates "X4 survives
the runtime's extensions" from "X4 reaches the compositor".

    env: run = X4VR_TAKE=113-VR-BRINGUP X4VR_STEREO=1 X4VR_BINDLESS_PATCH=1
    X4VR_DUMP_MATRICES=1 X4VR_RES=1408x1408 X4VR_VR=1 X4VR_GAMESCOPE=1
    X4VR_SBS_RIGHT_LAYER=1 X4VR_SBS_LAYERS=2 X4VR_MV=1 X4VR_PROJ_LIVE=1
    X4VR_SBS=1 X4VR_LOG=/tmp/x4vr-take113.log X4VR_MASK_PRESENT=1
    X4VR_IPD=0.064 X4VR_FOV=1.437 X4VR_BINDLESS_MIRROR=1 X4VR_MV_INVENTORY=1
    ./launch/x4vr-launch.sh

`stage6-sx-per-draw`'s line plus **`X4VR_VR=1`** and nothing else. WiVRn must be
running and the headset connected *before* X4 starts: the runtime is opened
during `vkCreateInstance`, because it decides X4's instance extensions.

**What to check** — `python3 tools/score_run.py` prints all of it, and its `vr`
section is gated on `X4VR_VR=1` being on the command line rather than on a
session having appeared:

    vr  runtime "WiVRn ..." session=1 focused=1 frames=12840 located=12840 submitted=0
        head span 0.132 x 0.143 y 0.243 m — the pose moves

`located` must be within 10% of `frames`; below that the tracking was dropping
out. `submitted=0` is correct for this state. The head span is informational —
sitting still is a legitimate run — but zero on every axis across a long run
means the pose is a constant, which is the failure #33 exists to avoid.

Two lines worth reading directly, because they are the measurements two takes
died for:

    vr: physical device handles — layer 0x123ab150, loader public 0x123ae500,
                                  runtime asks for 0x123ae500
    vr: device extensions — X4 asked for 8, the runtime needs 9, added 9: ...

The first must show the runtime agreeing with the **loader's public** handle,
not the layer's. The second must add its extensions with none dropped for want
of driver support.

**Also verified without X4**, and worth running first because it costs a minute:

    ./tests/run-xr-probe.sh 20      # KEY_PATH=v1, PASS=1

**Not in this state:** anything of X4 in the headset. Blocked on **#35** (the
frustum is canted 14° per eye and X4's is symmetric) and **#36** (X4 leaves no
spare graphics queue, and the runtime would submit on the same one).

## Decision, 2026-08-08 — the cursor knobs default on, and hiding gates on intent

`X4VR_CURSOR` and `X4VR_HIDE_CURSOR` are **both on by default** as of this date,
following takes 95/96. Same precedent as `X4VR_PROJ_INVPROJ` after take 83: a
confirmed correction becomes the behaviour, and a run reproducing anything
earlier has to say so explicitly.

The second one deserves its reasoning written down, because the obvious design
is wrong.

**The rejected design.** Have the layer report "I am drawing a cursor" through
the channel, and let the injector hide the compositor's pointer only then. It
reads as robustness. It is a **fallback**: when the overlay fails to build — bad
driver, unknown pixel format, injector not preloaded — gamescope's pointer
quietly comes back, the game looks fine, and the defect is invisible. Every
expensive mistake recorded in `frame-analysis.md` has that shape. An aggregate
reported "no defect" on a 2.4x per-eye shading error. A predicate excluded its
own suspect. A metric could not tell correct stereo from broken. Adding another
one and calling it safety would have been the fourth.

**The rule instead: gate on intent, never on outcome.**

| gate | question | effect |
|---|---|---|
| intent | did this run *ask* for a drawn cursor? | configuration — conceals nothing, because a run that never asked has no defect to conceal |
| outcome | did the draw *succeed*? | fallback — converts a defect into a working-looking system |

So the injector stands down only for declared configuration, each with a log
line naming which:

    X4VR_HIDE_CURSOR=0
    X4VR_NO_LAYER=1     nothing is loaded that could draw one
    X4VR_SBS off        no composite
    X4VR_SBS_SPLIT=0    X4 renders full width, so there is no eye image
    X4VR_CURSOR=0       the overlay is off

Each of those is a variable **the layer reads too**, through the same
`x4vr::env_on` in `common/x4vr_env.hpp`, so the two components cannot come to
disagree about what "on" means. Two hand-written spellings of one rule is how
they drift, and `tests/cursor_place.cpp` pins the semantics.

The case that stays loud is the one worth being loud about: layer on, SBS on,
cursor on, overlay failed → **no pointer at all**, with the reason on the line
above it. That is a fair trade only because the failure is escapable (the
keyboard, Esc and the menus still work) and diagnosable (every failure path names
itself). If either stopped being true, the trade would stop being fair.

**When to revisit.** This is a development-phase default, chosen because we are
chasing defects and want them to announce themselves. It should flip to the
outcome-gate the moment anyone other than Patola runs this mod: at that point a
silent fallback to the compositor's pointer protects a user instead of hiding a
bug, and the same design that is wrong today becomes right. The channel already
anticipates the reversed direction — `common/x4vr_share.hpp` says to add a second
struct rather than make that one bidirectional.

## `stage9-first-light` — take 114d

**X4 renders into the headset, in stereo, at 90 Hz, while playing normally.**
The eye image is copied into an OpenXR swapchain inside the composite that
already exists, and submitted as a projection layer with a symmetric field of
our own. No shader change: the per-eye difference is the lateral shear the
layer has applied since stage6, because probe run 2 proved the runtime's view
poses are parallel.

    env: run = X4VR_TAKE=114d-FIRST-LIGHT X4VR_STEREO=1 X4VR_BINDLESS_PATCH=1 X4VR_RES=1408x1408 X4VR_VR=1 X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_SBS_LAYERS=2 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_LOG=/tmp/x4vr-take114d.log X4VR_MASK_PRESENT=1 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 ./launch/x4vr-launch.sh

**One line, deliberately.** Take 114 was lost to a wrapped command block: only
`X4VR_LOG` reached the process. Copy this as it stands.

Take 113's line with three changes: the instruments dropped (this is an
interaction take), and **`X4VR_FOV=1.437` → `1.4917`**. That last one is not
cosmetic — 1.4917 is 110°, the union of both eyes' fields, and at 1.437 the
headset's edges are outside what X4 renders and come back black.

**What to check** — `python3 tools/score_run.py`, which now judges the copy:

    vr  ... session=1 focused=1 frames=117327 located=117327 submitted=117255
        copy swapchain=1 blits=146787 released=146787 acquire_failed=0 refused=0

`refused` and `acquire_failed` must both be **0**. `refused` non-zero means the
swapchain and the eye image disagree on shape; `acquire_failed` non-zero means
the 2 ms acquire timeout is firing and VR frames are being dropped.

**The rates are the interesting part, and they refuted a prediction.** Over
1286 s: X4 presented **114.1 fps**, the headset ran **91.2 Hz**. P116.3 said
`submitted` would greatly exceed `blits` because X4 would be the slower one. It
is the other way round — `blits/submitted = 1.25`, so about one X4 frame in five
is never shown. That is not a defect at this stage, but it means the headset is
the bottleneck on *latency*, not X4, and any future frame-pacing work starts
from that.

**Performance.** 2.56 ms median over the 5–93 s phase, which is exactly take
113's session-wide median on the comparable early phase — so #36's mutex, now
genuinely contended for the first time, costs nothing measurable there. The
session-wide 9.89 ms is a longer run over heavier scenes, not a regression;
compare phases, never session medians.

**What this state does NOT do.** The image is world-locked to a fixed forward
axis and the rendered field runs out: turn your head and you look off the edge
of a 110° window into black. Patola: *"it is a quad put at my front, so I can't
look behind."* That is #33, and it is the next task — not a fault in this one.

## `stage13-map-gate` — take 148

Head tracking that **hands the mouse back**. The cockpit steers from the head;
the map, the menus and the external views release it, and take it back when you
return. Patola: *"It worked perfectly now. Brought the map a couple times,
interacted with it in many ways, everything working, went back to the cockpit
view, headtracking working."*

    X4VR_TAKE=148-MAYSTEER X4VR_STEREO=1 X4VR_BINDLESS_PATCH=1 X4VR_RES=1408x1408 X4VR_VR=1 X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_SBS_LAYERS=2 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_LOG=/tmp/x4vr-take148.log X4VR_MASK_PRESENT=1 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh

**What made it work.** X4's map is a **live** view — not external, not floating,
and it does **not** pause the game — so the three queries this gate started with
could not see it by construction. `bool IsHUDActive();`, declared in X4's own
FFI cdefs, can. It is asked through a latch because it dereferences its global
with no null check, unlike its neighbours, and calling it before X4 builds that
object segfaults the game.

The other half is that `may_steer = cockpit && hud` is computed **once**. Take
147 had the same query and was still unusable, because the re-assert kept its
own copy of the test and pressed the key back on 485 ms after the release.

**What to check** — `python3 tools/score_run.py`:

    map   3 M press(es), 4 HUD-down interval(s), 4 of them free of mouselook (3 re-acquire(s) after)

The number that matters is the third: intervals **free of mouselook**. X4 must
enter relative mouse mode zero times while the HUD is down, because mouselook is
what makes the mouse rotate the view instead of driving the cursor. `NOT
EXERCISED` means no M press — the run says nothing either way, which is not a
pass.

**Two instrument failures are recorded here on purpose**, because both graded a
run wrongly before anyone looked at a headset. `grep -c "view is now" >= 2`
counted two ESC-menu transitions and would have called take 146 a pass. Then the
scorer asked "did we release inside the episode", which take 147 satisfied on
all three episodes while the map could not be dragged at all. Say what a healthy
run reads *before* trusting the number.

**What this state does NOT do.** Translation and roll: move your head sideways
or up and the cockpit travels with you, and at larger roll angles the binocular
image is wrong. Free-look is yaw and pitch only, so those three degrees cannot
come from this channel at all — they need the layer's clip-space transform. The
±65°/±35° clamp still stands, with black beyond it.

## `stage14-fov-ceiling` — take 158

The camera dump reads every credited block, and X4's `<fov>` ceiling is known to
reach at least 2.21. Scorer PASS.

    X4VR_TAKE=158-NOBAR X4VR_STEREO=1 X4VR_BINDLESS_PATCH=1 X4VR_RES=1408x1408 X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_SBS_LAYERS=2 X4VR_DUMP_MATRICES=1 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_LOG=/tmp/x4vr-take158.log X4VR_MASK_PRESENT=1 X4VR_IPD=0.064 X4VR_FOV=2.21 X4VR_BINDLESS_MIRROR=1 ./launch/x4vr-launch.sh

**What it establishes:**

    sx=0.14976  |sy/sx|=1.0000  162.965° = fov 2.210  x202  <- honours X4VR_FOV
    sx=1.33333  |sy/sx|=1.0000   73.740° = fov 1.000  x148
    sx=1.00000  |sy/sx|=1.0000   90.000° = fov 1.221  x74
    sx=3.78085  |sy/sx|=1.5000   29.630° = fov 0.402  x34

* **X4 honours `<fov>` 2.21**, giving 163° and therefore **±27.5° of yaw** for
  the vertex-stage rotation of #33.
* **Three independent methods agree**: screenshot registration 2.209, this log
  2.210, asked 2.21. The registration was done with no layer instrument at all,
  which is what makes the agreement worth something.
* **`|sy/sx| = 1.0000` against a 1.0000 eye aspect** — the field is widened, not
  stretched. That was an assumption until this run.
* The fov camera is now the **most** sampled block (x202, against 148 for the
  camera that ignores `<fov>`). It was always dominant; two filters were hiding
  it. 656 changes across 123 slots, against 38 and 28 before the fixes.

**What it does NOT establish — and this is the load-bearing caveat.** It says
nothing about the cost of a wide field. Compare the last-phase medians:

    fov 1.4917 (156b):  17.23 ms  ->  6.92 ms
    fov 2.21   (155) :  17.26 ms  ->  6.94 ms
    fov 2.21   (158) :  17.21 ms  ->  6.80 ms

A 2.4× increase in rendered solid angle, and the frame time matches to 0.3% with
the wide runs marginally *faster*. That is not a finding that widening is free;
it is the same alarm as the earlier ~17.3 ms plateau — **agreement where there
must be a difference means the instrument is not measuring the knob.** 17.2 ms is
58 fps, which is the shape of a vsync or frame-rate cap. **Performance at wide
fields is UNMEASURED**, and on a project whose first constraint is "performance
is king" that is the next thing worth a run, with the cap ruled out first.

## `stage15-offaxis-emission` — takes 164a / 164b / 164c

The off-axis affine of #35 is emitted by both vertex patches and measured
correct, per view, on real frames. Scorer PASS on all three. **A state is code
and knobs**: the affine is OFF unless `X4VR_OFFAXIS` is set, and with it unset
the emitted shader words are byte-identical to the pre-#35 build, so every
earlier tag in this file still reproduces from this commit.

    X4VR_TAKE=164a-OABASE X4VR_STEREO=1 X4VR_BINDLESS_PATCH=1 X4VR_DUMP_MATRICES=1 X4VR_RES=1408x1408 X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_SBS_LAYERS=2 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_LOG=/tmp/x4vr-take164a.log X4VR_MASK_PRESENT=1 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 ./launch/x4vr-launch.sh

    X4VR_TAKE=164b-OAIDENT X4VR_STEREO=1 X4VR_BINDLESS_PATCH=1 X4VR_DUMP_MATRICES=1 X4VR_RES=1408x1408 X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_SBS_LAYERS=2 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_LOG=/tmp/x4vr-take164b.log X4VR_MASK_PRESENT=1 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_OFFAXIS="-55,55,55,-55" X4VR_BINDLESS_MIRROR=1 ./launch/x4vr-launch.sh

    X4VR_TAKE=164c-OACANT X4VR_STEREO=1 X4VR_BINDLESS_PATCH=1 X4VR_DUMP_MATRICES=1 X4VR_RES=1408x1408 X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_SBS_LAYERS=2 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_LOG=/tmp/x4vr-take164c.log X4VR_MASK_PRESENT=1 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_OFFAXIS="-54,40,44,-55" X4VR_BINDLESS_MIRROR=1 ./launch/x4vr-launch.sh

**What it establishes:**

* **The identity control is exact.** 164b asks for a symmetric target at X4's
  own half-angle, which is arithmetically a no-op, and the picture is
  indistinguishable from 164a: `A_x` and `A_y` within 0.001 of 1, `B_x` and
  `B_y` within 0.0014 of 0, every one of those a single step of the estimator's
  resolution.
* **The canted target lands on all eight predicted coefficients.** Predicted
  `A_x=1.2892 B_x=±0.2425 A_y=1.1931 B_y=−0.1932`; the 2D fit returns exactly
  those in view 1 and moves only `A_x` by 0.6% in view 0. The predicted warp
  lifts correlation 0.219→0.647 and 0.233→0.595.
* **`B_x` reverses sign between the views and nothing else does** — the per-view
  selection works, not merely the affine.
* **`baked-sx=0`** in all three: every world module reads sx live, so none was
  left rendering X4's frustum while its neighbours rendered the target's.
* Frame time is unchanged: 6.70 / 6.74 / 6.80 ms gameplay median. The affine is
  ~30 vertex-shader instructions and does not show against a 1408² eye.

**What it does NOT establish.** Nothing about the headset. The layer still
declares a symmetric ±55° field (piece 2) and still renders 1408² per eye
(piece 3), so in VR the declaration and the render disagree with the affine on
purpose. 164c is a flatscreen measurement of a shader transform. Reading it as
"off-axis works in VR" would be reading three pieces from one.

**Reproducing the measurement** (the screenshots are X4's rendered output and
are not committed):

    python3 tools/register_affine.py --self-check
    python3 tools/register_affine.py /tmp/x4-164a.jpg /tmp/x4-164b.jpg 0.0 0.72
    python3 tools/register_affine.py --verify /tmp/x4-164a.jpg /tmp/x4-164c.jpg 1.2892 0.2425 1.1931 -0.1932 0.0 0.55

## `stage17-classify-x4s-bytes` — take 197

The layer classifies the module **X4 sent**, not the one it had just written.
Scorer PASS, and the two independent numbers agree to the module.

    X4VR_POSE_ROTATE=1 X4VR_TAKE=197-CLASSIFY-FIX X4VR_STEREO=1 X4VR_BINDLESS_PATCH=1 X4VR_SHEAR_LIGHTS=1 X4VR_DUMP_MATRICES=1 X4VR_RES=1408x1408 X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_SBS_LAYERS=2 X4VR_POSE=1 X4VR_POSE_YAW=20 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_LOG=/tmp/x4vr-take197.log X4VR_PIPE_INVENTORY=1 X4VR_MASK_PRESENT=1 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_MV_INVENTORY=1 ./launch/x4vr-launch.sh

**The defect it fixes.** `patch_vertex_pose_rotate` emits an access chain into
camera-block member 1 inside the vertex function, and `classify()`'s wide
reading treats an access to member 0, 1, 7 or 8 there as proof of world
geometry (task #48). The layer then classified `code`, which by that point
holds `pose_code` — so the patch manufactured the exact evidence the classifier
looks for. Live from take 195, when #49's fix made the wide reading the default.

**What it establishes, from this run:**

* **`classify  19 procedural module(s) seen, 0 of them also reported World`.**
  X4 has zero World-and-procedural modules — 0 of 409 dumps under either
  reading — so any nonzero count is proof the classification ran on our bytes.
  Takes 195 and 196 each reported **14**, and both were scored PASS before the
  section existed.
* **The paths balance to the module.** `live-sx 322 → 294` (−28),
  `mvp-sx 14 → 12` (−2), `clip 14 → 44` (+30). Exactly **30** modules moved off
  the World paths, which is the count predicted offline from the dumps before
  the run.
* **rp #31/#32 read correctly now:** `(World,procedural,live-sx)` →
  `(NonWorld,MONO,procedural,clip)`. Kind, patch path and the mono verdict all
  change together, which is what a screen-space quad should get.
* **No regression in #49.** `clip=1 cam-pos=0` still holds, so #49 was *not*
  passing because of this defect. That was the named risk and it did not happen.

**What it does NOT establish.** Nothing about the x=791 seam, and that was
predicted before the run: edges at x=360 and x=792, separation **432 px**
against the law's 432.1 — **byte-identical to take 195**. The fix does not move
it. It does retire take 196's +4.9 px as the `X4VR_SHEAR_NODEPTH` knob's
perturbation rather than the seam wandering, since 195 and 197 agree exactly
across a code change.

**A state is code and knobs.** The fix has no knob: it is unconditional, and
`X4VR_SHEAR_LIGHTS=0` still selects the narrow reading, which never flipped, so
every pre-195 tag reproduces from this commit unchanged.

**Reproducing the seam measurement** (X4's rendered output is not committed):
median signed column-to-column step over all rows of the left eye — a seam is a
coherent full-height discontinuity, scene edges are local and cancel. Compare
the guard-to-seam *separation*, never absolute x: the PNGs differ in height and
content cross-correlation over three bands returned dx = −5, 0, −3.

## `stage18-seam-laws-confirmed` — takes 199 and 200

The x=791 seam is settled as **geometry, not a defective transform**. Two runs,
both scorer PASS, each answering a question the other cannot.

    X4VR_POSE_ROTATE=1 X4VR_TAKE=199-YAW-ZERO X4VR_STEREO=1 X4VR_BINDLESS_PATCH=1 X4VR_SHEAR_LIGHTS=1 X4VR_DUMP_MATRICES=1 X4VR_RES=1408x1408 X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_SBS_LAYERS=2 X4VR_POSE=1 X4VR_POSE_YAW=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_LOG=/tmp/x4vr-take199.log X4VR_PIPE_INVENTORY=1 X4VR_MASK_PRESENT=1 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_MV_INVENTORY=1 ./launch/x4vr-launch.sh

    X4VR_POSE_ROTATE=1 X4VR_TAKE=200-FOV-175 X4VR_STEREO=1 X4VR_BINDLESS_PATCH=1 X4VR_SHEAR_LIGHTS=1 X4VR_DUMP_MATRICES=1 X4VR_RES=1408x1408 X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_SBS_LAYERS=2 X4VR_POSE=1 X4VR_POSE_YAW=20 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_LOG=/tmp/x4vr-take200.log X4VR_PIPE_INVENTORY=1 X4VR_MASK_PRESENT=1 X4VR_IPD=0.064 X4VR_FOV=1.75 X4VR_BINDLESS_MIRROR=1 X4VR_MV_INVENTORY=1 ./launch/x4vr-launch.sh

**What they establish:**

* **199 (θ=0):** both edges fall to or below background — x=359 to 6.8% of rows
  with 1181 columns beating it, x=791 to 12.2% — against 58.5% and 62.7% at
  θ=20. `X4VR_FOV=1.4917` was on throughout, so **the widened field alone does
  not make the seam; it needs the rotation.** The machinery still ran and
  computed identity (`pose_rotate()` reads only `X4VR_POSE_ROTATE`; the value
  is guarded by `yaw != 0`), so this is the rotation's VALUE, not its presence.
* **200 (fov 1.75, sx 0.47650):** guard edge predicted 374.1, measured **374**;
  seam predicted 763.1, measured **763**. Both **−0.1 px**, and they moved in
  **opposite directions** — guard right, seam left. Predictions were committed
  to docs before the run.

**Why the pair matters more than either alone.** 199 varies θ with `sx` fixed;
200 varies `sx` with θ fixed. Together the two laws are pinned against two
independent variables, and opposite-direction motion rules out every alignment
confound that made takes 195–198 hard to read.

**What they do NOT establish.** Nothing about whether the seam is *acceptable*
— only what it is. The guard edge is the boundary of what a widened render can
supply after rotation, and closing it is a design question (render wider, or
accept the band), not a bug hunt.

**A state is code and knobs.** Neither run adds one: 199 sets an existing knob
to 0, 200 sets an existing knob to 1.75, and the default configuration is
unchanged.

**Reproducing the measurement** (X4's rendered output is not committed): count
the **fraction of rows** carrying a sign-consistent column-to-column step, not
the median over rows — the median needs the seam to span >50% of the height and
returns a false ABSENT when a station covers part of the view.

## Take 274 — `take-274-canvas-far`: the UI fuses everywhere it has a HUD

**A state is code and knobs**, and this one is knobs: no code changed between
take 273 and take 274. The single variable is `X4VR_CANVAS_M`, 0.7 -> 1000.

    X4VR_WATCH_SAY='burst dumps' X4VR_TAKE=274-CANVASFAR X4VR_CANVAS_M=1000 \
    X4VR_STEREO=1 X4VR_BINDLESS_PATCH=1 X4VR_H=2816 X4VR_DECLARE_RENDERED_POS=1 \
    X4VR_W=5632 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_RES=2816x2816 \
    X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 \
    X4VR_HEADLOOK=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=0 \
    X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_MV_DUMP=/tmp/x4vr-t274 \
    X4VR_UI_DUMP=1800:6:150 X4VR_POSELOG=1 X4VR_WATCH=1 X4VR_UI_WGATE_W1=0 \
    X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_PROJ_INVPROJ=1 \
    X4VR_LOG=/tmp/x4vr-take274.log X4VR_WATCH_WANT='ui dump: burst frames' \
    X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_IPD=0.064 X4VR_FOV=1.4917 \
    X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_MV_INVENTORY=1 X4VR_CAMLOOP=1 \
    X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh

**Both halves of the prediction landed, and both were committed to docs before
the run.** Predicted: the corners fuse, and the cockpit HUD detaches. Patola:

> all the places where there is HUD (3D menu screen, savegame loadscreen,
> cockpit map, ESC menu), it fuses perfectly. Only thing now is that the cockpit
> HUD appears at infinity which feels really odd (specially the lower left panel
> that occludes the cockpit whilst looking distant).

**The regression names its own mechanism: an occlusion/disparity conflict.** The
lower-left panel is DRAWN OVER the cockpit, so occlusion says "in front", while
0.0 px of disparity says "at infinity". Two depth cues in direct contradiction,
which is why it reads as odd rather than merely far.

**So 0.70 m was never wrong — it was right for the wrong scope.** What the
canvas must match is whatever is BEHIND it, and that differs by context:

    start menu / loadscreen / map / ESC   world behind is at infinity  -> far
    cockpit HUD                           cockpit at 0.32-1.40 m       -> ~0.7

Take 273's recording is what established the first row: the start menu's
backdrop measured `dx = 0` at peaks 0.97-0.99. One global constant cannot serve
both rows, and that is #57 restated.

**Scored, and it does not regress anything measured.** `canvas 1000.000 m ->
s=0.00002 NDC, 0.0 px`; 1 variant built, 0 REFUSED, swapped into 8 stages;
15953 layers submitted; GAMEPLAY **11.67 ms (86 fps)**, faster than 273's
33.43 ms — the canvas distance is two floats in a matrix that is uploaded
either way, so read that as scene difference, not as a saving.

**Two standing FAILs carried unchanged from takes 272 and 273**, identical
across the whole family, so they do not distinguish this state: the pose falls
back to identity once after being driven, and `X4VR_ROLL_STEREO` is set while
`X4VR_POSE=0` leaves the roll channel unpatched.

**What this state does NOT establish.** Patola reports *"lots of jitter when
glancing around, but maybe that's on the telemetry, had it before too."* This
run carries `X4VR_MV_DUMP` and `X4VR_UI_DUMP=1800:6:150`, and a dump burst
stalls the frame — so the jitter is NOT attributable from this take. It needs a
dumpless repeat before it is called a defect or dismissed as one.

## Take 325 — `take-325-shadows-fixed`: #70 fixed, 110° with stable shadows

**#70 was X4's, not ours.** X4's cascade fit sized each cascade sideways by
1/tan(field/2) where the frustum needs tan(field/2). The fix,
`X4VR_CSM_COVER=0.663`, retargets the fit's four reads of X4's aspect globals
at divisors that give vanilla's coverage at our field. It is the project's
first write to X4's code, approved by Patola on 2026-10-06. The fix was
proven by a CONTROL/FIX A/B flatscreen (take 324) and in the headset (take
325): X4's own sizing fades with the head, ours holds, and both eyes agree.
This state **undoes the take-320 workaround** (`X4VR_FOV=1.24` and its black
edges); the field is back at 110°. Head translation stays OFF (take 320's
pivot fix).

The line, with the A/B knob removed (FIX always). Set X4VR_TAKE and X4VR_LOG
per run:

    X4VR_HEADLOOK_LAGLOG=1 X4VR_TAKE=<n> X4VR_CANVAS_M=1000 \
    X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 \
    X4VR_BINDLESS_PATCH=1 X4VR_H=2816 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=5632 \
    X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HEADLOOK_WRITE=1 \
    X4VR_RES=2816x2816 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 \
    X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 \
    X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 \
    X4VR_POSELOG=1 X4VR_WATCH=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 \
    X4VR_SBS=1 X4VR_PROJ_INVPROJ=1 X4VR_CAMDIFF=1 X4VR_LOG=/tmp/x4vr-take<n>.log \
    X4VR_CAMSTAMP=1 X4VR_DECLARE_RENDERED_ROT=2 X4VR_MASK_PRESENT=1 \
    X4VR_UI_FOV=1.0 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_CSM_COVER=0.663 \
    X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=0 \
    X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh

WiVRn, configuration 1. `X4VR_CAMDIFF=1` stays: the scorer's `csmfit` block
judges the cascade X4 drew from it.

**Scored (take 325, A/B form of this line).**

* csmfit: CONTROL cascade-0 sx 0.47211 (54/54), FIX 0.22954 (53/53).
* Frame time per arm within noise (+1.5%); GAMEPLAY 13.83 ms (72 fps).
* hwrite follows the head (yaw p90 3.44°), sway 0.00°, hover with head-look
  on, roll 9/9.
* No X4 or gamescope core.

**Open, carried:**

* The pace deficit (#33).
* The cursor moves with the head.
* Head translation via camera+0x5a0.
* Black edges at 110° not explicitly confirmed gone (asked after take 325).

## Take 333 (2026-10-27) — tag take-333-steering-a — the shipping line until take 339

Patola: *"it feels very natural this way, and the cursor when steering mode
is off too. This was what I was achieving to get and now I am sure this is
what is needed. We won't need mode B."*

`score_run.py` PASS over a 38-minute session.
* Steering A: drawn in 56,462 frames; 172 with the nose behind the eye, where
  nothing is drawn. The pointer was recentred at 25/25 engagements.
* Menus 20/20 centred, csmfit 615/615, tracking p90 0.88°/0.28°.

The shipping line is take 333's with **X4VR_STEER=a**. Take 333 itself ran
`b` and toggled once to A. X4VR_TAKE goes first:

    X4VR_TAKE=<n> X4VR_STEER=a X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_LAGLOG=1 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=2816 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=5632 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HEADLOOK_WRITE=1 X4VR_RES=2816x2816 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_POSELOG=1 X4VR_WATCH=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_PROJ_INVPROJ=1 X4VR_CAMDIFF=1 X4VR_LOG=/tmp/x4vr-take<n>.log X4VR_CAMSTAMP=1 X4VR_DECLARE_RENDERED_ROT=2 X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh

## Take 339 (2026-10-28) — tag take-339-foot-menus — the shipping line until take 354

Walking mode B joins the shipping line. Patola chose B after take 335 (*"B
looks more natural to me so that would be my choice"*). Take 338 confirmed it:
*"head turning seems to work perfectly, and I can use W and walk in the
direction of the body while looking sideways"*. Take 339 found the on-foot
submenus and NPC dialogs right with the cursor through the canvas (A).

* **What it is:** off the pilot seat the head looks around independently and
  the mouse and arrows turn the body. It is the code patch Patola approved
  for B, and walking needs X4VR_HEADLOOK_FOOT=1.
* **Without the knob**, walking falls back to take 335's behaviour: a window
  fixed in front, turned by the mouse.
* **A stays open** as his fallback (the body follows the head) if B feels
  wrong after more play.

`score_run.py` PASS (takes 338 and 339). Cockpit tracking p90 0.91°/1.87°.
Body −0.115°/count on mouse-look windows in both takes.

The shipping line is take 333's with **X4VR_HEADLOOK_FOOT=1** added. The
take-only instruments (X4VR_FOOTLOG, the cursor A/Bs) stay off it:

    X4VR_TAKE=<n> X4VR_HEADLOOK_FOOT=1 X4VR_STEER=a X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_LAGLOG=1 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=2816 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=5632 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HEADLOOK_WRITE=1 X4VR_RES=2816x2816 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_POSELOG=1 X4VR_WATCH=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_PROJ_INVPROJ=1 X4VR_CAMDIFF=1 X4VR_LOG=/tmp/x4vr-take<n>.log X4VR_CAMSTAMP=1 X4VR_DECLARE_RENDERED_ROT=2 X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh

## Take 354 (2026-10-28) — tag take-354-external-head — THE SHIPPING LINE

The external views join the shipping line (release `v0.9.3`). Patola: *"F2,
F3 and F4 now worked perfectly, I could even click elements inside the
cameras. F6 didn't -- it's still inside a window."*

* **What it is:** in F2/F3/F4 the head turns X4's camera inside the view, so
  each is the whole scene. It is the code patch Patola approved for take 354
  (two sites in 0x1929f70), and it needs X4VR_HEADLOOK_EXTERNAL=1.
* **Without the knob** the external views are a window fixed in front, as in
  v0.9.2. F6 (the cinematic camera) is a window either way.

`score_run.py` PASS: both external periods composed and declared within
0.01 s; X4's early return was the path every time (747,225 and 1,321,422),
the orbit compose never.

The run, verbatim:

    X4VR_HEADLOOK_LAGLOG=1 X4VR_TAKE=354 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=2816 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=5632 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HEADLOOK_WRITE=1 X4VR_RES=2816x2816 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_POSELOG=1 X4VR_WATCH=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_PROJ_INVPROJ=1 X4VR_CAMDIFF=1 X4VR_HEADLOOK_FOOT=1 X4VR_LOG=/tmp/x4vr-take354.log X4VR_CAMSTAMP=1 X4VR_DECLARE_RENDERED_ROT=2 X4VR_STEER=a X4VR_FOOTLOG=1 X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh

The shipping line is take 339's with **X4VR_HEADLOOK_EXTERNAL=1** added
(X4VR_FOOTLOG stays a take-only instrument):

    X4VR_TAKE=<n> X4VR_HEADLOOK_EXTERNAL=1 X4VR_HEADLOOK_FOOT=1 X4VR_STEER=a X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_LAGLOG=1 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=2816 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=5632 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HEADLOOK_WRITE=1 X4VR_RES=2816x2816 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_POSELOG=1 X4VR_WATCH=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_PROJ_INVPROJ=1 X4VR_CAMDIFF=1 X4VR_LOG=/tmp/x4vr-take<n>.log X4VR_CAMSTAMP=1 X4VR_DECLARE_RENDERED_ROT=2 X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh

## Take 358 (2026-10-29) — tag take-358-f6-tv — v0.9.4 on the take 354 shipping line

The shipping line is unchanged (take 354's). Take 358 confirmed v0.9.4's code
(v0.9.3 + 679e52c: the external-view head stands down with the HUD down, so
F6 entered from F4 is a steady window). The binary that ran also carried
a1f681a, inert in this configuration and reverted in 83e8bf2. `score_run.py`
PASS (re-scored after the revert).

    X4VR_HEADLOOK_LAGLOG=1 X4VR_TAKE=358 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=2816 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=5632 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HEADLOOK_WRITE=1 X4VR_RES=2816x2816 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_POSELOG=1 X4VR_WATCH=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_PROJ_INVPROJ=1 X4VR_CAMDIFF=1 X4VR_HEADLOOK_FOOT=1 X4VR_LOG=/tmp/x4vr-take358.log X4VR_CAMSTAMP=1 X4VR_DECLARE_RENDERED_ROT=2 X4VR_STEER=a X4VR_FOOTLOG=1 X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh

## Take 359 (2026-10-29) — tag take-359-f6-overlay — v0.9.5 on the take 354 shipping line

The shipping line is unchanged. Take 359 confirmed v0.9.5's code (b4197a8):
F6's overlay at the full window through twin pipelines (16 built, 0 failed,
bound in every F6 period), F4→F6 steady, the right-click menu unchanged.
`score_run.py` PASS.

    X4VR_HEADLOOK_LAGLOG=1 X4VR_TAKE=359 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=2816 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=5632 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HEADLOOK_WRITE=1 X4VR_RES=2816x2816 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_POSELOG=1 X4VR_WATCH=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_PROJ_INVPROJ=1 X4VR_CAMDIFF=1 X4VR_HEADLOOK_FOOT=1 X4VR_LOG=/tmp/x4vr-take359.log X4VR_CAMSTAMP=1 X4VR_DECLARE_RENDERED_ROT=2 X4VR_STEER=a X4VR_FOOTLOG=1 X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh

## Take 375 (2026-10-30) — tag take-375-hud-split — v0.9.6, THE SHIPPING LINE

HUD clicking joins the shipping line (release `v0.9.6`). Patola: *"It
worked. Used the lower HUD successfully with highlights and clicking (the
four elements -- left panel, radar in the center, right panel, and dialogue
choices in the center), mouse mode worked both when looking straight and
looking to the side, steering mode too. Map still perfect."*

* **What it adds to take 354's line:**
  * **X4VR_HEAD_6DOF=1**: the lean, in the world shaders (take 362).
  * **X4VR_STEER_PICK=1**: X4 targets at the steering ring (take 367).
  * **X4VR_HUD_MOUSE=1**: the HUD and the markers answer where drawn
    (takes 374/375).
  * The pointer recentre after a load needs no knob.
* **The instruments** (X4VR_HOVERLOG, X4VR_FOOTLOG) stay take-only.

`score_run.py` PASS: 26236 perspective layer picks scaled, 11457 of 11471
steering rays shifted, GAMEPLAY 11.67 ms.

The run, verbatim:

    X4VR_HEADLOOK_LAGLOG=1 X4VR_TAKE=375 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=2816 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=5632 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HUD_MOUSE=1 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HEADLOOK_WRITE=1 X4VR_RES=2816x2816 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_STEER_PICK=1 X4VR_POSELOG=1 X4VR_WATCH=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_PROJ_INVPROJ=1 X4VR_CAMDIFF=1 X4VR_HEADLOOK_FOOT=1 X4VR_LOG=/tmp/x4vr-take375.log X4VR_CAMSTAMP=1 X4VR_DECLARE_RENDERED_ROT=2 X4VR_HOVERLOG=1 X4VR_STEER=a X4VR_FOOTLOG=1 X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_HEAD_6DOF=1 X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh

The shipping line (take 354's plus the three knobs; the logging instruments
kept so a run can be scored):

    X4VR_TAKE=<n> X4VR_HEAD_6DOF=1 X4VR_STEER_PICK=1 X4VR_HUD_MOUSE=1 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HEADLOOK_FOOT=1 X4VR_STEER=a X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_LAGLOG=1 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=2816 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=5632 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HEADLOOK_WRITE=1 X4VR_RES=2816x2816 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_POSELOG=1 X4VR_WATCH=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_PROJ_INVPROJ=1 X4VR_CAMDIFF=1 X4VR_LOG=/tmp/x4vr-take<n>.log X4VR_CAMSTAMP=1 X4VR_DECLARE_RENDERED_ROT=2 X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh

**The play line:** the same behaviour with the per-frame logging and the
instruments off (X4VR_HEADLOOK_LAGLOG, X4VR_POSELOG, X4VR_CAMSTAMP,
X4VR_CAMDIFF, X4VR_WATCH). X4VR_CAMREAD/X4VR_CAMLOOP stay: they close
head-look's loop on X4's camera. The log keeps start-up and event lines
only, enough for a bug report:

    X4VR_HEAD_6DOF=1 X4VR_STEER_PICK=1 X4VR_HUD_MOUSE=1 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HEADLOOK_FOOT=1 X4VR_STEER=a X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=2816 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=5632 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HEADLOOK_WRITE=1 X4VR_RES=2816x2816 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_PROJ_INVPROJ=1 X4VR_LOG=/tmp/x4vr-play.log X4VR_DECLARE_RENDERED_ROT=2 X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh

## Take 378 (2026-10-31) — tag take-378-map-pool — v0.9.7 on the take 375 shipping line

The shipping line is unchanged (take 375's, 2816² per eye). Take 378 ran it
at 4224² with two instruments, to confirm v0.9.7's code (4936e46):
* the lower HUD stays put at any size (`<hudscale>off</hudscale>`);
* the map draws at 4224², flat (the pool rule).

Patola: *"It worked! The map was presented perfectly."* `score_run.py` PASS:
`mvpool` one signature, the map target created once, `memlog` 0 failures.

    X4VR_HEADLOOK_LAGLOG=1 X4VR_TAKE=378 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=4224 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=8448 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HUD_MOUSE=1 X4VR_HEADLOOK_WRITE=1 X4VR_RES=4224x4224 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_MEMLOG=1 X4VR_HEADLOOK_KP=0.25 X4VR_STEER_PICK=1 X4VR_POSELOG=1 X4VR_WATCH=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_PROJ_INVPROJ=1 X4VR_CAMDIFF=1 X4VR_HEADLOOK_FOOT=1 X4VR_LOG=/tmp/x4vr-take378.log X4VR_CAMSTAMP=1 X4VR_DECLARE_RENDERED_ROT=2 X4VR_STEER=a X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_MV_INVENTORY=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_HEAD_6DOF=1 X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh

A larger eye is the shipping line with X4VR_W, X4VR_H and X4VR_RES changed
together (X4VR_W = 2 x X4VR_H, X4VR_RES = X4VR_H x X4VR_H). Above ~4068² the
map is flat; at 4224² SteamVR garbles the image (WiVRn does not).


## Take 380 (2026-10-31) — FSR 1 in both eyes, on the take 375 shipping line

The shipping line is unchanged. Take 380 ran it at 4224² per eye with FSR
quality and two instruments, to confirm a962731 (X4VR_FSR_STEREO, on by
default).

Patola: *"It worked phenomenally well. Smooth gameplay… Crystal clear
graphics. I saw images in each eye every time with correct depth."*

`score_run.py` PASS:
* `fsr`: 2 passes patched and 0 refused; eye-covering dispatches doubled;
* GAMEPLAY 13.24 ms (76 fps). Native at the same size measured 29.1 ms.

    X4VR_TAKE=380 X4VR_HEAD_6DOF=1 X4VR_STEER_PICK=1 X4VR_HUD_MOUSE=1 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HEADLOOK_FOOT=1 X4VR_STEER=a X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_LAGLOG=1 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=4224 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=8448 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HEADLOOK_WRITE=1 X4VR_RES=4224x4224 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_POSELOG=1 X4VR_WATCH=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_PROJ_INVPROJ=1 X4VR_CAMDIFF=1 X4VR_UPSCALE=fsr_quality X4VR_COMPLOG=1 X4VR_MV_INVENTORY=1 X4VR_LOG=/tmp/x4vr-take380.log X4VR_CAMSTAMP=1 X4VR_DECLARE_RENDERED_ROT=2 X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh

To play without the instruments, drop X4VR_COMPLOG=1 and X4VR_MV_INVENTORY=1.
X4VR_UPSCALE takes X4's FSR 1 modes: fsr_ultra_quality, fsr_quality,
fsr_balanced and fsr_performance. FSR 3 (fsr3_*) is not yet handled per eye.

## Take 383 (2026-10-31) — FSR 3 in both eyes, on the take 375 shipping line

The shipping line is unchanged. Take 383 ran it at 4224² per eye with FSR 3
Balanced and two instruments, to confirm 3fee0f4 (X4VR_FFX_STEREO, on by
default).

Patola: *"FSR3 seems to be working well now, I saw no smearing, no
jittering, no artifacts. It seems to be as good as FSR1."*

`score_run.py` PASS:
* `ffx`: 22 FidelityFX modules; 111,312 dispatches run again for the right
  eye; 1 view kept as the left eye's (the LUT);
* GAMEPLAY 16.72 ms (60 fps).

    X4VR_HEADLOOK_LAGLOG=1 X4VR_TAKE=383 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=4224 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=8448 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HUD_MOUSE=1 X4VR_HEADLOOK_WRITE=1 X4VR_RES=4224x4224 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_UPSCALE=fsr3_balanced X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_STEER_PICK=1 X4VR_POSELOG=1 X4VR_WATCH=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_COMPLOG=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_PROJ_INVPROJ=1 X4VR_CAMDIFF=1 X4VR_HEADLOOK_FOOT=1 X4VR_LOG=/tmp/x4vr-take383.log X4VR_CAMSTAMP=1 X4VR_DECLARE_RENDERED_ROT=2 X4VR_STEER=a X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_MV_INVENTORY=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_HEAD_6DOF=1 X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh

To play without the instruments, drop X4VR_COMPLOG=1 and X4VR_MV_INVENTORY=1.
The upscaler choices are in the README, *Resolution and upscaling*.

## Take 384 (2026-10-31) — tag take-384-pause-key — v0.9.8 on the take 375 shipping line

The shipping line is unchanged (2816² per eye, no upscaler). Take 384 ran it
at 4224² per eye with FSR 3 Balanced and two instruments, to confirm ca8e364:
* the Pause key keeps the cockpit and walking immersive;
* FSR 3 runs in both eyes.

Patola: *"It worked! We have the pause fix and FSR3 implemented."*

`score_run.py` PASS:
* `pause`: 2 Pause-key pauses kept immersive, 1 ESC-menu pause as the
  window;
* `ffx`: 1 view kept as the left eye's;
* GAMEPLAY 17.31 ms.

    X4VR_HEADLOOK_LAGLOG=1 X4VR_TAKE=384 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=4224 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=8448 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HUD_MOUSE=1 X4VR_HEADLOOK_WRITE=1 X4VR_RES=4224x4224 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_UPSCALE=fsr3_balanced X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_STEER_PICK=1 X4VR_POSELOG=1 X4VR_WATCH=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_COMPLOG=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_PROJ_INVPROJ=1 X4VR_CAMDIFF=1 X4VR_HEADLOOK_FOOT=1 X4VR_LOG=/tmp/x4vr-take384.log X4VR_CAMSTAMP=1 X4VR_DECLARE_RENDERED_ROT=2 X4VR_STEER=a X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_MV_INVENTORY=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_HEAD_6DOF=1 X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh

To play without the instruments, drop X4VR_COMPLOG=1 and X4VR_MV_INVENTORY=1.
For the shipping size, set X4VR_H=2816 X4VR_W=5632 X4VR_RES=2816x2816, and
choose or drop X4VR_UPSCALE (README, *Resolution and upscaling*).

## Take 385 (2026-10-31) — Phase 0: the shipping line is the default

    X4VR_TAKE=385 X4VR_LOG=/tmp/x4vr-take385.log ./launch/x4vr-launch.sh

That is the whole command, at 2816² per eye, native. launch/defaults.conf
supplies the other 47 values; the log's `env: run =` line lists them all.
`score_run.py` PASS (after the csmfit gate fix), GAMEPLAY 11.79 ms (85 fps).
Patola: *"All working."*

For larger eyes, set X4VR_H alone (e.g. `X4VR_H=4224`) and add
`X4VR_UPSCALE=<mode>` to upscale (no upscaler by default since decision 6's
second revision, 8c6813f).

## Take 399 (2026-11-01) — tag take-399-pose-ring — v0.9.9

    X4VR_TAKE=399 X4VR_LOG=/tmp/x4vr-take399.log ./launch/x4vr-launch.sh

The bare launcher, as take 385. Code 0b2fe36: one pose per X4 frame and a
pose ring of 256, the fragment reconstruction undoing the seated forward
offset, the mvp route rolled. Patola: no flicker standing, leaning, walking,
seated, in the Manticore and the Hyperion. The scorer's `pose-ring` line
measured up to 94 command buffers per frame and failed the 256-region ring
on 1289 early reuses. Take 400 (1024 regions, e036a65): no flicker anywhere
by Patola's eye, but 202 reuses 1-2 frames old — regions whose holder kept
publishing (a buffer submitted again without re-recording). Take 401 (an
age rule: skip regions published within 3 frames): no flicker, 0 young
reuses, 26936 resubmits without re-recording, but 5138 publishes into a
region the ring had handed on (buffers resubmitted every few frames).
v0.9.9's ring holds each region until its buffer is recorded again or
freed.

## Take 402 (2026-11-01) — v0.9.9 (code 963fb64)

    X4VR_TAKE=402 X4VR_LOG=/tmp/x4vr-take402.log ./launch/x4vr-launch.sh

Patola: *"no issues whatsoever"* (Manticore, Hyperion, cockpit, map, Pause,
ESC). `score_run.py` PASS: build v0.9.9 in both libraries; `pose-ring` 1024
regions, up to 75 command buffers per frame, 207 regions held at most,
33,720 resubmits without re-recording, 0 forced, 0 shared.

## Takes 403 and 404 (2026-11-05) — the launcher's launch path (code 8b650cb)

    X4VR_TAKE=403 X4VR_LOG=/tmp/x4vr-take403.log build/launcher/x4vrmod run

Take 404: Steam's launch options set to `<build>/launcher/x4vrmod run %command%`.
The settings are take 402's: a dry run with a stub gamescope differed only in the take
number, the log path and the launcher's two new variables (`X4VR_GAME`,
`X4VR_NEEDS_STEAM`). Patola: both worked perfectly. `score_run.py` PASS on both. Take
404's log went to `~/.local/state/x4vrmod/logs/`. One difference from Steam: a brief
Egosoft logo at the start, because Steam's command didn't carry our
`-skipintro -nocputhrottle -nosoundthrottle`. Since 2026-11-07 it does (`docs/packaging-plan.md`,
which also has what the command really is).

## Takes 405 and 406 (2026-11-05) — from the window (code bf7baf6)

Started with Play in `x4vrmod-launcher`, with the settings of take 402. Take 405 is two
normal sessions; take 406 ticks Debug log, in a session with take 375's six instruments, and
Report a bug made a report from it: 5.5 MB of log in a 454 KB archive, with the user name,
computer name, home path and Steam number appearing 0 times. Patola: all worked, with a
report made as he'd make one for real. `score_run.py` PASS on the second normal session and
on the debug one. The first normal session failed one rule, which was the rule's fault: a
0.71 s moment with the HUD down on leaving an external view read as F6, the same as take
390's 1.23 s. A real F6 binds within 3 ms and stays up for tens of seconds, so the rule now
needs 2 s; take 358, the bug it was written for, stayed 39.74 s and still fails.

## Takes 407 to 411 (2026-11-06) — GOG, the loading screen, the headset's eye distance

Each started with Play in `x4vrmod-launcher`, setup 5 with WiVRn.

* **Take 409, Steam (code 344237d):** PASS. Our loading screen didn't show, which led to
  `x4vr_loadart.hpp`.
* **Take 408, GOG (code 344237d):** on foot from start to end, because a new game's keys were
  different and Patola didn't board. One FAIL, the scorer's: no seat, so no lean to latch. It
  now reads the injector's count of ticks in the seat.
* **Take 410, GOG, debug (code a9a14c6), `x4vrmod-20261106-192958-debug.log`:** the first flight on GOG's
  X4. 8774 seated ticks; X4 within 0.06 deg of the head at the median, 0.67 at p90 (yaw); lean on;
  three external views; IPD dial followed from 63.8 down to 62.6 mm and back. One FAIL, the scorer's
  again: a menu on foot before the first seat read as a cockpit menu. Patola: flew, all worked.
* **Take 411, Steam (code a9a14c6), `x4vrmod-20261106-193605.log`:** PASS, dial 63.3 to 63.9 mm.
* **Patola, on both builds:** our picture loads, and not in the vanilla games. In VR X4's window is
  square, so `x4_1_1` shows the whole art with a blurred copy above and below it.

## Take 412 (2026-11-07) — GameMode (code c50fbb1)

Play in `x4vrmod-launcher`, Steam's copy, setup 5 with WiVRn, GameMode ticked. `score_run.py` PASS:
libgamemodeauto is in X4, 1966 seated ticks, lean on, 63.9 mm from the headset.
`x4vrmod-20261107-053934.log`.

## Take 413 (2026-11-07) — Arch's package, started from Steam (code 0aabb8f)

CI's `.pkg.tar.zst` from run 42340791566 installed under `/usr`, Steam's launch options
`x4vrmod run %command%`, GameMode on, setup 5 with WiVRn, 4000 per eye. `score_run.py` PASS,
`x4vrmod-20261107-060732.log`; Patola: "worked perfectly". The log shows the chain to X4 inside the
Steam Linux Runtime, the injector from `/usr/lib/x4vrmod` loaded there and the layer active on X4,
a VR session on its device, 2646 seated ticks, lean on, 63.9 mm from the headset, libgamemodeauto in
X4, and `env: argv = ./X4 -skipintro -nocputhrottle -nosoundthrottle`.

## Take 419 (2026-11-08) — the full-screen menu warp on WiVRn, A/B (uncommitted, on 7ef2dff)

`./launch/x4vr-launch.sh`, setup 5 with WiVRn, Foveated encoding at its default. `score_run.py` PASS,
`/tmp/x4vr-take419.log`; Patola: with the warp on the map was clear, off as before, no discomfort.
The A/B then switched at every full-screen menu (fixed after: only at the map).

```
X4VR_MENU_WARP=ab X4VR_TAKE=419 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=4000 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=8000 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HUD_MOUSE=1 X4VR_HEADLOOK_WRITE=1 X4VR_RES=4000x4000 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_UPSCALE=fsr_quality X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_GAMEMODE=1 X4VR_STEER_PICK=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_LOADING_ART=1 X4VR_PROJ_INVPROJ=1 X4VR_HEADLOOK_FOOT=1 X4VR_LOG=/tmp/x4vr-take419.log X4VR_DECLARE_RENDERED_ROT=2 X4VR_STEER=a X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_HEAD_6DOF=1 X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh
```

## Take 420 (2026-11-08) — the full-screen menu warp on Steam Link, A/B; tagged `take-420-menu-warp`

The same line under SteamVR through Steam Link, setup 5. `score_run.py` PASS, `/tmp/x4vr-take420.log`:
the map opened 5 times, ON OFF ON OFF ON, no possible race. Patola: "very clearly when it was on and
it worked perfectly"; the window stays put in space. The tagged code is this run's ON arm with the
knob and its A/B removed: the warp is the only path, and the line below without `X4VR_MENU_WARP=ab`
is its command.

```
X4VR_MENU_WARP=ab X4VR_TAKE=420 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=4000 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=8000 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HUD_MOUSE=1 X4VR_HEADLOOK_WRITE=1 X4VR_RES=4000x4000 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_UPSCALE=fsr_quality X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_GAMEMODE=1 X4VR_STEER_PICK=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_LOADING_ART=1 X4VR_PROJ_INVPROJ=1 X4VR_HEADLOOK_FOOT=1 X4VR_LOG=/tmp/x4vr-take420.log X4VR_DECLARE_RENDERED_ROT=2 X4VR_STEER=a X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_HEAD_6DOF=1 X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh
```

## Take 424 (2026-11-08) — F6's overlay full and sharp, flying, docked and on foot

SteamVR through Steam Link, setup 5. `score_run.py` PASS, `/tmp/x4vr-take424.log`: 3 cinematic
periods; Patola: "In all cases the overlay was full size and crisp."

```
X4VR_TAKE=424 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=4000 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=8000 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HUD_MOUSE=1 X4VR_HEADLOOK_WRITE=1 X4VR_RES=4000x4000 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_UPSCALE=fsr_quality X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_GAMEMODE=1 X4VR_STEER_PICK=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_LOADING_ART=1 X4VR_PROJ_INVPROJ=1 X4VR_HEADLOOK_FOOT=1 X4VR_LOG=/tmp/x4vr-take424.log X4VR_DECLARE_RENDERED_ROT=2 X4VR_STEER=a X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_HEAD_6DOF=1 X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh
```

## Takes 425 to 437 (2026-11-09 to 2026-11-15) — the loading panel, NVIDIA, the paired declaration; `env: run =` LOST

Their logs were cleaned out of `/tmp` before they were recorded here, so by this file's rule none of
them is known good. What they established, from the notes kept at the time:

* **Takes 425 and 426 (2026-11-09):** the headset's loading panel showed on SteamVR and was refused
  on WiVRn. WiVRn's client reported a size mismatch: the layer's multiview hook had doubled an image
  the runtime made on X4's device.
* **Takes 427 and 427b (2026-11-13):** with the runtime's images left alone, WiVRn took the panel at
  the first try; SteamVR on AMD was fine.
* **Take 429 (2026-11-14), SteamVR on AMD, the rule made per thread:** PASS. None of the panel's 5
  images doubled; 17 runtime images kept single-layer.
* **Takes 432e and 432f (2026-11-14), the RTX 3070 laptop and the Steam Frame, code a2dac2d:** PASS.
  432f was the first DLSS in a headset (`dlss_auto`, 3890 evaluations per eye, none failed). It hung
  on quitting from X4's menu, once.
* **Takes 434 and 434b (2026-11-14), the desktop with SteamVR and WiVRn, code a2dac2d:** PASS.
* **Take 435 (2026-11-15), the Steam Frame through WiVRn, `X4VR_DECLARE_PAIRED_AB=25`:** Patola:
  jitter "VERY clear" unpaired, "smooth as butter" paired. 16% of cockpit frames had been declared with
  a camera up to 2.91 deg off their image. Pairing is on by default since 0f6d272.
* **Takes 436 and 437 (2026-11-15), the Frame on foot and in F2, then a Quest 3:** Patola: "even in
  the quest it made a big difference". Their scorer verdicts weren't kept.

## Take 438 (2026-11-15) — the stray-shots instrument on rc4, an hour of play

`./launch/x4vr-launch.sh` with WiVRn, the instrument uncommitted on rc4 (later the `aimwatch-rc4`
branch). `score_run.py` PASS since the scorer's fix of 2026-11-18, `/tmp/x4vr-take438.log`: 60
minutes, 10 on-foot menus all through the canvas. X4 presented no frame five times, for 10 to 15 s
each, every time right after a full-screen menu closed (saves, by their timing). Its one FAIL before
the fix was the scorer's: on-foot menu 4 opened as one of those gaps began, and the layer switched at
the first frame after it, 13.8 s later. The stray shots didn't come back. `X4VR_AIMWATCH=1` does
nothing on main, which doesn't have the instrument.

```
X4VR_TAKE=438 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_AIMWATCH=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=4224 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=8448 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HUD_MOUSE=1 X4VR_HEADLOOK_WRITE=1 X4VR_RES=4224x4224 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_UPSCALE=fsr_balanced X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_GAMEMODE=1 X4VR_STEER_PICK=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_LOADING_ART=1 X4VR_PROJ_INVPROJ=1 X4VR_HEADLOOK_FOOT=1 X4VR_LOG=/tmp/x4vr-take438.log X4VR_DECLARE_RENDERED_ROT=2 X4VR_STEER=a X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_HEAD_6DOF=1 X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh
```

## Take 439 (2026-11-18) — issue #4's fix under a privileged gamescope (code 3f0cebf)

`./launch/x4vr-launch.sh` from the release build with WiVRn, gamescope given `cap_sys_nice` by
Patola for this run and the capability removed after. `score_run.py` PASS, `/tmp/x4vr-take439.log`
(137 s): the injector reached X4 while gamescope, Xwayland, xkbcomp and gamescopereaper lost it, so
glibc's secure mode did strip `LD_PRELOAD` and the fix put it back; GameMode in X4. Patola: X4
played. Its two window FAILs were the scorer's, reading X4's window line when gamescope had no
injector; fixed before rc5, which is this code plus that fix.

```
X4VR_TAKE=439 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=4224 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=8448 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HUD_MOUSE=1 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HEADLOOK_WRITE=1 X4VR_RES=4224x4224 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_UPSCALE=fsr_balanced X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_GAMEMODE=1 X4VR_STEER_PICK=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_LOADING_ART=1 X4VR_PROJ_INVPROJ=1 X4VR_HEADLOOK_FOOT=1 X4VR_LOG=/tmp/x4vr-take439.log X4VR_DECLARE_RENDERED_ROT=2 X4VR_STEER=a X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_HEAD_6DOF=1 X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh
```

## Take 440 (2026-11-18) — rc5 with the stray-shots instrument (code f7e66ac, branch `aimwatch`)

`./launch/x4vr-launch.sh` with WiVRn. `score_run.py` PASS, `/tmp/x4vr-take440.log`, 52 minutes.
Patola hunted the stray shots in this and other sessions and never saw them; the instrument is parked
on `aimwatch`, to come back if they do.

```
X4VR_TAKE=440 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_AIMWATCH=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=4224 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=8448 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HUD_MOUSE=1 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HEADLOOK_WRITE=1 X4VR_RES=4224x4224 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_UPSCALE=fsr_balanced X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_GAMEMODE=1 X4VR_STEER_PICK=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_LOADING_ART=1 X4VR_PROJ_INVPROJ=1 X4VR_HEADLOOK_FOOT=1 X4VR_LOG=/tmp/x4vr-take440.log X4VR_DECLARE_RENDERED_ROT=2 X4VR_STEER=a X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_HEAD_6DOF=1 X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh
```

## Takes 441 and 442 (2026-11-19) — started from Steam, without and with the mod's own OpenXR loader

Steam's launch options `… /home/patola/workspace/claude/X4VRMOD/launch/x4vr-launch.sh %command%`,
WiVRn, the log in the home folder because Steam's container has its own `/tmp`.

* **Take 441 (code dd22de0, rc5's mod code):** X4 inside Steam's runtime container,
  `xr: no loader`, so it played flat: the headset's picture on the monitor, nothing in the headset.
  Not good, and why the mod now ships a loader.
* **Take 442 (code 4249c61):** `score_run.py` PASS, `x4vr-take442.log` in
  `~/.local/state/x4vrmod/logs/`: X4 inside the container, the layer on the mod's own loader from
  `build/layer`, WiVRn with the Steam Frame ("SteamVR/OpenXR : cv on WiVRn"), FOCUSED 0.09 s later.
  Patola: "It worked perfectly this time." Its first two starts didn't get as far as X4: a `+` had
  slipped in after `%command%` in the launch options.

```
X4VR_TAKE=442 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=4224 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=8448 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HUD_MOUSE=1 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HEADLOOK_WRITE=1 X4VR_RES=4224x4224 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_UPSCALE=fsr_balanced X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_GAMEMODE=1 X4VR_STEER_PICK=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_LOADING_ART=1 X4VR_PROJ_INVPROJ=1 X4VR_HEADLOOK_FOOT=1 X4VR_LOG=/home/patola/.local/state/x4vrmod/logs/x4vr-take442.log X4VR_DECLARE_RENDERED_ROT=2 X4VR_STEER=a X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_HEAD_6DOF=1 X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh
```

## Takes 443 to 448 (2026-11-19) — the seated space, and the twitch on foot and in F2-F4

`./launch/x4vr-launch.sh` with WiVRn, setup 5; `score_run.py` PASS on each, logs in `/tmp`.

* **Take 443, Quest 3 (code 94d1274):** the seated space (LOCAL). Started turned 90° from the desk,
  the scene came up towards the desk: WiVRn's seated forward is where the headset was last
  recentred. Holding the Meta button recentred it exactly (head 79° → 1°, then −64° → −0.2°), the
  head's neutral points re-latched. Cockpit smooth; on foot and in F2 the view twitched.
* **Take 444, Steam Frame (code 94d1274):** the same, but the Frame's recentre over-rotated (the
  second: −59° → +60° in WiVRn's own numbers), below the mod. Twitch on foot and in F2-F4 too.
* **Take 445, Steam Frame (code ad53774):** an A/B of reading head-look's angle at the first render
  pass against at the present; in 0 of 40716 frames did they differ, and Patola saw no phases.
* **Takes 447, Steam Frame, and 447b, Quest 3 (code 0f162f5, built as ad53774-dirty),
  `X4VR_DECLTRACE=1`:** in every view X4's camera steps by head-look's command one frame earlier,
  to 0.000 deg at p90 (`tools/decltrace.py`): X4 applies it a frame late, and on foot and in
  F2-F4 the frame declared it a frame early.
* **Take 448, Quest 3 (code 2f3cd00), `X4VR_DECLARE_FOOT_AB=25`, blind:** Patola: "B was smooth
  (and fixed it for good), A twitched". B declares the command X4 drew with; it is the default.

```
X4VR_TAKE=443 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=4224 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=8448 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HUD_MOUSE=1 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HEADLOOK_WRITE=1 X4VR_RES=4224x4224 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_UPSCALE=fsr_balanced X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_GAMEMODE=1 X4VR_STEER_PICK=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_LOADING_ART=1 X4VR_PROJ_INVPROJ=1 X4VR_HEADLOOK_FOOT=1 X4VR_LOG=/tmp/x4vr-take443.log X4VR_DECLARE_RENDERED_ROT=2 X4VR_STEER=a X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_HEAD_6DOF=1 X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh
```

```
X4VR_TAKE=448 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=4224 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=8448 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HUD_MOUSE=1 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HEADLOOK_WRITE=1 X4VR_RES=4224x4224 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_UPSCALE=fsr_balanced X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_GAMEMODE=1 X4VR_STEER_PICK=1 X4VR_UI_WGATE_W1=0 X4VR_DECLARE_FOOT_AB=25 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_LOADING_ART=1 X4VR_PROJ_INVPROJ=1 X4VR_HEADLOOK_FOOT=1 X4VR_LOG=/tmp/x4vr-take448.log X4VR_DECLARE_RENDERED_ROT=2 X4VR_STEER=a X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_HEAD_6DOF=1 X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh
```

## Takes 450 to 453 (2026-11-21) — the mod's own forward, on two headsets and two runtimes (code 52eff72)

`./launch/x4vr-launch.sh`, eye 2816, no upscaler, 90 Hz, setup 5; `score_run.py` PASS on each,
logs in `/tmp`. Each: recentred at the desk, chair turned 90° left, X4 started; then a recentre at
the desk and one in the cockpit. Patola: "in all cases recentering behaved exactly like expected,
leaning too, for both WiVRn and SteamVR, in both headsets" (he forgot to lean in 450 and 451).

| take | headset, runtime | forward latched at the panel | each recentre: the head, from the runtime's new forward |
|---|---|---|---|
| 450 | Quest 3, WiVRn | +64.0° (head +83.6°) | −0.0°, −0.1° |
| 451 | Quest 3, SteamVR | +89.5° (head +88.4°) | +0.1°, +0.0° |
| 452 | Steam Frame, WiVRn | +86.2° (head +83.8°) | −79.2°, +65.7°, +55.5° (the Frame's over-turn, put right) |
| 453 | Steam Frame, SteamVR | +24.9° (head +21.5°; he had turned back to about 30°) | −0.1°, +0.2° |

453 started at the third try: the Frame was in a bad state and a restart of it cleared it.

```
X4VR_TAKE=452 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=2816 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=5632 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HUD_MOUSE=1 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HEADLOOK_WRITE=1 X4VR_RES=2816x2816 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_UPSCALE=none X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_GAMEMODE=1 X4VR_STEER_PICK=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_LOADING_ART=1 X4VR_PROJ_INVPROJ=1 X4VR_HEADLOOK_FOOT=1 X4VR_LOG=/tmp/x4vr-take452.log X4VR_DECLARE_RENDERED_ROT=2 X4VR_STEER=a X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_HEAD_6DOF=1 X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh
```

## Takes 454 to 455g2 (2026-11-21) — NVIDIA's shake: the runtime read the copy before it was written

Eye 2016 (454: 2816), no upscaler, 144 Hz, Steam Frame, setup 5; `score_run.py` PASS unless
said, logs in `/tmp`. 455 onwards on Patola's RTX 3070 laptop, which gives the runtime its own
queue as the friend's RTX 5090 does; X4 drew 24-44 fps there against 144 Hz.

* **Take 454, Radeon, WiVRn (code 6b9eabb), `X4VR_DECLARE_TURN_AB=20`:** smooth in both phases;
  0.46% of frames had a newer image handed over after the declaration was built, all corrected in
  B. Gameplay 8.55 ms against take 449's 8.49 ms.
* **Takes 455 (SteamVR) to 455d (WiVRn), laptop:** races 0.16-0.92% of frames; A corrected none,
  B all. No notification reached the headset (notify-send's failure was silent; fixed in
  `watch_run.sh`), so no phase could be judged. Patola saw twitches in the cockpit and F2-F4.
* **Takes 455e and 455f, laptop, WiVRn (code 564ba3b), `X4VR_DECLARE_TURN_AB=recentre`:** two
  modes seen alternating everywhere (455e); in 455f the corrected stretches felt worse, which
  Patola then withdrew (a bad connection, at his limits).
* **Take 455g, laptop:** `X4VR_COPY_SYNC_AB=recentre` given to the previous build, which ignored
  it: nothing switched, and Patola could not tell the stretches apart. The scorer now fails this.
* **Take 455g2, laptop, WiVRn (code ce9c070), `X4VR_COPY_SYNC_AB=recentre`, blind (phase #1's
  letter drawn at random):** Patola: rough, then "night and day, much smoother" after the first
  recentre, rough again, smooth again: A, B, A, B.

| stretch | | new images still being copied at xrEndFrame | not waited for | xrEndFrame | headset frames | X4 |
|---|---|---|---|---|---|---|
| 1 (143 s, loading included) | A | 4719 of 5957 (79%) | 4719 | 1.4 ms | 144 Hz | 41-44 fps |
| 2 (25 s) | B | 1006 of 1006 | 0 | 11.9 ms | 61-72 Hz | 41-42 fps |
| 3 (12 s) | A | 520 of 520 | 520 | 1.3 ms | 144 Hz | 42 fps |
| 4 (28 s) | B | 756 of 756 | 0 | 6.7 ms | 50-68 Hz | 38-43 fps |

In A the runtime was handed nearly every new image while its copy was still running on X4's
queue, and nothing made it wait, so it could show what the image held before. In B its queue waits
for the copy: X4's frame rate is unchanged, but WiVRn's `xrEndFrame` now waits for it too, and
the mod sent about half as many headset frames (still more than X4's 42 new pictures; 1.3% of
copies were never shown, against 0.7% in A).

```
X4VR_LANGUAGE=en X4VR_TAKE=455G2 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=2016 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=4032 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HUD_MOUSE=1 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HEADLOOK_WRITE=1 X4VR_NEEDS_STEAM=1 X4VR_RES=2016x2016 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_UPSCALE=none X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_GAME='/games/SteamLibrary/steamapps/common/X4 Foundations/X4' X4VR_STEER_PICK=1 X4VR_INJECTOR=/usr/lib/x4vrmod/libx4vr_inject.so X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_LOADING_ART=1 X4VR_LAYER_MANIFEST=/usr/share/vulkan/explicit_layer.d/VK_LAYER_X4VR_core.json X4VR_PROJ_INVPROJ=1 X4VR_HEADLOOK_FOOT=1 X4VR_LOG=/tmp/x4vr-take455g2.log X4VR_DECLARE_RENDERED_ROT=2 X4VR_STEER=a X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_HEAD_6DOF=1 X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_GAIN=0.115 X4VR_COPY_SYNC_AB=recentre ./launch/x4vr-launch.sh
```

**Take 455h, laptop, SteamVR (code ce9c070), `X4VR_COPY_SYNC_AB=recentre`, blind (phase #1 drawn
B):** Patola recentred during the loading panel (phase #1 then held 4 copies), and from there:
rough through the menu and into the cockpit, then smooth, rough, smooth, "even more extreme than
under WiVRn": A, B, A, B. `score_run.py` PASS.

| stretch | | still being copied at xrEndFrame, not waited for | xrEndFrame | headset frames | X4 | copies never shown |
|---|---|---|---|---|---|---|
| 2 (98 s, menu and loading included) | A | 2196 of 4488 (49%) | 3.0 ms | 104-144 Hz | 34-51 fps | 0.9% |
| 3 (19 s) | B | 0 (739 waited) | 20.3 ms | 40-48 Hz | 39-45 fps | 6.1% |
| 4 (13 s) | A | 437 of 437 | 6.1 ms | 104-105 Hz | 34 fps | 0% |
| 5 (32 s) | B | 0 (890 waited) | 11.2 ms | 33-42 Hz | 41-45 fps | 13.6% |

SteamVR halved its display rate in both (period changes 125-355 per 5 s), down to a quarter in B.
The mod sent fewer headset frames than X4 drew in B, so some of X4's pictures were never shown:
the cost the backlog's "release only finished copies" would remove.

## Takes 455i to 455k (2026-11-22) — the headset's frames back on NVIDIA: the mod's own images

RTX 3070 laptop, Steam Frame, eye 2016, no upscaler, 144 Hz, setup 5; blind A/B by recentre with
phase #1's letter drawn at random; logs in `/tmp`. A is rc8's way each time: X4's picture copied
straight into the runtime's image, its queue waiting for the copy.

* **Take 455i, SteamVR (code 22f8b8b), `X4VR_COPY_FINISHED_AB=recentre`:** B held the runtime's
  own images until X4's copy had finished. Patola, counting back from the last stretch: B bad
  ("flashes/flickers and ghosting"), A good. The copies finished 74-91 ms after the present (the
  card runs 2-3 frames behind), so with three images B sent 8-11 of X4's pictures a second against
  A's 24-30, and 10-13 times a second a wait timed out and the image went back unwritten: an older
  picture shown as the newest. Replaced. (`score_run.py` FAIL: the pointer wasn't recentred after
  the load; not seen in 455j or 455k.)
* **Take 455j, SteamVR (code 0176721), `X4VR_COPY_RING_AB=recentre`:** B copies X4's picture into
  one of the mod's three images and, once written, on into a runtime image on the runtime's queue.
  Patola: no difference between the stretches; "the best experience I ever had in that laptop".
  PASS.
* **Take 455k, WiVRn (code 0176721), the same:** both modes smooth and indistinguishable, a few
  benign twitches in both (frame or packet drops). He recentred in the start menu: X4 had appeared
  16° from where he faced (the panel at −36°, the head at −20° when it came down). PASS.

| take | stretch | | headset frames | xrEndFrame | X4 | pictures handed over |
|---|---|---|---|---|---|---|
| 455j | 3, 5 | A | 32, 67 a second | 27.2, 9.9 ms | 27 fps | all, the runtime waiting |
| 455j | 2, 4 | B | 90, 82 a second | 7.4, 8.5 ms | 27 fps | all, 71 ms after the present |
| 455k | 4, 6 | A | 51, 48 a second | 16.3, 17.6 ms | 30 fps | all, the runtime waiting |
| 455k | 3, 5, 7 | B | 142, 134, 137 a second | 2.0, 2.9, 2.6 ms | 30-32 fps | all, 58-63 ms after the present |

B is the default since: `X4VR_COPY_RING=0` puts back rc8's way, on NVIDIA only (AMD shares X4's
queue and never used it).

```
X4VR_LANGUAGE=en X4VR_TAKE=455K X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=2016 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=4032 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HUD_MOUSE=1 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HEADLOOK_WRITE=1 X4VR_NEEDS_STEAM=1 X4VR_RES=2016x2016 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_UPSCALE=none X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_COPY_RING_AB=recentre X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_GAME='/games/SteamLibrary/steamapps/common/X4 Foundations/X4' X4VR_STEER_PICK=1 X4VR_INJECTOR=/usr/lib/x4vrmod/libx4vr_inject.so X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_LOADING_ART=1 X4VR_LAYER_MANIFEST=/usr/share/vulkan/explicit_layer.d/VK_LAYER_X4VR_core.json X4VR_PROJ_INVPROJ=1 X4VR_HEADLOOK_FOOT=1 X4VR_LOG=/tmp/x4vr-take455k.log X4VR_DECLARE_RENDERED_ROT=2 X4VR_STEER=a X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_HEAD_6DOF=1 X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh
```

## Takes 457 and 458 (2026-11-24) — issue #4's wedges reproduced and gone; the map on an 8 GB card

RTX 3070 laptop (8 GB), Steam Frame, no upscaler, setup 5; logs in `/tmp`; `score_run.py` PASS unless said.

* **Take 458a (code d9c7732, rc9's pose code), WiVRn, 2016, `X4VR_FOV=1.80`:** X4's field made wider than
  the Frame's, so the residual has a budget (3.76°), as on a Quest 2 or a Reverb G2. Patola saw the
  reporters' artefacts. 17 of 17 pose samples turned; FAIL "issue #4", as it should.
* **Take 458b (code 3f660cc), the same:** "completely fixed the issue". 0 of 19 samples turned. PASS.
* **Takes 457e (3600) and 457f (3200), WiVRn (code d9c7732):** all textures, but the map empty, X4 asking
  for its doubled image 627 and 546 times (FAIL, by the rule added after). **457z (2816):** textures and map.
* **Take 457g (code 3f660cc), SteamVR, 3200:** the doubled map (156.2 MiB) dropped three times in 92 ms,
  one layer from then on; "no missing textures, map was working, everything looked good and crisp". PASS.
  X4 had 90 MB left at the least: full, not broken.
* **Takes 457a-d (code d9c7732):** SteamVR 2816 fine, 3600 nothing missed (the map not opened), 4000
  textures missing with X4's memory at its ceiling from the start menu; WiVRn 4000 the map empty.

```
XR_RUNTIME_JSON=/home/patola/.local/share/Steam/steamapps/common/SteamVR/steamxr_linux64.json X4VR_LANGUAGE=en X4VR_TAKE=457G X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=3200 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=6400 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HUD_MOUSE=1 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HEADLOOK_WRITE=1 X4VR_NEEDS_STEAM=1 X4VR_RES=3200x3200 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_UPSCALE=none X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_MEMLOG=1 X4VR_HEADLOOK_KP=0.25 X4VR_GAME='/games/SteamLibrary/steamapps/common/X4 Foundations/X4' X4VR_STEER_PICK=1 X4VR_INJECTOR=/usr/lib/x4vrmod/libx4vr_inject.so X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_LOADING_ART=1 X4VR_LAYER_MANIFEST=/usr/share/vulkan/explicit_layer.d/VK_LAYER_X4VR_core.json X4VR_PROJ_INVPROJ=1 X4VR_HEADLOOK_FOOT=1 X4VR_LOG=/tmp/x4vr-take457g.log X4VR_DECLARE_RENDERED_ROT=2 X4VR_STEER=a X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_HEAD_6DOF=1 X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh
```

**Take 459 (code 355cab1), the Radeon RX 7900 XTX desktop, WiVRn at 90 Hz, Steam Frame's field, 2816:**
"gameplay is normal and smooth, no textures missing, no issues". The map opened, no image was kept
single-layer, "residual none", gameplay 8.86 ms; X4 used at most 5347 MB of 24560, with 16.9 GB free,
so it doesn't fill what is free. Not walked. PASS.

**Take 460 (code d4a5a13), the RTX 3070 laptop, WiVRn, Steam Frame, 3600 + FSR 1 Quality, start menu
only:** X4's images 2907 MB before the first texture (3235 without the upscaler, 457e). Predicted
2310: an upscaler saves about a tenth, not a quarter. The launcher's own reading there was 6409 MB
free through WiVRn and 5061 through SteamVR, and its warning appeared at 4000 with no upscaler, as
it should. No save loaded, so the scorer's head-look FAILs don't apply.

**Takes 488-495 (codes ad836dd .. 312074c), the Radeon RX 7900 XTX desktop, SteamVR, 2816, no upscaler:**
the nebulae fixed in space, our own clouds marched per pixel. 488: "stable in space (not affected by
headlook), volumetric, strafe works perfectly". 489-493 tuned the look with Patola in V/A/B phases
(each take's chosen phase became the march's own: extinction 0.0012, the clouds at 0.8 of their
first size) and fixed the last march's fog left on the screen in fogless space (The Void, 492; 18
clears in 493). In game, our march takes 0.41-0.44 ms of GPU time at the median (X4's own walk,
which it replaces, 0.06). **494/495, the release check (312074c), the launcher's defaults and no fog
knob:** our clouds; X4's Volumetric Fog Off, no clouds at all; Low, Medium and High, our clouds, the
same at each (X4's grid 117x117x64, 176x176x128, 352x352x128). Through the launcher's Advanced,
`X4VR_NEBULA=vanilla` X4's own and unset ours, both as expected. PASS.

```
X4VR_TAKE=495 X4VR_LOG=/tmp/x4vr-take495.log X4VR_H=2816 X4VR_UPSCALE=none build/launcher/x4vrmod run
```

**Takes 497 (desktop: RX 7900 XTX, WiVRn) and 497L (laptop: RTX 3070 8 GB, SteamVR), 2816, no
upscaler, the 1.0 candidate after the clean-up (060e1c5 with d3d260c's comments; the laptop the
d3d260c package):** an extended play through many sectors, the map, a save and a load, a spacewalk
on each. Both PASS. The desktop ran at 9.71 ms a frame in play (103 fps); our clouds took 0.42 ms
of GPU time at the median, X4's fog preparation skipped behind them. The laptop ran at 38.3 ms,
SteamVR holding X4 to 30 Hz, its cooling pad at its lowest for about two thirds of the run: likely
thermal throttling, to look into after 1.0. Its in-game cloud time (4.7 ms at the median) counts
other processes' GPU work too; alone, on the same GPU, the clouds take 1.3 ms at the median. The
laptop's first attempt crashed on its way out after gamescope stopped; 1.0.0 adds the fix
(53e266a), tested on Monado's null compositor by tests/run-xr-exit.sh, not in a take.

```
X4VR_TAKE=497 X4VR_LOG=/tmp/x4vr-take497.log X4VR_H=2816 X4VR_UPSCALE=none build/launcher/x4vrmod run
```

**Takes 498 (desktop: Steam Frame through SteamVR), 499 (Quest 3 through Steam Link) and 500
(Quest 3 through WiVRn), 2816, no upscaler (2026-12-02):** the checks for issue #3's fix and the
fitted field. 498 and 499 ran 1a975c7's change (built before its commit, hence
`d9ad805-dirty`) with `X4VR_DECLARE_FIELD=ab`, X4's field widened until it covered the headset's
(1.80, 133 degrees, on the Frame; 1.55, 114, on the Quest), each recentre switching between X4's
own field and the headset's: no difference seen at any recentre, and no double vision, even with
X4's field wider than the Frame's on every side. So SteamVR's streaming path honours the field
it's given, and the G2's double vision belongs to SteamVR's own direct mode (or its Oasis
driver). 499's ghosting in the map followed the map's frame rate, 25 to 42 new pictures a second
under both fields. 500 ran 7788ef7's code (built as `1a975c7-dirty`) with X4 narrowed by hand to
105.5 degrees, what the fit gives a G2 through SteamVR: no artefact anywhere, 86 fps in play, the
cursor over the whole eye, 13 external views, 22 menus, lean, the clouds (the Quest 3 itself is
never narrowed: it shows all of X4's 110). All three PASS.

```
XR_RUNTIME_JSON=/home/patola/.local/share/Steam/steamapps/common/SteamVR/steamxr_linux64.json X4VR_TAKE=498 X4VR_LOG=/tmp/x4vr-take498.log X4VR_H=2816 X4VR_UPSCALE=none X4VR_FOV=1.80 X4VR_DECLARE_FIELD=ab build/launcher/x4vrmod run
XR_RUNTIME_JSON=/home/patola/.local/share/Steam/steamapps/common/SteamVR/steamxr_linux64.json X4VR_TAKE=499 X4VR_LOG=/tmp/x4vr-take499.log X4VR_H=2816 X4VR_UPSCALE=none X4VR_FOV=1.55 X4VR_DECLARE_FIELD=ab build/launcher/x4vrmod run
X4VR_TAKE=500 X4VR_LOG=/tmp/x4vr-take500.log X4VR_H=2816 X4VR_UPSCALE=none X4VR_FOV=1.4313 build/launcher/x4vrmod run
```

**Takes 501 and 502 (desktop: Steam Frame through WiVRn), 2816, no upscaler (2026-12-03):** the
mod's clouds following X4's Volumetric Fog setting (b30711e), switched in flight. 501 went
Medium, High, Medium, Low, High, Off, High: every level looked right ("Low the least detailed,
Medium in between, High the most"), but after Off to High X4's menu stopped being drawn for
26 s, the cursor leaving a trail, until Escape; X4 alone never did it. The layer kept a dozen
maps by X4's module and pipeline handles and forgot only some when X4 destroyed them, so a
handle handed back took the old object's role -- a UI pipeline could get another shader's
canvas variant. Fixed in c641bc7. 502, with it, went High, Off, High, Low, Off, High, Medium,
Off, High: the menu answered within 4 to 9 s of each change (a trail for a couple of seconds,
while X4 rebuilt its shaders), and at the end the layer held nothing of the 7507 modules and
pipelines X4 had destroyed. 502 PASS. The march's GPU time there, median: High 0.328 ms,
Medium 0.145, Low 0.107. Alone (the bench, 12 views): High 0.54 ms, Medium 0.24, Low 0.22 on
the RX 7900 XTX, and 1.63, 0.48, 0.21 on the RTX 3070 laptop; a dispatch sized to the level
instead of the whole volume's saved nothing on either.

```
X4VR_TAKE=502 X4VR_LOG=/tmp/x4vr-take502.log X4VR_H=2816 X4VR_UPSCALE=none build/launcher/x4vrmod run
```

**Take 503 (desktop: Steam Frame through WiVRn), 2816, no upscaler (2026-12-03):** knob cleanup batch 1
(e192397's code, built as `569ae24-dirty`), a normal play meant to touch every part of X4: 109 clicks,
the map, research, player info, docked, trading, crafting and options menus, X4's right-click
interaction menu, ten external views, walking with four conversations, a load (no save was written).
No FAIL, and every verdict the scorer prints is the same as take 497's; at the end the layer held
nothing of the modules and pipelines X4 had destroyed. PASS. Seen and noted for issue #1: a conversation
on foot turned the body to the NPC and left forward pointing down after it (X4's body turn, which
head-look adds to); the arrow keys put it back.

```
X4VR_TAKE=503 X4VR_LOG=/tmp/x4vr-take503.log X4VR_H=2816 X4VR_UPSCALE=none build/launcher/x4vrmod run
```

**Take 504 (desktop: Steam Frame through WiVRn), 2816, no upscaler (2026-12-03):** knob cleanup batch 2,
the frame declaration (559b7f0's code, built as `e27c31d-dirty`): its five fixes are the only path, and
each reported itself on (the in-turn correction caught 228 races and corrected 228; the pose ring shared
no region). A normal play: 132 clicks, the map, encyclopedia, research, player info, docked, trading,
crafting and options menus, X4's right-click menu, twelve external views, walking with five
conversations, a save and a load, a normal quit. No FAIL, verdicts as take 503's. Frames were scarcer
than in 503 (74.7 Hz of new content, median, against 93.3) because of where it walked: the long on-foot
stretch from 448 s ran at 13-17 ms a frame, as take 497's did (12.9 ms on foot, median), and the early
walk at 10-11 ms as 503's. PASS. Seen again: a conversation pitched the body down (to about -13 deg) and
left it there.

```
X4VR_TAKE=504 X4VR_LOG=/tmp/x4vr-take504.log X4VR_H=2816 X4VR_UPSCALE=none build/launcher/x4vrmod run
```

**Take 506 (desktop: Steam Frame through WiVRn), 2816, no upscaler (2026-12-03):** the body kept level on
foot (1b65d96's code, built as `c71cabc-dirty`; issue #1's first case of X4 taking the camera). The injector read X4's settings from
the served inputmap (mouse pitch not inverted, sensitivity 0.50, look keys 82/81). Arrow presses in the
middle of levelling moves, several in a row, up to +67 deg: each move stopped for him (9 yields), and every
episode ended level within 0.1 deg once he let go; two conversations left -15.8 and -11.5 deg, each
levelled within a second of closing. No give-up, longest stretch past 3 deg off level 2.4 s. PASS. Patola:
it came back level every time, the arrow keys and conversations combined. Take 505 (the same without
1b65d96) FAILed: its arrows taught the leveller a reversed sign and it threw the body 61 deg the wrong way.

```
X4VR_TAKE=506 X4VR_LOG=/tmp/x4vr-take506.log X4VR_H=2816 X4VR_UPSCALE=none build/launcher/x4vrmod run
```

**Take 507 (desktop: Steam Frame through WiVRn), 2816, no upscaler (2026-12-04):** knob cleanup batch 2,
head-look (391d5ca's code, built as `7965161-dirty`): the camera write is the only path, the mouse-look
servo gone. The injector said so once ("headlook: armed — the camera write is head-look's only path"),
and nothing of the old path ran (MOUSELOOK pressed 0 times, no synthetic key). 43271 writes, none failed;
the head to 169.9 deg of yaw and 69.2 of pitch; the map and menus centred; ten external-view periods;
five conversations on foot, each levelled; a save and a load. No FAIL, verdicts as takes 504 and 506.
Not exercised: X4's right-click menu in the cockpit (all nine right-clicks were in the map), whose hold
lost only an always-true condition. PASS; Patola: no issues.

```
X4VR_TAKE=507 X4VR_LOG=/tmp/x4vr-take507.log X4VR_H=2816 X4VR_UPSCALE=none build/launcher/x4vrmod run
```

**Take 508 (desktop: Steam Frame through WiVRn), 2816, no upscaler (2026-12-04):** knob cleanup batch 2,
stereo and shaders (b7e8096's code, built as `b08d15c-dirty`): the fixes' switches and the A/Bs gone. Roll
stereo on with no switch: the head to 40.8 deg of roll, published in full, its sign right in 8 of 8 tilted
samples, 20 of 20 mvp-route modules turning with it. Lights, suns, shadows and the HUD as before; X4's
right-click menu in the cockpit followed and head-look held (take 507's gap closed); the external views; a
load. The copy ring and sync stood aside (this GPU shares X4's queue). No FAIL, verdicts as take 507. PASS;
Patola: no issues, all six checks done.

```
X4VR_TAKE=508 X4VR_LOG=/tmp/x4vr-take508.log X4VR_H=2816 X4VR_UPSCALE=none build/launcher/x4vrmod run
```

**Take 509 (desktop: Steam Frame through SteamVR), 2816, no upscaler (2026-12-04):** knob cleanup batch 2,
the cursor and the HUD (1090e42's code, built as `953b337-dirty`; also the first take of 953b337, the three
render experiments gone): their shipping behaviour fixed, the injector saying so beside its run line. The
HUD-mouse and targeting patches in at start; steering line A drawn in 7824 frames over 8 mouse-steering
periods with X4's line hidden, the pick ray shifted to the ring in all 8; the cursor through the canvas for
all 16 full-screen menus, a conversation, all 11 HUD-down menus off the seat and X4's right-click menu; one
pointer. Scored FAIL five times by two scorer defects (2ec2fb6: fog checks taking flight for fog in a
session with no nebula -- Patola confirmed none -- and a 0.8 s map on foot judged after it closed);
re-scored, PASS. Patola: no issues. Batch 2 complete.

```
X4VR_TAKE=509 X4VR_LOG=/tmp/x4vr-take509.log X4VR_H=2816 X4VR_UPSCALE=none build/launcher/x4vrmod run
```

**Take 510 (desktop: Steam Frame through SteamVR), 2816, no upscaler (2026-12-04):** knob cleanup batch 3,
the tuning numbers as constants (d17bda5's code, built as `c2df6b4-dirty`). The shadow fit asked and
patched at 0.663 with no variable; head-look's limits derived as 180/75 from the extension; the lean, the
menus after a recentre and walking as before. Scored one FAIL by a scorer assumption (fog cards: a few
seconds of fog with no nebula material drawn, the reader healthy; fixed in the scorer the same day);
re-scored, PASS. Patola: no issues.

```
X4VR_TAKE=510 X4VR_LOG=/tmp/x4vr-take510.log X4VR_H=2816 X4VR_UPSCALE=none build/launcher/x4vrmod run
```

**Take 511 (desktop: Steam Frame through WiVRn), 2816, no upscaler (2026-12-04):** #70's two shadow
experiments gone and the relocation table regenerated against GOG (a922f4a's code, built as
`cf094c9-dirty`), on Steam's hotfix build 27093066: "45 block(s) found, 0 not" (49 before), and every patch
in (head-look on foot and in the external views, the HUD mouse, the targeting, the shadow fit, the loading
art) with the steering and menu sites matching. Through fog on purpose: 18017 marches of our clouds, 7.1
million draws of X4's nebula cards removed. No FAIL. PASS; Patola: no issues. Takes 509 and 510 ran on
SteamVR and 511 on WiVRn, so the cleanup's last steps were played on both runtimes.

```
X4VR_TAKE=511 X4VR_LOG=/tmp/x4vr-take511.log X4VR_H=2816 X4VR_UPSCALE=none build/launcher/x4vrmod run
```

**Take 512 (desktop: Steam Frame through SteamVR), 2816, no upscaler (2026-12-04):** issue #7's fix,
with X4 itself on the Vulkan loader Debian 13 ships (1.4.309, built from Khronos's tag into
`/tmp/x4vr-vulkan-1.4.309`), whose lock hung X4 under SteamVR for the reporter. The fix's first version
(`79b2537-dirty`): `x4vrmod run` asked SteamVR for its two Vulkan lists before X4 started ("5 for the
instance, 8 for the device") and the layer used them. X4 came up, 16830 headset frames, all submitted, and
quit cleanly. Walking, piloting, the right-click menu, the map, and fog (1626 marches of our clouds,
278794 draws of X4's nebula cards removed). PASS; Patola: everything worked. The log showed one thing to
change, made before the commit: SteamVR's own Vulkan instance, now made when the session starts instead
of inside X4's, got the runtime's extensions merged in (none added). Only X4's own instance gets them since.
The harness had reproduced the hang first: the layer from before the fix, on the same loader, stopped at
`xr: wants Vulkan` for good (`tests/run-xr-asked-lists.sh`).

```
LD_LIBRARY_PATH=/tmp/x4vr-vulkan-1.4.309 X4VR_TAKE=512 X4VR_LOG=/tmp/x4vr-take512.log X4VR_H=2816 X4VR_UPSCALE=none build/launcher/x4vrmod run
```

**Take 513 (desktop: Steam Frame through SteamVR), 2816, no upscaler (2026-12-09):** issue #3's
declared-pose test, its positive control (76454cc's code, built as `7136585-dirty`). With
`X4VR_TEST_DECLARE_NUDGE=5` the declared yaw turned 5 deg in every other 10 s phase: 17 phases, 8
turned. Patola: the jumps were very clearly visible, so a headset that reprojects from the
declared pose shows the test, and a G2 user seeing nothing would mean SteamVR's direct mode
ignores the pose. PASS. The issue #6 hold, on KDE: "SDL had shown it before its first present —
nothing held".

```
X4VR_TAKE=513 X4VR_LOG=/tmp/x4vr-take513.log X4VR_H=2816 X4VR_UPSCALE=none X4VR_TEST_DECLARE_NUDGE=5 build/launcher/x4vrmod run
```

**Takes 514 (desktop: Steam Frame through SteamVR), 515 (Quest 3 through Steam Link) and 517 (Steam
Frame through SteamVR), 2816, no upscaler (2026-12-11):** issue #3's self-reprojection. 514 and 515
ran 63b2b05's code with `X4VR_SELF_REPROJECT` unset and were left alone, as every headset whose
runtime turns the picture itself must be: "reproject: off — SteamVR streaming to the headset (cv)"
and "(oculus)", X4's field 110 degrees as before (`X4VR_FOV=1.4917`), the copy ring unused as before
(AMD's shared queue). SteamVR dropped 6 of 12145 frames in 514 and 13 of 11274 in 515. Both PASS;
Patola: OK. 516, forced on with 63b2b05, showed the loading panel all session: the panel's gate
counted releases into the runtime's images, and self-reprojection releases only once the panel is
down. Fixed in 794c5e4, with `tests/run-xr-present.sh`, which 63b2b05's layer fails the same way.
517, forced on with 794c5e4: the panel came down after 10.4 s, 13966 headset frames redrawn, none
missed, and SteamVR dropped 0 of 14900. SteamVR's application time was 1.04 ms CPU and 1.80 ms GPU,
against 514's 0.59 and 1.17. In flight X4 rendered 88-107 fps (514: 101-113), but only 54-84% of
headset frames got a new picture (514: every one). Pictures finished in pairs in the ring, and the
older one was superseded. Patola: the flight went fine, with a few very brief stutters on quick
head turns, nothing that harms play. PASS.

```
X4VR_TAKE=514 X4VR_LOG=/tmp/x4vr-take514.log X4VR_H=2816 X4VR_UPSCALE=none build/launcher/x4vrmod run
X4VR_TAKE=515 X4VR_LOG=/tmp/x4vr-take515.log X4VR_H=2816 X4VR_UPSCALE=none build/launcher/x4vrmod run
X4VR_SELF_REPROJECT=on X4VR_TAKE=517 X4VR_LOG=/tmp/x4vr-take517.log X4VR_H=2816 X4VR_UPSCALE=none build/launcher/x4vrmod run
```
