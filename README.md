# X4VRMOD

A VR mod for **X4: Foundations** on native **Linux**. Both eyes are drawn inside X4's own
Vulkan engine, from the same frame and the same game state, rather than reconstructed from a
flat picture afterwards: true stereo, 6DOF head tracking, the whole UI usable in the headset,
and a launcher that installs the mod and checks everything before you play.

> **Status: v1.0.2, the first stable release and its second update** ([download](https://github.com/Patola/X4VRMOD/releases/tag/v1.0.2),
> [release notes](docs/releases.md)). Reports from other machines and headsets are welcome:
> the launcher makes the bug report for you.

![launcher screenshot](x4vrmod-launcher.png)

[![Video Demonstration](x4vrvideo.png)](https://youtu.be/peyWke7Wa-8)

Unofficial, not affiliated with Egosoft, open source (GPL-3.0): https://github.com/Patola/X4VRMOD

**Contents:** [Features](#features) · [Requirements](#requirements) · [Install](#install) ·
[Playing](#playing) · [Settings](#settings) · [How it works](#how-it-works) ·
[Building from source](#building-from-source) · [How it got here](#how-it-got-here) ·
[Future plans](#future-plans) · [License](#license)

## Features

### In the headset

* **True stereo from the engine.** Both eyes come from the same frame and the same game state, so there's no ghosting from eyes drawn a frame apart and no depth guessing. Shadows, nebulae and ship interiors hold up in stereo.
* **6DOF head tracking.** Look around and lean in the cockpit; on foot your head looks while the mouse turns your body, and the body is kept level (a conversation that tilts it to face someone is levelled once it ends). It drives X4's own free-look camera, so hovering over and clicking things in the world still works. The eye distance follows your headset's IPD setting as you change it.
* **Volumetric nebulae, fixed in space.** X4 draws its nebula clouds as flat pictures that keep facing its camera, and in VR the camera follows your head, so they turned with it. The mod draws its own clouds there instead: in depth and fixed in space, so you fly and strafe through them, and they drift and slowly change shape. X4's Volumetric Fog setting sets their detail: High is the sharpest, Medium and Low draw them in fewer, wider rays for less of the graphics card's time, and Off means no clouds at all. The launcher's Advanced can also bring back X4's own clouds (**Nebulae: vanilla**). At High they take about 0.4 ms of the graphics card's time a frame on an RX 7900 XTX.
* **The whole UI in VR.** The HUD stays fixed to the cockpit where X4 puts it, and you click it where you see it. Every menu (map, station builder, ship configuration, trading, dialogues) lines up with the pointer, and mouse steering aims at its ring.
* **The mod's own cursor and mouse shim**: the pointer is drawn at the UI's depth in both eyes and clicks land where it appears.
* **External and cinematic views.** F2/F3/F4 become the whole scene, with your head turning the camera; F6 is a steady window with its overlay. Even the start menu is a stereoscopic window.
* **Sharp menus when streaming.** Full-screen menus are redrawn for where you look, so a streamer's sharp centre (WiVRn's foveated encoding, Steam Link) follows your eyes across the map.
* **A loading screen in the headset** while X4 starts, instead of a blank runtime scene.
* **Stellar performance.** As this mod in practice reimplements X4's engine in VR, with no wasted draws or waiting periods, performance is as good as possible, with no frequency restrictions or oddities. You can have variable framerate with no issues and getting close to a busy station will not hang or desync your gameplay.
* **X4's upscaling still works**: X4's FSR 1, FSR 3 and for NVIDIA RTX owners, DLSS, all chosen from the launcher.

### Installing and playing

* **Easy to install, update and remove.** On the AUR for Arch, packages for Arch, Ubuntu 24.04 and 26.04, Debian 13 and Fedora 44 and 45, plus a zip for anything else. Run the launcher and select the game's directory (if it's Steam, it's autodetected), then one button installs or updates the mod. Uninstalling lists what it will remove, then removes exactly that (the Vulkan layer and the X4 extension included), and can delete the mod's VR settings too. Your saves are never touched.
* **A launcher that checks everything first**: X4, Steam, gamescope, the VR runtime and headset, the GPU and its memory, the mod itself. A list of pending actions says what's missing, and Play turns green when everything is in place. It warns about overlays and frame generators that would get in the way, and when an eye size won't fit your graphics card's memory. It comes with a short illustrated manual.
* **VR kept apart from your flat game.** In VR, X4 gets its own settings and controls, and your flat settings are never touched; both play the same savegames. Start VR from the launcher, from Steam's launch options or from a terminal, and the launcher's Flatscreen box runs plain X4.
* **The launcher in English, Brazilian Portuguese, French, Russian and German**, including the help; these are the languages X4 has voice acting in. All of X4's 14 languages are planned for the future (but we'll need testers).
* **Compatibility with most regular extensions**: this mod actually carries only a small extension which changes cockpit camera's settings, so collisions or incompatibilities with other extensions and mods are unlikely. Reports are welcome!
* **Debug logs and a one-click bug report**, cleaned of personal paths. Nothing is sent anywhere; you attach it yourself.

### Under the hood

* **X4's engine rewired from the inside.** Its shaders are patched to draw both eyes in one pass (Vulkan multiview), with each eye's projection built in, so the second eye's geometry adds no per-frame work. X4's own code is patched where it has to behave like a VR engine: cameras, walking, external views, aiming, menus and shadows. Every patch checks X4's bytes first and stays off if they don't match.

## Requirements

* **X4: Foundations 9.00**, Steam or GOG, running natively on Arch, Ubuntu, Debian, Fedora or another distro.
* A **Vulkan-capable GPU**. The launcher checks what the mod needs from it, and its help has starting points by graphics card.
* **gamescope**.
* A headset on **WiVRn** or **SteamVR** (ALVR might also work). Played on a Quest 3 (WiVRn, Steam Link) and a Steam Frame (WiVRn, SteamVR); testers have played it on a Quest 2 (WiVRn) and a Reverb G2 (Monado).

**Not supported:** running X4 through Proton, and Steam installed as a Flatpak: its sandbox can't reach the mod, and it makes VR harder for every game. Flatpak isn't planned for now, and may come if players ask for it.

As it carries a small extension, X4 marks saves played with this mod as modified.

## Install

**Arch and its derivatives:** the [`x4vrmod`](https://aur.archlinux.org/packages/x4vrmod) package
on the AUR, built from this repository's release tag. With an AUR helper:

```sh
yay -S x4vrmod        # or: paru -S x4vrmod
```

or by hand:

```sh
git clone https://aur.archlinux.org/x4vrmod.git && cd x4vrmod && makepkg -si
```

As with any AUR package, read the PKGBUILD before building it; updates then come with your
system's, through the helper.

**Everywhere else:** download a package or the zip from the
[releases page](https://github.com/Patola/X4VRMOD/releases): Arch, Ubuntu 24.04, Ubuntu 26.04,
Debian 13, Fedora 44 and Fedora 45 each have their own, named for the system (`VERSION_ID` in
`/etc/os-release` says which Fedora), and the zip is for anything else.

Then start `x4vrmod-launcher`, which shows what's ready and what isn't, and installs the mod with
one button. For the zip, unpack it and start the launcher from that folder.

## Playing

* **From the launcher:** Play.
* **From Steam:** the launcher's *Launch options* gives the line to paste into X4's launch
  options in Steam (`x4vrmod run %command%`, with the path the launcher shows).
* **From a terminal:** `x4vrmod run`.

The flat game is untouched: start X4 as usual, or tick the launcher's Flatscreen box.

**X4's tutorial:** when the instructor asks you to move the camera and look up and down, press the
arrow keys. Turning your head moves the view, but the tutorial doesn't count it and waits.

## Settings

The launcher's main window holds the eye resolution and the upscaler. **Advanced** holds the
player choices, each with its values listed and explained in the help:

| Choice | Variable | Values (the default first) |
|---|---|---|
| Where forward is | `X4VR_SPACE` | the headset's seated forward, which its recentre moves · the play area's, which recentring doesn't move |
| Loading panel in the headset | `X4VR_LOADING_PANEL` | shown while X4 starts · nothing in the headset while X4 starts |
| Looking around while walking | `X4VR_HEADLOOK_FOOT` | turning your head turns the view · only the mouse and keys turn it |
| Head tracking in the external views (F2, F3, F4) | `X4VR_HEADLOOK_EXTERNAL` | turning your head turns the view · the views stay where X4 points them |
| Nebulae | `X4VR_NEBULA` | the mod's volumetric clouds · X4's own (`vanilla`) |

It also has the field of view, and a box for extra environment variables. X4 draws 110 degrees
unless you set a field of view there. On a headset narrower than that (a Quest 2, a Reverb G2),
from its second session on, the launcher fits X4's field to the headset's, so the same eye
resolution is sharper: a fifth on a Quest 2, a tenth on a G2. A Quest 3 or a Steam Frame shows
all of X4's 110 degrees or more, and keeps them.

**Nebulae and X4's Volumetric Fog setting.** With the mod's clouds, X4's Volumetric Fog Off means
no nebula clouds at all (X4's are removed too); High means the mod's clouds at their sharpest, and
Medium and Low the same clouds from a quarter and a sixteenth of the rays: softer, and lighter on
the graphics card. The setting takes effect at once, in flight too. With `vanilla`, X4's setting
means what it always has. What they cost a frame, measured on their own: 1.6 ms at High, 0.5 at
Medium and 0.2 at Low on an RTX 3070 laptop; 0.5, 0.24 and 0.22 on an RX 7900 XTX, whose larger
graphics card isn't kept busy by so few rays. On a laptop, Medium or Low is worth trying.

### Resolution and upscaling

**Eye size.** In the launcher, *Eye resolution*; from a terminal, `X4VR_H`. The other two follow it
unless you set them yourself. The eyes are square:

| Variable | Meaning | Example (2816² eyes) | Example (4224² eyes) |
|---|---|---|---|
| `X4VR_H` | one eye's height and width (default 2816) | `2816` | `4224` |
| `X4VR_W` | the side-by-side window: 2 × `X4VR_H` | `5632` | `8448` |
| `X4VR_RES` | X4's resolution: `X4VR_H`x`X4VR_H` | `2816x2816` | `4224x4224` |

The shipping line (take 375 in [docs/known-good-runs.md](docs/known-good-runs.md))
uses 2816² per eye. SteamVR garbles the image at 4224² per eye; WiVRn does not. The graphics
card's memory sets two more limits. X4's images take a fixed amount of it at each size, before any
texture, and the textures get what's left: too little and some go missing. And X4 keeps the map's
image in a block of memory whose size depends on the card, which that image, doubled, outgrows:
above that size the map is drawn flat, the same image in both eyes, and at 12 GB or less it isn't
drawn at all above 4000. With no upscaler:

| Card's memory | Largest size, WiVRn | Largest size, SteamVR | Map in depth up to |
|---|---|---|---|
| 6 GB ¹ | 2816 | 1600 | 2816 |
| 8 GB | 4000 | 3200 | 2816 |
| 10 or 12 GB ¹ | 4224 | 4000 | 2816 |
| 16 GB ¹ | 4224 | 4000 | 3200 |
| 20 GB ¹ | 4224 | 4000 | 3600 |
| 24 GB | 4224 | 4000 | 4000 |
| 32 GB ¹ | 4224 | 4000 | 4224 |

¹ Worked out from the 8 and 24 GB cards' numbers. An upscaler saves little memory: at 3600, FSR 1
Quality left X4's images 2.9 GB instead of 3.2. The launcher does the same sum with the memory
your card has free, and warns you. Its help has starting points for other cards, under "Settings
by graphics card".

**Upscaling.** In the launcher, *Upscaler*; from a terminal, `X4VR_UPSCALE=<mode>`. It chooses
X4's upscaler, which renders the scene smaller and scales it up to the eye size. The default is
`none`: X4 renders every pixel, at any eye size. The mod owns this setting and serves it on every
launch, so a change in X4's graphics menu lasts only until the next launch. Frame generation is
always served off: an interpolated frame carries no head pose and adds latency.

| `X4VR_UPSCALE` | Upscaler | Renders at (eye ÷) |
|---|---|---|
| `none` (or unset) | none | 1 |
| `fsr_ultra_quality` | FSR 1 (spatial) | 1.3 ¹ |
| `fsr_quality` | FSR 1 | 1.5 (measured: 2816² for a 4224² eye) |
| `fsr_balanced` | FSR 1 | 1.7 ¹ |
| `fsr_performance` | FSR 1 | 2 ¹ |
| `fsr3_native` | FSR 3 (temporal), anti-aliasing only | 1 ¹ |
| `fsr3_quality` | FSR 3 | 1.5 ¹ |
| `fsr3_balanced` | FSR 3 | 1.7 (measured: 2484² for a 4224² eye) |
| `fsr3_performance` | FSR 3 | 2 ¹ |
| `fsr3_ultra_performance` | FSR 3 | 3 ¹ |
| `dlss_auto` | DLSS, X4 chooses the mode | depends on the size |
| `dlss_dlaa` | DLSS, anti-aliasing only | 1 |
| `dlss_quality` | DLSS | 1.5 ¹ |
| `dlss_balanced` | DLSS | 1.72 ¹ |
| `dlss_performance` | DLSS | 2 ¹ |
| `dlss_ultra_performance` | DLSS | 3 ¹ |

¹ AMD's or NVIDIA's standard ratio, not measured here.

A value outside the list is rejected and `none` is served; the log says
which (`config: upmode: …`). Both FSR upscalers run in both eyes:
* FSR 1 since take 380, through `X4VR_FSR_STEREO`;
* FSR 3 (AMD FidelityFX) since take 383, through `X4VR_FFX_STEREO`.

Both are on by default; set either to `0` only to compare.

**DLSS needs an NVIDIA RTX card.** It has been played in a headset on two: an RTX 3070
laptop and an RTX 5090, each under SteamVR with a Steam Frame.
The launcher offers it only with such a card. X4 calls NVIDIA's code directly, so when a
`dlss_*` mode is asked for, the mod patches those three calls to run it again for the right
eye, with its own history (`injector/x4vr_ngx.hpp`). No other session is patched. X4 9.00
ships DLSS 3.7.20 in its own `lib/` folder.

Measured at 4224² per eye on an RX 7900 XTX (different scenes, so rough):

| Mode | Frame time |
|---|---|
| none | 29.1 ms |
| `fsr_quality` | 13.24 ms (take 380) |
| `fsr3_balanced` | 16.72 ms (take 383) |

For example, `X4VR_H=4224 X4VR_UPSCALE=fsr_quality x4vrmod run` is 4224² eyes with FSR 1
Quality, and `X4VR_UPSCALE=fsr3_balanced` the same with FSR 3 Balanced; `X4VR_H=3072` alone is
3072² native. FSR 1 is the faster of the two by about 3.5 ms a frame at 4224²; FSR 3 adds
temporal anti-aliasing (steadier edges).

## How it works

X4 renders one mono view. To make two eye views *with correct per-eye lighting*, the mod
intercepts the engine rather than post-processing it. Two libraries do it: a **Vulkan layer**
(stereo, cameras, the clouds, VR submission) and an **`LD_PRELOAD` injector** (X4's settings,
game state, X4's code patches, and the mouse shim that keeps menus and dialogs usable in VR).
Design and phased roadmap in **[DESIGN.md](DESIGN.md)**; engine reverse-engineering notes in
**[docs/frame-analysis.md](docs/frame-analysis.md)**; the traps X4 sets for modders in
**[docs/x4-quirks.md](docs/x4-quirks.md)**.

- The **injector** gives X4 its own settings file. On first run it forks your
  `config.xml` into `config-x4vrmod.xml`; after that, every read is answered
  from the profile with the VR overrides applied **in memory** (2:1
  side-by-side — 5632×2816 for two 2816² eyes in the current setup — with
  VR-hostile effects off), and every write X4 makes
  is redirected into the profile. **Your `config.xml` is read once and never
  written**, so vanilla launches are untouched — and settings you change
  in-game while modded still persist. To uninstall, delete the profile.
- **gamescope** provides a virtual display so the game can render larger than
  the monitor, with the mouse still confined correctly. It is **required**,
  not a convenience: X4 honours `res_width`/`res_height` only when
  `borderless` is off, and then loses the titlebar height (1408 → 1385);
  with `borderless` on it ignores them and sizes to the display. Setting the
  display to exactly the requested size is what makes the two agree, and the layer
  warns if the swapchain comes up any other size.
- The **Vulkan layer** patches X4's vertex shaders (SPIR-V) to apply a
  constant clip-space matrix per eye, and patches the per-view constants so
  the deferred lighting matches each eye.
- **The clouds.** X4 marches its volumetric fog through a coarse grid of the view, and draws its
  nebula clouds as camera-facing cards. The layer removes the cards and puts its own compute pass
  in place of X4's march: one ray per pixel at a quarter of the eye's resolution, through clouds
  defined in world space, so they stay where they are when the head turns. X4's own blend, patched
  to read it, then puts the result into the picture by depth.

### The key insight

X4 renders **camera-relative** — `M_view` is identity, and geometry is
positioned by a per-object, CPU-baked `M_worldviewprojection`. That means an
eye offset `d` is a pure view-space translation, so the whole per-eye
transform collapses to a single constant matrix applied in clip space:

```
clip_eye = K_eye · clip        K_eye = P · T(−d) · P⁻¹
```

`K_eye` only changes when IPD, FOV or resolution change, so it is **baked
into the patched shaders** — the per-frame cost of stereo geometry is zero.
This is why the mod does not need to touch the ~1300 per-object constant
blocks every frame.

X4's UI shaders don't merely declare the same descriptor set as world
geometry — they genuinely *read* it, so no static shader analysis can tell
them apart. Both the UI and the shadow cascades are instead excluded at
**pipeline creation**, where they are cleanly separable by render pass. This
matters beyond appearance: X4 hit-tests its UI on the CPU in unshifted screen
space, so shifting UI on the GPU alone moves what you see away from what you
can click. Any VR repositioning of menus must therefore go through the cursor
shim, not the layer — see [docs/frame-analysis.md](docs/frame-analysis.md).

## Building from source

Build: CMake ≥ 3.20, a C++17 compiler, Vulkan headers, OpenXR headers (optional — without them
the VR paths are skipped; the OpenXR *loader* is never linked in any case: it is `dlopen`'d, so a
machine with no runtime installed still runs the mod flatscreen), and Qt 6 for the launcher's
window.

```sh
cmake -S . -B build && cmake --build build
build/launcher/x4vrmod-launcher         # the launcher, from the build
./launch/x4vr-launch.sh                 # or X4 in VR straight away, 2816² per eye, native
X4VR_H=4224 X4VR_UPSCALE=fsr_quality ./launch/x4vr-launch.sh  # 4224², FSR 1
```

The first build fetches Khronos' OpenXR-SDK at a pinned commit (release 1.1.60, with git) to
build the loader the mod ships. Offline, point it at a checkout of that commit with
`-DX4VR_OPENXR_SDK_DIR=<path>`, or leave the loader out with `-DX4VR_BUNDLE_OPENXR_LOADER=OFF`
(X4 started from Steam then gets no VR). `packaging/ci/run-tests.sh build` runs the tests.

**The shipping settings are the defaults.** The launch script applies
`launch/defaults.conf` (the take 375 line, and what has been added since) to every variable you
have not set. An explicit setting always wins (`X4VR_MV=0` turns one off), and
`X4VR_DEFAULTS=0` applies none of them; `X4VR_DEBUG=1` adds the measuring logs.

The script sets `SteamAppId`, the usual dev flags (`-skipintro -nocputhrottle
-nosoundthrottle`), core dumps, and the layer / preload environment. It also works as a Steam
launch-option wrapper: `/path/to/launch/x4vr-launch.sh %command%`. Logs go to `/tmp/x4vr.log`
(`X4VR_LOG=<file>` names another; `X4VR_LOG=` sends them to stderr).

To bisect a problem: `X4VR_NO_LAYER=1`, `X4VR_NO_INJECT=1` and `X4VR_NO_CONFIG=1` leave out the
layer, the injector or the settings fork; `X4VR_X11=1` forces SDL's X11 path.

### Repository layout

```
layer/      VK_LAYER_X4VR_core — the Vulkan layer (stereo, SPIR-V patching, clouds, VR submission)
injector/   libx4vr_inject.so — LD_PRELOAD (X4's settings, game state, code patches, mouse shim)
common/     shared headers: logging, matrices/view block, SPIR-V patcher, OpenXR
launcher/   x4vrmod-launcher (Qt 6) and the x4vrmod command, translations and help
launch/     the launch script and its defaults (gamescope, env wiring, Steam wrapper)
extension/  the x4vrmod X4 extension (cockpit camera settings)
packaging/  the Arch PKGBUILD, and the CI scripts that build every package and the zip
tools/      the take scorer, renderdoc capture parser, shader extractor
tests/      the test programs and scripts (packaging/ci/run-tests.sh runs them)
docs/       release notes, known-good runs, frame analysis, X4's modding quirks
cursor/     a placeholder (the cursor lives in the layer and the injector)
```

`tools/` is worth knowing about: `score_run.py` checks a take's log, `parse_capture.py` turns a
renderdoc capture into a render-pass/buffer report, and `extract_shaders.py` recovers X4's
constant-buffer layouts from the shipped SPIR-V (X4 ships shaders **with debug names**, so the
layouts are readable exactly rather than guessed).

## How it got here

This is my fourth attempt, each one started from scratch. The earlier ones went the usual routes: SuperDepth3D's depth reconstruction, alternate-eye rendering, and OpenTrack for the head. I played them enough to know their limits: ghosting, a head that turned around the wrong point, gimbal lock, depth that broke up around the HUD, and a setup that fell apart easily. [Here's the first one](https://youtu.be/lyjp4NC8BW4), in June, to show how cumbersome it was. Those limits are why this one goes into the engine instead. To get to this point, it cost me upwards of 400h coding with AI plus about 80h of in-game testing and measurements distributed in 497 takes. The mod has more than 60,000 lines in C++ (excluding comments and blank lines, tests included), 17,000+ lines in python and 7,800+ lines in shell script.

An earlier proof of concept using OpenTrack head-tracking + vkShade/SuperDepth3D depth-image
reconstruction is preserved at tag `v0.1`; it was abandoned as a dead end (wrong pivot, gimbal
lock, fragile setup, DIBR artifacts).

The engineering record — every take, prediction, and wrong turn — is
[docs/x4-quirks.md](docs/x4-quirks.md); the tagged states and their exact command lines are in
[docs/known-good-runs.md](docs/known-good-runs.md), and every release is in
[docs/releases.md](docs/releases.md).

<details>
<summary><b>Milestones</b>: from the first harness to 1.0</summary>

| Milestone | State | Tag |
|---|---|---|
| Harness, frame mapped, config forked in memory (yours is never written) | done | `config_profile_done` |
| Correct stereo with per-eye lighting; X4's own pointer in each eye | done | `stage2-stereo-shading-correct`, `stage3-cursor-in-eye` |
| X4 in a headset: eye image submitted to an OpenXR runtime | done | `stage9-first-light` |
| Head tracking, closed loop on X4's own camera read-back | done | `stage12-headtracking-working` |
| Stereo stays horizontal under head roll | done | `take-221-roll-stereo` |
| UI at the angle X4 lays it out for (the sliding HUD fixed) | done | `take-268-ui-field` |
| UI fuses wherever there is a HUD | done | `take-274-canvas-far` |
| SteamVR as well as WiVRn | done | `take-303-steamvr` |
| Shadows stable at 110° (X4 sizes its cascades by 1/tan) | done | `take-325-shadows-fixed` |
| Head-look by writing X4's free-look (hover works with it) | done | `take-321-headlook-write` |
| Cursor shim: pointer usable in cockpit and menus | done | `take-330-menus-reachable`, `take-343-right-click` |
| Mouse-steering target fixed to the cockpit | done | `take-333-steering-a` |
| Walking: the head looks, the mouse and arrows turn the body | done | `take-338-walking-b` |
| On-foot menus, dialogues, teleporters and vendors lined up | done | `take-341-foot-menu-start` |
| **Playable in VR** | **release** | **`v0.9.0`** |
| Volumetric nebula in stereo (Matrix #79B, CEO's Doubt) | done | **`v0.9.1`** |
| The numpad orbits the external (F2) and target (F3) views again | done | **`v0.9.2`** |
| F2/F3/F4 as the whole scene: the head turns X4's camera inside them | done | **`v0.9.3`** |
| F6 (cinematic) a steady window, as X4 intends | done | **`v0.9.4`** |
| F6's overlay fills its window | done | **`v0.9.5`** |
| The cockpit HUD clicks where it is drawn; steering targets at the ring; lean in the cockpit | done | **`v0.9.6`** |
| Head translation (lean), in the world shaders; X4's eye stays put (`X4VR_HEAD_6DOF`) | done | **`v0.9.6`** |
| Larger eyes: the HUD stays put; the map draws (flat above a size the card decides) | done | **`v0.9.7`** |
| FSR 1 and FSR 3 in both eyes | done | **`v0.9.8`** |
| The Pause key keeps the cockpit and walking immersive | done | **`v0.9.8`** |
| The shipping line is the default: `./launch/x4vr-launch.sh` with nothing set | done | **`v0.9.9`** |
| Interior lights steady in VR (no flicker in ship interiors) | done | **`v0.9.9`** |
| One X4 extension, `x4vrmod`; version in every log; C++ runtime linked in | done | **`v0.9.9`** |
| GOG's X4, and hotfixes that only move code | done | **`v0.9.10`** |
| The launcher window, packages and a zip | done | **`v0.9.10`** |
| The eye distance from the headset, following its dial | done | **`v0.9.10`** |
| DLSS in both eyes (`X4VR_UPSCALE=dlss_*`) | played on two RTX cards | **`v0.9.10`** |
| GameMode | done | **`v0.9.10`** |
| Full-screen menus sharp to their edges when streaming (the streamer's sharp middle follows your gaze) | done | **`v1.0.0-rc1`** |
| The launcher and its help in English, Brazilian Portuguese, French, Russian and German | first draft, corrections welcome | **`v1.0.0-rc1`** |
| The headset shows the mod's picture and "X4 is loading" until X4 draws | done | **`v1.0.0-rc2`** |
| The launcher warns about frame generators and overlays that would load into X4 | done | **`v1.0.0-rc2`** |
| Nebulae fixed in space: the mod's own clouds in depth, as X4's turned with the head (`X4VR_NEBULA`) | done | **`v1.0.0-rc11`** |
| **The first stable release** | **release** | **`v1.0.0`** |
| SteamVR on Debian 13's older Vulkan loader (issue #7) | played | **`v1.0.1`** |
| gamescope's window on GNOME, every start (issue #6) | confirmed by the reporter | **`v1.0.2`** |
| A Reverb G2 through SteamVR: the mod turns each picture to the head itself (issue #3) | not yet tested on a G2 | **`v1.0.2`** |
| The start menu as the whole scene (menu at its size in front, the 3D scene all around) | optional, future — not scheduled | — |
| The desktop view optional while in the headset (est. 3–5% fps; [DESIGN.md](DESIGN.md#late-features-postponed-not-scheduled)) | late feature, postponed | — |

</details>

## Future plans

* So some people could call this a "fake VR" mod because it doesn't use the **tracked controllers** and **Virtual Reality Inverse Kinematics (VRIK)** to infer the whole body, right? Right... FOR NOW. As this mod implements its own renderer, it is entire in the realm of possibility to add these, with floating panels, virtual controls, tactile hand interactions and complete body freedom. And indeed, it's issue 1 (Feature Request) on our issue tracker, with illustrated descriptions of what is planned: https://github.com/Patola/X4VRMOD/issues/1. But don't hold your breath: I expect this to be a very long endeavour, likely to take one year or more. When it's done, it will be a toggleable option: you will always have the option to play it on your controllers or keyboard and mouse.
* Use of **frame generation** + **anti-lag** is being considered. Anti-lag is less effective in VR though.
* Getting this mod into the repositories of most distributions: it's on the **AUR** for Arch since 1.0, and **Fedora**, **Debian** and **Ubuntu** are next.

**Disclaimer**: Claude Code was used for code assistance, and also for helping creating the first draft of this post (which I altered substantially). Gemini was used for the X4VRMOD logo and artwork.

## License

**GPLv3** ([LICENSE](LICENSE)) with a **Section-7 additional permission**
([LICENSE.exception](LICENSE.exception)) allowing the Program to be linked,
loaded, injected, interposed or otherwise combined with the **official
GNU/Linux version of X4: Foundations** published by Egosoft GmbH — including
via ELF dynamic loading, symbol interposition, runtime code injection,
function hooking, and Vulkan layer/overlay mechanisms.

The exception does not extend to the Windows, macOS or any other
non-GNU/Linux version of X4, nor to any other GPL-incompatible program, and
it grants no rights in X4: Foundations, its trademarks, or any Egosoft code.

The packages and the zip also carry Khronos' OpenXR loader, `libopenxr_loader.so.1`, so X4 started
from Steam finds one inside Steam's runtime container: Apache-2.0, built with its jsoncpp (MIT or
public domain). Their licences ship beside the mod's, as `OpenXR-loader.LICENSE` and
`jsoncpp.LICENSE`.

## Credits

Developed with Claude Code (Claude Opus 4.8 and Claude Opus 5.5). Prior art for game-state
introspection: Beko's `X4-rest-server`. X4: Foundations © Egosoft GmbH.
