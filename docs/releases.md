# Releases

Versions are `vMAJOR.MINOR.PATCH` from this release on, and a take's
known-good state is bookmarked as `take-NNN-name`.

**Tags renamed on 2026-10-28** (Patola's choice for v0.9.0). The earlier
`v0.<n>-name` bookmarks sorted above `v0.9.0` (57, 320 … 343 > 9), so they
moved out of the version namespace. Each new tag is on the same commit with
the same message:

| was | now |
|---|---|
| `v0.77-roll-stereo` (task #77) | `take-221-roll-stereo` |
| `v0.76-ui-field` (task #76) | `take-268-ui-field` |
| `v0.57-canvas-far` | `take-274-canvas-far` |
| `v0.78-steamvr` | `take-303-steamvr` |
| `v0.320-shadows-pivot` … `v0.343-right-click` | `take-320-shadows-pivot` … `take-343-right-click` (same names) |

v0.9.0–v0.9.5 stayed local; they were first published together with v0.9.6
(2026-10-30). The three old `v0.<n>-name` tags were already public and stay
on the remote beside their `take-NNN-name` twins.

## v1.0.2 — 2026-12-13 — gamescope's window on GNOME, and head turns on a Reverb G2 through SteamVR

The second update to 1.0. Packages call it `1.0.2`, which installs over 1.0.1 and every earlier
release as an upgrade.

Take the package named for your system: Arch (also on the AUR as
[`x4vrmod`](https://aur.archlinux.org/packages/x4vrmod)), Ubuntu 24.04, Ubuntu 26.04, Debian 13,
Fedora 45 (`fedora`) or Fedora 44 (`fedora-44`, added after the release), or the zip for anything
else. `VERSION_ID` in `/etc/os-release` says which Fedora, Bazzite's and the other Atomic images'
too: Fedora 45's package needs Qt 6.12, which 44 doesn't have.

* **gamescope's window on GNOME (issue #6).** One start in two, the game's window never appeared
  on the desktop and the keyboard and mouse never reached X4, though the headset showed the game.
  gamescope shows its window from one thread while another may already be drawing into it, and
  GNOME closes the window's connection when the drawing comes first. The mod now holds
  gamescope's first frame until the window is shown, at most 2 seconds, once a start. The
  reporter had the window every time in about a dozen starts. KDE never had the problem.
* **Head turns on a Reverb G2 through SteamVR (issue #3). Not yet tested on a G2.** SteamVR's
  Windows Mixed Reality driver shows each of X4's pictures as it was rendered, without turning it
  to where the head is when it's shown, as the other headsets' runtimes do. X4's frame rate
  varies, so head turns skipped and hitched. With that driver only, the mod now turns each
  picture itself, at every headset frame, to the head's pose for that frame. It costs about
  0.6 ms of the graphics card's time a headset frame, and fast head turns can still show an
  occasional repeated picture. So that a turned picture has image at its edges, X4's field of
  view stays at 110 degrees there instead of narrowing to the headset. Played with the mod
  forcing it on with a Steam Frame; no G2 has run it yet. Every other headset and runtime is left
  as in 1.0.1: WiVRn, Monado, and SteamVR with a Steam Frame, a Quest through Steam Link, ALVR,
  an Index or a Vive. `X4VR_SELF_REPROJECT=off`, in Advanced's extra variables, turns it off;
  `on` forces it.
* **Advanced's field of view and eye distance with a decimal comma.** Where the desktop writes
  numbers with a comma (German, French, Russian, Brazilian Portuguese, Polish and more), setting
  X4's field of view or the eye distance by hand in Advanced was refused, a field of view already
  stored was read back as 1, and Advanced showed X4's 110 degrees instead of the field fitted to
  the headset. Playing wasn't affected: the fitted field always reached X4. In every release
  since 0.9.10.
* **The tutorial.** At its start the instructor asks you to move the camera and look up and down;
  turning your head doesn't count for it. The manual and the README now say to press the arrow
  keys.
* **For bug reports:** the log follows gamescope's desktop window (each new swapchain and what
  ended the one before), and `X4VR_TEST_DECLARE_NUDGE` tests whether a runtime uses the pose
  declared with each picture.

**Known:** with DLSS on, X4 9.00 can crash while quitting, with or without the mod (X4's own).

## v1.0.1 — 2026-12-04 — SteamVR on Debian 13, and the fixes since 1.0

The first update to 1.0. Packages call it `1.0.1`, which installs over 1.0.0 and every release
candidate as an upgrade.

Take the package named for your system: Arch (also on the AUR as
[`x4vrmod`](https://aur.archlinux.org/packages/x4vrmod)), Ubuntu 24.04, Ubuntu 26.04, Debian 13 or
Fedora, or the zip for anything else.

* **SteamVR on Debian 13, and other distributions with an older Vulkan loader (issue #7).** X4
  started but its window never appeared: it hung for good while asking SteamVR which Vulkan
  extensions it needs. SteamVR answers by creating a Vulkan instance of its own, and Vulkan
  loaders older than 1.4.345 (Debian 13 has 1.4.309) lock up when that happens inside X4's own.
  The launcher now asks SteamVR before X4 starts: Play, Steam's launch options and `x4vrmod run`
  all do. Played under SteamVR on Debian 13's loader. If X4 is started some other way on such a
  loader, the mod plays it flat and its log says why, instead of hanging.
* **Double vision on a Reverb G2 through SteamVR (issue #3).** SteamVR accepts the mod's field of
  view, but on the G2 it showed X4's 110 degrees as the headset's own field, 12 degrees outwards in
  each eye. With SteamVR the mod now gives it SteamVR's own field wherever X4's covers it, which
  ShotBotv13's reports showed to be single. WiVRn and Monado, which honour the mod's, keep it, and so
  does the Steam Frame.
* **A sharper picture on headsets narrower than X4's 110 degrees.** Such a headset (a Quest 2, a
  Reverb G2) shows only part of each eye's picture. The launcher now narrows X4's field to the
  headset, as your last session with it measured: at the same eye size the picture is sharper, by
  19% on a Quest 2 through WiVRn, 13% on a Reverb G2 through Monado and 8.5% through SteamVR. A
  headset's first session keeps 110, as do the Quest 3 and the Steam Frame, and a field of view
  set in Advanced always wins.
* **The mod's clouds follow X4's Volumetric Fog setting.** High draws them as 1.0 did; Medium with
  a quarter of the work and Low with a sixteenth, softer; Off, none. On an RX 7900 XTX in play,
  about 0.33 ms of the graphics card's time a frame at High, 0.15 at Medium and 0.11 at Low; the
  setting changes them at once, in flight too.
* **X4's options menu keeps being drawn after a graphics change.** After switching Volumetric Fog,
  X4's menu could stop being drawn for half a minute, with the cursor leaving a trail: X4 rebuilds
  shaders then, and the mod lost track of which were gone.
* **On foot, your body stays level.** A conversation turned the body to face the person, up or
  down too, and nothing turned it back, so you walked on tilted. Once it ends the mod eases the
  body back to level, and stays out of the way while you look up or down with the keys or a
  stick. Where you face is left as it is.
* **Fewer switches inside.** The experiments and A/B switches of development are gone: each fix
  is now simply how the mod works. If you set `X4VR_*` variables by hand, in Advanced or a
  terminal, [docs/environment-variables.md](https://github.com/Patola/X4VRMOD/blob/main/docs/environment-variables.md) lists the ones still read;
  the others are ignored.
* **Packages:** no paths from the build machine in the programs, and the OpenXR loader the mod
  ships is built hardened. On Arch, the AUR's `x4vrmod` builds this release.

**Known:** with DLSS on, X4 9.00 can crash while quitting, with or without the mod (X4's own).

## v1.0.0 — 2026-11-28 — The first stable release

The first stable release, after eleven release candidates. Packages call it `1.0.0`, which
installs over every release candidate as an upgrade.

Take the package named for your system: Arch, Ubuntu 24.04, Ubuntu 26.04, Debian 13 or Fedora,
or the zip for anything else.

X4: Foundations in VR from inside its own engine: true stereo with each eye's lighting, 6DOF head
tracking in the cockpit and on foot, the whole UI usable and lined up with the pointer, the
external and cinematic views, X4's upscalers in both eyes, the mod's own volumetric nebulae, and a
launcher in five languages that installs the mod, checks everything before you play and makes the
bug report. The [README](https://github.com/Patola/X4VRMOD#readme) lists it all. Since rc11:

* **The mod's clouds cost less.** With them, X4 no longer prepares its own volumetric fog,
  which they replace: about 0.16 ms of the graphics card's time a frame saved on an RX 7900 XTX,
  with no difference to see. In play the mod's clouds take about 0.4 ms of it a frame (around
  1 ms inside dense clouds), against about 0.2 ms for the work of X4's own volumetric fog they
  replace. (rc11 said frames in nebulae came no slower than with X4's own clouds: true in some
  tests and not in others, so these are the measured costs instead.)
* **X4 no longer crashes on its way out when its window is lost with the headset running.**
  Once, on a laptop under SteamVR, gamescope stopped while X4 was starting; X4 then exited at
  once, without closing its graphics, and the mod's VR thread went on calling the runtime
  after the runtime had been closed, so X4 crashed as it exited. The mod now stops that thread
  as X4's exit begins. A normal quit is unchanged.

**Known:** with DLSS on, X4 9.00 can crash while quitting, with or without the mod (X4's own, as
in rc6). On a Reverb G2 through SteamVR, double vision was reported (issue #3); the changes since
rc10 may fix it, which isn't confirmed yet.

## v1.0.0-rc11 — 2026-11-27 — Eleventh release candidate: nebulae fixed in space

The eleventh release candidate for 1.0. Packages call it `1.0.0~rc11` (Arch: `1.0.0rc11`), which
installs over rc1 to rc10 as an upgrade and sorts before 1.0.0.

Take the package named for your system: Arch, Ubuntu 24.04, Ubuntu 26.04, Debian 13 or Fedora,
or the zip for anything else.

* **Nebulae fixed in space.** In the headset, X4's nebula clouds turned with your head: they are
  flat pictures that X4 keeps facing its camera, and in VR the camera follows your head. The mod
  now draws its own clouds there instead, in depth and fixed in space: you fly through them, and
  they drift and slowly change shape. With them, X4's own Volumetric Fog setting means: Off, no
  nebula clouds at all (X4's are removed too), for the most speed and the clearest view; Low,
  Medium and High, the mod's clouds, which look the same at all three. To keep X4's own, choose
  **Nebulae: vanilla** in the launcher's Advanced (`X4VR_NEBULA=vanilla`); X4's setting then
  means what it always has. They take about 0.4 ms of the graphics card's time a frame on an
  RX 7900 XTX (around 1 ms inside dense clouds); in the tests, frames in nebulae came no slower
  than with X4's own clouds, which cost more to draw.
* **The mod asks the VR runtime whether it accepts the mod's field of view (issue #3).** Where a
  runtime refuses it, the frame is now declared with the runtime's own field. Every log also
  records the answer and how the runtime's two eyes stand to each other. Issue #3's double vision
  on a Reverb G2 through SteamVR may come from this; that isn't confirmed yet.
* **The launcher warns when an eye size won't fit your graphics card's memory.** With the headset
  connected, it compares what X4's images need at that size with the memory your card has free, and
  says so under the list, with the largest size that fits. If X4 ran out of graphics memory in an
  earlier session, it says that instead. The map's note is now right for your card: on cards with
  less memory the map goes flat at smaller sizes than 4000.
* **The map keeps its depth wherever the card allows it.** The mod now works out the size of X4's
  memory blocks from the card's memory, instead of trying and giving up after three failures: on a
  32 GB card the map has depth at 4224 too.
* **Settings by graphics card, in the launcher's help and the README:** starting points by card,
  the frame rates measured so far, and the largest size for each amount of memory.

## v1.0.0-rc10 — 2026-11-24 — Tenth release candidate: no more broken picture on narrower headsets (issues #3 and #4)

The tenth release candidate for 1.0. Packages call it `1.0.0~rc10` (Arch: `1.0.0rc10`), which
installs over rc1 to rc9 as an upgrade and sorts before 1.0.0.

Take the package named for your system: Arch, Ubuntu 24.04, Ubuntu 26.04, Debian 13 or Fedora,
or the zip for anything else.

* **No more broken picture on narrower headsets (issues #3 and #4).** On headsets whose field of
  view is narrower than the 110 degrees X4 draws, such as a Quest 2 or a Reverb G2, the mod turned
  the picture by up to 3.3 degrees towards the head in a way its shaders couldn't do. Parts of the
  picture were cut away along lines from its centre and kept old frames, spiralling outwards as
  the head moved. The Quest 3 and the Steam Frame never had it. All headsets now work as those two
  do.
* **The map's 3D view no longer comes up empty on cards with less memory.** X4 puts the map's image
  in fixed-size blocks, and the mod doubles that image, one for each eye. On an 8 GB card the
  blocks are half the size they are on a 24 GB one, so above about 2900 per eye the doubled image
  didn't fit and the map stayed empty. The mod now notices and gives X4 back the single image:
  the map is then flat instead of in depth, but it's there.

## v1.0.0-rc9 — 2026-11-23 — Ninth release candidate: the headset's frames back on NVIDIA

The ninth release candidate for 1.0. Packages call it `1.0.0~rc9` (Arch: `1.0.0rc9`), which
installs over rc1 to rc8 as an upgrade and sorts before 1.0.0.

Take the package named for your system: Arch, Ubuntu 24.04, Ubuntu 26.04, Debian 13 or Fedora,
or the zip for anything else.

* **NVIDIA: the headset gets its frames back.** rc8's fix for the shaking made the headset's
  runtime wait for each copy of X4's picture, and the mod then sent the headset far fewer frames:
  on an RTX 3070 laptop about 50 a second instead of 144 through WiVRn, and about 30 through
  SteamVR. X4's picture now goes into three images of the mod's own first, and only once it's
  complete is it copied on into the runtime's and handed over. On the same laptop: 134-143 frames
  a second through WiVRn and 82-90 through SteamVR, with 2016 per eye; with 2816 through SteamVR,
  58-84 instead of 18-22. Every picture X4 drew is still shown, and it's as smooth to the eye.
  X4's frame rate doesn't change. It takes some graphics memory: about 95 MB with 2016 per eye,
  190 MB with 2816, 430 MB with 4224. AMD cards don't need it, and don't use it.
* **The pointer starts in the middle of the view after a load, even if the mouse moved while X4
  was starting.** A mouse movement over the window in X4's first seconds left the mod with the
  id of a window X4 then closed: the pointer stayed at the edge, outside what the headset shows,
  until steering was toggled.

## v1.0.0-rc8 — 2026-11-21 — Eighth release candidate: no more shaking on NVIDIA, and X4 in front of you (issue #4)

The eighth release candidate for 1.0. Packages call it `1.0.0~rc8` (Arch: `1.0.0rc8`), which
installs over rc1 to rc7 as an upgrade and sorts before 1.0.0.

Take the package named for your system: Arch, Ubuntu 24.04, Ubuntu 26.04, Debian 13 or Fedora,
or the zip for anything else.

* **No more shaking on NVIDIA cards.** On NVIDIA the headset's runtime gets a queue of its own on
  the graphics card, and nothing made it wait for the mod's copy of X4's picture: it was often
  handed a picture still being copied, and could show what that image held before. That's an
  older picture under the new one's pose, which shakes whenever you move your head. Its queue now
  waits for each copy. On an RTX 3070 laptop with a Steam Frame, switching it on and off at each
  recentre was "night and day" through WiVRn, and even clearer through SteamVR. X4's frame rate
  doesn't change. AMD cards never had it: there the runtime shares X4's queue.
* **A frame's pose always belongs to its picture.** When X4 handed a new picture to the headset
  just as a frame was being sent, the frame could go out with the new picture and the previous
  picture's pose: about 2% of frames on an RTX 5090 at 144 Hz, 0.36% on a Radeon. The mod now
  checks at the last moment, where no picture can be handed over, and sends the pose of the
  picture actually going out. It costs one check per frame.
* **X4 appears where you're looking, whatever the headset thinks is forward (issue #4).** With
  rc7, forward was the headset's seated forward, which WiVRn sets wherever the headset was last
  recentred: behind issue #4's player again. The mod now sets it itself. When the loading panel
  goes away, X4 appears where the panel was (it follows your gaze), and each time the headset
  recentres, forward is set again to where you face, even when a headset's recentre turns too
  far: the Steam Frame's through WiVRn landed 55-79 degrees off, and the mod put each right.
  Tried on a Quest 3 and a Steam Frame, each through WiVRn and SteamVR. **Where forward is:
  stage** in Advanced keeps the play area, as before.
* **"Nothing in the headset while X4 starts" works.** In rc7, Advanced's **Loading panel in
  the headset** set to that choice still showed the panel.

Known: on NVIDIA, waiting for each copy means the mod now sends the headset fewer frames, and the
runtime fills in the rest; on the laptop, about 65 a second through WiVRn and about 40 through
SteamVR, where a few of X4's pictures were never shown. It still looked much smoother. Handing the
runtime only finished copies, so it never waits, is the next step.

## v1.0.0-rc7 — 2026-11-19 — Seventh release candidate: a working recentre (issue #4), and no twitch on foot or in F2-F4

The seventh release candidate for 1.0. Packages call it `1.0.0~rc7` (Arch: `1.0.0rc7`), which
installs over rc1 to rc6 as an upgrade and sorts before 1.0.0.

Take the package named for your system: Arch, Ubuntu 24.04, Ubuntu 26.04, Debian 13 or Fedora,
or the zip for anything else.

* **The headset's recentre works (issue #4).** The mod took "forward" from the headset's play
  area, which points wherever its boundary was set up: a player sitting the other way round found
  X4's menus and cockpit behind him, and recentring did nothing. Forward is now the headset's
  seated one, which its own recentre moves (holding a Quest's Meta button; in SteamVR, "Reset
  seated position"), with the head's lean measured again from there. Tried on a Quest 3 through
  WiVRn, where it recentres exactly. The help says what to do when the scene isn't in front of
  you, in every language; **Where forward is** in Advanced puts back the play area
  (`X4VR_SPACE=stage`).
* **No more twitch on foot and in F2-F4.** Turning the head while walking or in an external view
  made the whole view twitch, on a Quest 3 and a Steam Frame alike, while the cockpit was smooth.
  X4 applies head-look a frame late in every view; the cockpit already told the headset X4's own
  camera, delay included, but on foot and in the external views each frame told it the newest
  head-look angle, a frame ahead of its picture. They now tell it the angle the picture was drawn
  with: in a blind A/B, smooth with it and twitching without it, every time.
* **Choices in the launcher's Advanced window**, for what a player may want to change: where
  forward is (the seated forward, or the play area's as before), the loading panel in the
  headset, and looking around on foot and in the external views. Each names its variable and
  lists its values, saying what each does, the default marked; a value other than the default
  writes its line in the list of extra variables below, which still takes anything else. Fixes
  behind a variable aren't offered. The help says so in every language.
* **A smaller correction is paired with its picture too.** Each frame sent to the headset says
  where it was drawn from; since rc4 that has been X4's camera (or head-look's angle on foot) as
  it was when the picture was drawn. A small correction added on top was still read when the frame
  was sent. It's now the one the picture was drawn with. On the setups tried that correction is
  always zero, so nothing changes there.

Known: through WiVRn, the Steam Frame's recentre turns the scene too far, whichever way **Where
forward is** is set; it moves even the play area, which a Quest's recentre doesn't. The Frame's
software is new (a SteamOS beta), and so is WiVRn's support for it. On it, choose `stage` and
don't recentre.

## v1.0.0-rc6 — 2026-11-19 — Sixth release candidate: VR when X4 is started from Steam, and Monado

The sixth release candidate for 1.0. Packages call it `1.0.0~rc6` (Arch: `1.0.0rc6`), which installs
over rc1 to rc5 as an upgrade and sorts before 1.0.0.

Take the package named for your system: Arch, Ubuntu 24.04, Ubuntu 26.04, Debian 13 or Fedora,
or the zip for anything else.

* **VR when X4 is started from Steam.** With the launch options the launcher gives you, Steam
  starts X4 inside its runtime container, which has no OpenXR loader, so X4 ran flat: the picture
  for the headset on the monitor, nothing in the headset. The system's loader can't be used in
  there either (Arch's needs a library the container lacks). The mod now ships Khronos' OpenXR
  loader (release 1.1.60, built with everything it needs inside) beside its Vulkan layer, and uses
  it wherever the system has none; everywhere else the system's goes first. Packages and the zip
  carry it, with its licence and jsoncpp's. Played that way with WiVRn and a Steam Frame.
* **Monado, for wired headsets.** While Monado runs, the launcher finds it and X4 uses it, even
  though Monado never makes itself the system's default VR runtime. When Monado's service is
  installed, the VR row's Start menu can start it. With no headset connected Monado runs a
  simulated one, and the row says no headset is connected rather than "VR ready". The help says so
  in every language.
* **A warning of its own for lsfg-vk**, when it's installed for the whole system (it then loads
  into every Vulkan program, the VR runtime included) or when any variable naming it is set, in
  your environment or in X4's launch options in Steam. lsfg-vk can keep the mod from working, so
  the launcher asks you to disable it for the whole system while you play in VR, not only for X4;
  with `DISABLE_LSFGVK=1` in your environment the warning goes away. The help says so in every
  language.
* **A bug report says when the session was flatscreen.** Playing flat runs nothing of the mod's, so
  it left no log, and a report made afterwards took the last VR session's log for it, with the flat
  game's launch output beside it. The Flatscreen box now leaves a short log saying X4 ran without
  the mod; the report window lists that session as flatscreen, and the report's summary says so.
* **The launcher no longer says DLSS hasn't been played in a headset:** it has, on an RTX 3070
  laptop and an RTX 5090, each under SteamVR with a Steam Frame, in both eyes.
* **Ticking Flatscreen says why the eye size, the upscaler and Debug log grey out:** they're only
  for VR, and a flat game uses X4's own graphics settings. On an NVIDIA RTX card it adds that DLSS
  can be turned on there too; a greyed "DLSS Auto" had read as DLSS not being available.

Known: with DLSS on, X4 9.00 can crash while quitting, with or without the mod. It's X4's own:
started flat without the mod, it crashes when quitting too (an RTX 3070 laptop), and where it was
caught with the mod (an RTX 5090), the crash was inside X4's own FidelityFX shutdown
(`ffxCasContextDestroy`).

## v1.0.0-rc5 — 2026-11-18 — Fifth release candidate: the whole mod under a privileged gamescope, and no crash without an OpenXR loader

The fifth release candidate for 1.0, for the first bug report from a player (issue #4). Packages
call it `1.0.0~rc5` (Arch: `1.0.0rc5`), which installs over rc1 to rc4 as an upgrade and sorts
before 1.0.0.

Take the package named for your system: Arch, Ubuntu 24.04, Ubuntu 26.04, Debian 13 or Fedora,
or the zip for anything else.

* **With some distributions' gamescope (Nobara's, in issue #4), X4 started without half of the
  mod**: no head-look, menus left fixed in the room behind you, recentring doing nothing, the
  cursor gone. That gamescope has extra privileges (to raise its own priority), and the system
  then strips the setting that loads the mod's injector from everything gamescope starts. The
  launcher now hands it to X4 directly; tested with a gamescope given that privilege. Elsewhere
  nothing changes.
* **No more crash at start when X4 can't find the OpenXR loader**, as happened when starting X4
  from Steam inside its runtime container. X4 now plays flat and the log says why, and that
  the launcher's Play starts X4 outside the container.
* **Bug reports say plainly when X4 ran without the injector**, which used to be one quiet line.

## v1.0.0-rc4 — 2026-11-15 — Fourth release candidate: smooth head motion, and NVIDIA under SteamVR

The fourth release candidate for 1.0. Packages call it `1.0.0~rc4` (Arch: `1.0.0rc4`), which
installs over rc1, rc2 and rc3 as an upgrade and sorts before 1.0.0.

Take the package named for your system: Arch, Ubuntu 24.04, Ubuntu 26.04, Debian 13 or Fedora,
or the zip for anything else.

* **Head motion is smooth in the cockpit, on foot and in the external views.** About one frame in
  ten was shown to the headset as if drawn for a newer head position than it was, sometimes by
  several degrees, so the headset placed it for that newer position and it landed off by the gap.
  It looked like jitter when turning the head, strongest on a Steam Frame and clearly there on a
  Quest 3 too. Each frame now carries the head position it was drawn with. The map wasn't
  affected. `X4VR_DECLARE_PAIRED=0` brings the old behaviour back, for comparison.
* **NVIDIA cards under SteamVR no longer freeze or crash at the start.** On NVIDIA, X4 and
  SteamVR's compositor froze together a few seconds after the headset showed the game, or right
  after the loading picture. The mod was treating some of the VR runtime's own graphics work as
  X4's: two threads could send work to the runtime's queue at the same time, and the runtime's
  own images and drawing passes were changed as if they were X4's. All of the runtime's work now
  goes to the driver as the runtime asked. **Verified on one computer so far** (an RTX 3070
  laptop with a Steam Frame, under SteamVR); reports from other NVIDIA cards are very welcome.
* **DLSS has worked in a headset for the first time**, on that same laptop, in both eyes. A crash
  at the start with DLSS chosen is fixed: the mod asked X4 about DLSS before X4 had started it.
  **This too is verified on that one computer only**, so far.
* **Bug reports carry more of what a VR problem needs**: SteamVR's own logs (when SteamVR was
  used), the list of Vulkan layers that load into every program, and the kernel's messages about
  the graphics driver, which show whether the GPU itself hung. They're scrubbed like the rest, and
  "Show the files" lets you read them before sending. When the headset stops getting frames, the
  mod's log now says where the game is stuck.
* **The loading picture appears at once under WiVRn**, instead of after a few refused tries.

Known: on an 8 GB card, an eye size of 4000 under SteamVR runs out of video memory and SteamVR
crashes; choose a smaller eye size there. Once, on the laptop with DLSS, X4 stopped responding
when quitting from its menu. If that happens to you, stop it with
`pkill -ABRT -f "X4 Foundations/X4"`, which keeps a record of where it was stuck, and send a
report.

## v1.0.0-rc3 — 2026-11-11 — Third release candidate: the help explains VR's own list of extensions

The third release candidate for 1.0. Packages call it `1.0.0~rc3` (Arch: `1.0.0rc3`), which
installs over rc1 and rc2 as an upgrade and sorts before 1.0.0.

Take the package named for your system: Arch, Ubuntu 24.04, Ubuntu 26.04, Debian 13 or Fedora,
or the zip for anything else.

* **The help says that VR keeps its own list of enabled extensions**, in every language. It's
  copied from your flat game's the first time you play in VR; after that, turning an extension on
  or off in one doesn't change the other, so in VR you use X4's extensions menu as usual. Deleting
  `content-x4vrmod.xml`, beside X4's `content.xml`, copies your flat list into VR again at the
  next VR session.

## v1.0.0-rc2 — 2026-11-09 — Second release candidate: the headset shows X4 loading, and the launcher warns about frame generators and overlays

The second release candidate for 1.0, for what the first one's testing found: on an RTX 5090
player's first start the headset stayed empty for a minute while X4 loaded, and the player stopped
the game, with lsfg-vk loaded into X4 as well. Packages call it `1.0.0~rc2` (Arch: `1.0.0rc2`), which
installs over rc1 as an upgrade and sorts before 1.0.0.

Take the package named for your system: Arch, Ubuntu 24.04, Ubuntu 26.04, Debian 13 or Fedora,
or the zip for anything else.

* **The headset shows something while X4 loads.** The VR session is up seconds after X4 starts,
  and X4's first frame can be a minute later on a first start, while it reads its data and the
  graphics driver prepares its shaders. The headset used to stay empty all that time, and a player
  stopped the game taking it for a hang. Now the mod's picture stands in front of you with "X4 is
  loading" in the launcher's language, until X4 draws steadily.
* **The launcher warns about frame generators and overlays** that would load into X4, such as
  lsfg-vk, MangoHud, vkBasalt and vkShade: they work on the flat picture X4 draws, not on what the
  headset shows. An amber line names each and why it would load (it loads into every Vulkan
  program, your environment turns it on, or X4's launch options in Steam do), and the help says
  why to turn them off for X4. The mod's log names any it finds loaded, for bug reports.
* **The launcher's language list is called "Launcher language"**, and its tooltip says X4 keeps
  the language chosen for it: "Language" alone looked as if it might change the game's too.
* **Steam installed as a Flatpak is named as unsupported**, instead of failing without a word:
  its sandbox can't reach the mod, and it makes VR harder for every game. The launcher marks
  a copy of X4 that Steam's Flatpak installed, with a help section saying why and what to use
  instead, and `x4vrmod run` refuses it. It isn't planned for now, and may come if players ask.
* **The Debug log option's tooltip says where its log goes**, and the help names the logs' folder,
  `~/.local/state/x4vrmod/logs`.

## v1.0.0-rc1 — 2026-11-08 — Release candidate for 1.0: sharp menus when streaming, F6 everywhere, the launcher in five languages

The first release candidate for 1.0. If nothing turns up that needs fixing, this is what 1.0
will be; if something does, a second candidate comes first. Packages call it `1.0.0~rc1`
(Arch: `1.0.0rc1`), which sorts before 1.0.0, so 1.0 will install over it as an upgrade.

Take the package named for your system: Arch, Ubuntu 24.04, Ubuntu 26.04, Debian 13 or Fedora,
or the zip for anything else. **Ubuntu 26.04's was added the day after**, when a player found
that 24.04's won't install there: 26.04's Qt 6.10 names its libraries without the "t64" that
24.04's carry (`libqt6gui6`, not `libqt6gui6t64`). It's the same v1.0.0-rc1, built on 26.04.

* **The launcher speaks Brazilian Portuguese, French, Russian and German**, as well as English: the
  window, its messages and its help. It starts in your system's language, and the Language list
  below GameMode changes it. The translations are a first draft, and corrections are welcome as
  pull requests or comments on an issue. Bug reports and the `x4vrmod` command stay in English,
  so whoever reads them can; X4 keeps its own language.
* **Fixed: F6's information overlay was half size when docked or on foot.** F6 is now recognised by
  the camera X4 draws it through, so its overlay fills the window everywhere, as it did in flight.
* **Fixed: the launcher didn't see a running SteamVR** unless SteamVR was your default OpenXR
  runtime: with no runtime file, it said "No VR runtime running" even with the headset connected.
  It now finds SteamVR's own manifest beside the running SteamVR, and points X4 at it. SteamVR
  waiting for its headset now reads "Headset not connected", not an OpenXR error code.

* **Fixed: in the map and other full-screen menus, only a square in the middle was sharp** when
  streaming, through WiVRn with its foveated encoding on (the default) or through Steam Link.
  Streamers keep full detail only in the middle of their picture, and in a menu that middle stayed
  on the menu while you looked around. The mod now redraws full-screen menus for where you look,
  so the sharp area follows your gaze, and the menu stays where it was. Played on WiVRn and on
  Steam Link (takes 419 and 420). The same goes for every view the mod holds still: F6, and menus
  with the HUD down, on foot too.

## v0.9.10 — 2026-11-07 — GOG, a launcher window, DLSS, packages

* **New: GOG's X4 works, all of it.** The mod's patches find X4's code wherever a build keeps
  it, so a hotfix that only moves things is fine too. Played on GOG's X4, flying (take 410).
* **New: a launcher window** (`x4vrmod-launcher`): finds X4, shows what's ready and what isn't,
  installs and uninstalls, and has Play, Flatscreen, Debug log and Report a bug. The command line
  is `x4vrmod`.
* **New: DLSS,** with an NVIDIA RTX card. Tried on an RTX 3070 with no headset, both eyes correct.
  **Not yet played in a headset.**
* **New: GameMode,** a checkbox when Feral GameMode is installed.
* **New: packages** for Arch, Ubuntu, Debian and Fedora, and a zip for anything else.
* **Changed: the eye distance comes from your headset** and follows its dial while you play. The
  stereo differs slightly from earlier releases if your eyes aren't 64 mm apart. `x4vrmod config
  set ipd 0.064` gives the old behaviour.
* **Changed: X4's loading screen in VR is the mod's,** with its version, build and date.
* **Fixed: X4 could overwrite your `content.xml` with the mod's extensions on.** Saving went to
  your file, in every release up to v0.9.9. It now goes to the mod's own copy.
* **Fixed: a profile X4 had never started** got a black headset and the picture on the flat
  screen, and the extension stayed off.

## v0.9.9 — 2026-11-01 — the shipping line is the default; interior lights no longer flicker

The state of take 402 (code identical to commit 963fb64): take 399's fix
(`take-399-pose-ring`, commit 0b2fe36) with the pose ring at 1024 regions,
each held until its command buffer is recorded again or freed, which the
ring's own measurements in takes 399–401 asked for. Take 402: up to 75
command buffers per frame, at most 207 regions held, 0 shared. Patola:
* take 385: *"All working."* (the bare launcher, 47 defaults);
* take 399: *"this bug seems to have been fixed for good"* — standing still,
  leaning, walking, seated glancing back, and in a Hyperion as well as the
  Manticore.
* take 402: *"no issues whatsoever."*

* **New: the shipping settings are the default.**
  `./launch/x4vr-launch.sh` with nothing set plays like v0.9.8's command
  line, at 2816² per eye. The table is `launch/defaults.conf`.
  * An explicit setting wins; `X4VR_DEFAULTS=0` applies none.
  * `X4VR_H` alone sets the eye size: `X4VR_W` and `X4VR_RES` follow.
  * No upscaler unless `X4VR_UPSCALE` asks for one, at any eye size. (For
    takes 385–386 the defaults turned FSR on above 2816²; that made 3072²
    native impossible without an override, so the pairing moves to the
    graphical launcher.)
  * Every run's log line records all values, so old take lines still replay
    exactly; to replay one from before take 385 as it ran, add
    `X4VR_DEFAULTS=0`.

  | Variable | New default | Code default (`X4VR_DEFAULTS=0`) |
  |---|---|---|
  | `X4VR_H` / `X4VR_W` / `X4VR_RES` | 2816 / 2×H / H×H | from the config's SBS size |
  | `X4VR_UPSCALE` | none | none |
  | `X4VR_FOV` | 1.4917 | the profile's |
  | `X4VR_IPD` | 0.064 | 0.064 |
  | `X4VR_HEAD_6DOF`, `X4VR_VR` | 1 | off |
  | `X4VR_GAMESCOPE`, `X4VR_EXTENSIONS`, `X4VR_SBS`, `X4VR_MV`, `X4VR_STEREO`, `X4VR_POSE`, `X4VR_PROJ_LIVE`, `X4VR_BINDLESS_PATCH`, `X4VR_BINDLESS_MIRROR`, `X4VR_MASK_PRESENT`, `X4VR_CAMREAD`, `X4VR_CAMLOOP`, `X4VR_HEADLOOK`, `X4VR_HEADLOOK_WRITE`, `X4VR_HEADLOOK_EXTERNAL`, `X4VR_HEADLOOK_FOOT`, `X4VR_HUD_MOUSE`, `X4VR_STEER_PICK`, `X4VR_DECLARE_RENDERED_POS` | 1 | off |
  | `X4VR_PROJ_INVPROJ`, `X4VR_ROLL_STEREO`, `X4VR_HEADLOOK_MENU_CENTRE` | 1 | on (unchanged) |
  | `X4VR_SBS_LAYERS` / `X4VR_SBS_RIGHT_LAYER` | 2 / 1 | 1 / 0 |
  | `X4VR_DECLARE_RENDERED_ROT` | 2 | 0 |
  | `X4VR_CURSOR_CANVAS` | auto | off |
  | `X4VR_STEER` | a | off |
  | `X4VR_OFFAXIS` | off | the compiled canting |
  | `X4VR_CSM_COVER` | 0.663 | unpatched |
  | `X4VR_CANVAS_M` | 1000 | 0.7 |
  | `X4VR_UI_FOV` | 1.0 | 1.0 |
  | `X4VR_UI_WGATE` / `X4VR_UI_WGATE_W1` | 0.02 / 0 | 0.02 / on |
  | `X4VR_HEADLOOK_GAIN` / `_KP` / `_LEAD` | 0.115 / 0.25 / 1.0 | 0 / 0 / 0 |
  | `X4VR_HEADLOOK_YAW_LIMIT` / `_PITCH_LIMIT` | 180 / 75 | X4's 65 / 35 |
  | `X4VR_HEADLOOK_RAW` | 191 (F13) | none |
* **Fixed: interior lights flickered in VR** (takes 391–399). Inside ships
  such as the Manticore and the Hyperion, whole lights switched on and off
  many times a second, pink nebula light against white interior light.
  * **The cause.** The per-frame head values (the eye offset turned with head
    tilt, the seated head's shift and forward offset) reach X4's shaders
    through a small buffer. It had 4 regions shared by every command buffer
    X4 records (up to 94 per frame), so a region could be rewritten while a
    queued buffer still read it: its lighting saw a newer head pose than its
    depth pass, and shadow tests on grazing surfaces flipped.
  * **The fix.** One set of head values per X4 frame, and a ring of 1024
    regions in which each region stays with its command buffer until X4
    records that buffer again or frees it. Vulkan forbids either while the
    buffer may still run, so a released region is free by the API's own
    rule. X4 submits many buffers again without re-recording them (26,936
    times in take 401), and those keep their region. Each run logs the ring
    (`pose ring`); the scorer fails any two buffers sharing a region.
    `X4VR_POSE_FRAME=0` restores the old ring. The ring's own measurements
    drove each step: take 399 (256 regions, up to 94 buffers per frame),
    take 400 (1024, still 202 early reuses) and take 401 (an age rule that
    handed on the region of a buffer resubmitted every few frames).
  * **Also fixed on the way:**
    * the lighting passes' position reconstruction now undoes the seated
      forward offset. It ignored a seated lean and placed lit pixels up to
      20 cm off;
    * X4's depth-only passes and a few others drew through a second
      eye-offset route that ignored head tilt and head position (take 397;
      `X4VR_MVP_ROLL=0` restores it). They now follow both, like every other
      world pass.
* **Fixed: going from one menu to another while paused** no longer flips the
  view to the window for a moment. A paused state with no full-screen menu
  counts as the Pause key only after about 0.1 s with none up.
* **Changed: one extension, `x4vrmod`,** replaces three (packaging plan,
  decision 5): the look-around limits (180/75) and the camera sway removal
  in one settings diff, the same twelve settings as before.
  * `x4vrmod_lookaround` and `x4vrmod_nosway` are merged into it;
    `x4vrmod_headlook` is dropped, with its switch `X4VR_HEADLOOK_SPEED_EXT`
    (unused since take 351: the injector holds X4's look follower still per
    camera mode).
  * Its manifest says `enabled="0"`: a vanilla session that finds it leaves
    it off. Mod sessions enable it through the content.xml fork, as before.
  * Migration: with `X4VR_EXTENSIONS=1` (a default) the launcher removes the
    three old directories from X4's `extensions/` folder and says so, and
    the injector serves an old id still listed in your fork as disabled. A
    vanilla `content.xml` is still never written.
* **New: both libraries carry their version** (`git describe`) and print
  it on their first log line: `instance created (app=X4) … [X4VRMOD v…]` and
  `injector loaded into pid … [X4VRMOD v…]`. The scorer prints a `build`
  line and FAILs a run whose layer and injector differ.
* **Changed: the C++ runtime is linked in.** The layer and the injector link
  libstdc++ and libgcc statically and export only their entry points (4 and
  39 symbols), so a different C++ runtime in X4's process, Steam's for
  instance, cannot clash with ours. `tests/check-exports.sh` checks both
  after every build.
* **Instruments:**
  * scorer blocks `build`, `env`, `pose-ring`, and the `mvp route` line under
    `roll`;
  * `tests/spirv_interp.hpp`, a float32 interpreter for patched shader code.
    `vert-eye-check` runs both eye-offset routes on the same inputs;
    `eye-roundtrip-check` runs the vertex stage and the lighting
    reconstruction back to back;
  * `tests/run-deploy-extensions.sh`.

**Known limitations:**
* **Motion vectors.** X4 computes its motion vectors before the per-eye
  offset, so each eye carries half the eye separation as motion. If FSR 3 ever
  smears in both eyes, this is the cause.
* **SteamVR at high resolution:** at 4224² per eye the image is garbled
  under SteamVR, clean under WiVRn.
* **The map** has depth up to about 4068² per eye and is flat above.
* The start menu shows as a window. F6 entered on foot keeps the small
  overlay.
* **Menu text** is small at the default UI scale. A 2x UI was tried (take 389)
  and reverted.

**How to run.** `./launch/x4vr-launch.sh` — 2816² per eye, no upscaler. For
larger eyes set `X4VR_H` alone (e.g. `X4VR_H=4224`) and add
`X4VR_UPSCALE=<mode>` to upscale (README, *Resolution and upscaling*). To
replay a take line from before take 385 exactly as it ran, add
`X4VR_DEFAULTS=0`.

## v0.9.8 — 2026-10-31 — FSR 1 and FSR 3 in both eyes; the Pause key stays immersive

The state of take 384 (`take-384-pause-key`, code identical to commit
ca8e364). Patola:
* take 380: *"It worked phenomenally well… I saw images in each eye every time
  with correct depth"*;
* take 383: *"FSR3 seems to be working well now, I saw no smearing, no
  jittering, no artifacts. It seems to be as good as FSR1"*;
* take 384: *"It worked! We have the pause fix and FSR3 implemented"*.

* **New: X4's upscalers in VR.** `X4VR_UPSCALE=<mode>` picks one; the README
  section *Resolution and upscaling* lists every mode and its render size.
  Frame generation stays off.
  * **FSR 1** (`fsr_*`, `X4VR_FSR_STEREO`, on by default). X4's own FSR 1
    pass (EASU then RCAS) reads and writes through X4's bindless tables,
    so it wrote the left eye only and the right eye's scene was black.
    The layer now creates those two shaders patched to add
    WorkGroupID.z × offset to their table indices, and runs each eye-sized
    dispatch twice over, the second half for the right eye's layer.
  * **FSR 3** (`fsr3_*`, `X4VR_FFX_STEREO`, on by default). FSR 3 is AMD's
    FidelityFX SDK linked into X4: 11 compute passes with their own
    descriptor sets and their own history images. The layer records every
    FidelityFX dispatch a second time for the right eye, through twin
    descriptor sets:
    * images already doubled are used at layer 1;
    * each single-layer image FidelityFX writes gets a right-eye copy, and
      every barrier and clear reaches the copy too.

    No shader is changed.
  * Measured at 4224² per eye on an RX 7900 XTX (different scenes, so rough):

    | Mode | Frame time |
    |---|---|
    | none | 29.1 ms |
    | FSR 1 Quality | 13.24 ms |
    | FSR 3 Balanced | 16.72 ms (60 fps) |
  * FSR 3's right-eye copies take about 730 MiB of video memory per
    FidelityFX context. X4 creates two, so 1548 MiB in all.
* **Fixed: the Pause key no longer turns the cockpit and walking into a
  window.** A pause with no full-screen menu up keeps the view, as F2/F4
  always did; the ESC menu is still the window in front.
* **Fixed:** `tests/run-no-exit-destructors.sh` had failed since take 372;
  both binaries registered exit-time destructors again.
* **Instruments:**
  * `X4VR_COMPLOG=1` logs compute modules and dispatches with the images
    bound. It survives the driver reusing a destroyed module's handle,
    which FidelityFX causes.
  * The scorer gains `fsr`, `ffx` and `pause` blocks.

**Known limitations:**
* **Motion vectors.** X4 computes its motion vectors before the per-eye
  offset, so each eye's carry half the eye separation as motion. It is
  invisible in takes 383–384 (most likely the cockpit writes none); if FSR 3
  ever smears in both eyes, this is the cause.
* **SteamVR at high resolution:** at 4224² per eye the image is garbled
  under SteamVR, clean under WiVRn.
* **The map** has depth up to about 4068² per eye and is flat above.
* The start menu shows as a window. F6 entered on foot keeps the small
  overlay.

**How to run.** The play command is unchanged from v0.9.6 (2816² per eye, no
upscaler; see v0.9.7 below). To upscale, add `X4VR_UPSCALE=<mode>`. For
larger eyes, change `X4VR_H`, `X4VR_W` and `X4VR_RES` together. Take 384's
line in docs/known-good-runs.md is 4224² with FSR 3 Balanced, with two
instruments on.

## v0.9.7 — 2026-10-31 — larger eyes: the HUD stays put and the map draws

The state of take 378 (`take-378-map-pool`, code identical to commit
4936e46). Patola: *"It worked! The map was presented perfectly. I scroll
through it, did zoom in and out, and I put it in perspective to check if
everything was working and it was."*

* **Fixed: the lower HUD no longer moves with the resolution.**
  * X4 places the left panel, the radar and the right panel with a
    correction for screens narrower than 4:3, which our square eyes always
    are. With a UI scale below 1 it grows without bound as the height grows:
    at 4224² per eye it threw the left panel across to the right.
  * The mod now serves X4's "HUD scale" option off in every mod session, and
    the placement no longer depends on the height. Menus keep your UI scale.
* **Fixed: the map at large eye sizes** (sectors, ships and routes were
  invisible above about 4060² per eye).
  * **The memory threshold.** X4 takes the memory for images it creates
    after start-up from blocks of 255.8 MiB, and has no other way to place
    them. An image that needs more is thrown away and created again on the
    next frame, forever.
  * The layer gives the right eye its own layer in X4's render targets, which
    doubles their memory. The map's 3D view (screen-sized, 16-bit
    floating-point colour) then needs 268 MiB at 4224² per eye. X4 never
    allocated it, re-created it about 40 times a second, and drew the map
    into nothing. It is not the card's memory: 10.9 of 24 GiB were in use.
  * **The fix:** an image that, doubled, would need more than 248 MiB keeps
    the single layer X4 asked for. X4's main eye targets are exempt; they
    live in 512 MiB blocks. The map's view then fits, and both eyes see the
    left eye's copy of it.
  * **So the map has depth up to about 4068² per eye (4000² does, 4096²
    does not) and is flat above.** Nothing changes below that size.
  * If an image kept single-layer this way were ever drawn per eye, the layer
    says so (`mv: POOL-SINGLE ...`) and the scorer fails the run.
* **New: `X4VR_UPSCALE`** selects X4's upscaler (`<upmode>`, one of the ten
  values X4 9.00 knows); `none` when unset, and frame generation always off.
  **Not usable in VR yet:** with any FSR mode the right eye is not drawn,
  because X4's upscaler runs as compute and the layer does not yet run
  compute once per eye.
* **Fixed:** `X4VR_AA` accepts X4 9.00's anti-aliasing values only. Since
  9.00 the upscaler has its own setting, so `X4VR_AA=fsr_quality` was
  silently ignored, and every "FSR" run so far rendered natively.
* **Fixed:** an image the driver refused to double was still recorded as
  doubled.
* **New instrument:** `X4VR_MEMLOG=1` logs memory requirements, allocations
  and binds for doubled and large images.
* **Plan:** docs/packaging-plan.md (packages, the `x4vrmod-config`
  launcher, debug mode and bug reports).

**Known limitations:**
* **FSR:** see above.
* **SteamVR at high resolution:** at 4224² per eye the image is garbled
  under SteamVR, clean under WiVRn. Lower resolutions are fine on both.
* **Cost:** 4224² per eye ran at ~34 fps on an RX 7900 XTX (take 378);
  2816² stays the default.
* The start menu shows as a window. F6 entered on foot keeps the small
  overlay.

**How to run.** The play command is unchanged from v0.9.6 (2816² per eye):

    X4VR_HEAD_6DOF=1 X4VR_STEER_PICK=1 X4VR_HUD_MOUSE=1 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HEADLOOK_FOOT=1 X4VR_STEER=a X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=2816 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=5632 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HEADLOOK_WRITE=1 X4VR_RES=2816x2816 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_PROJ_INVPROJ=1 X4VR_LOG=/tmp/x4vr-play.log X4VR_DECLARE_RENDERED_ROT=2 X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh

For a larger eye, change X4VR_W, X4VR_H and X4VR_RES together (for 4000²:
`X4VR_W=8000 X4VR_H=4000 X4VR_RES=4000x4000`). The scored shipping line is
in docs/known-good-runs.md, "Take 375".

## v0.9.6 — 2026-10-30 — the HUD clicks where it is drawn; lean; steering targets the ring

The state of take 375 (`take-375-hud-split`, code identical to commit
16ad52d). Patola: *"It worked. Used the lower HUD successfully with highlights
and clicking (the four elements -- left panel, radar in the center, right
panel, and dialogue choices in the center), mouse mode worked both when
looking straight and looking to the side, steering mode too. Map still
perfect."*

* **Fixed: the cockpit HUD answers where it is drawn** (`X4VR_HUD_MOUSE`).
  * Affected: the left panel, the radar/minimap, the right panel's alerts
    and the dialogue choices.
  * Before, they answered only at about twice their drawn distance from the
    centre. In VR the canvas map draws X4's perspective UI at the angle X4
    meant (#76), but X4 kept hit-testing it at its own scale.
  * The object markers, drawn at full size, keep the pointer as it is.
* **New: steering mode targets at the steering ring** (`X4VR_STEER_PICK`).
  Hover, click-select and the gimballed weapons' aim follow the ring, not
  the centre of the view, with the head turned or leaning.
* **New: lean in the cockpit** (`X4VR_HEAD_6DOF`). The head's position moves
  the eye in the world shaders, forward included. X4's own eye stays put, so
  the HUD stays with the cockpit and clicks stay lined up.
* **Fixed: the cursor works right after a load.** X4 left the pointer at the
  window's corner, outside the headset's view, until a steering toggle. It
  is now recentred once per load.
* **Fixed:** while the cockpit right-click menu is open, head-look holds the
  view, so turning the head no longer sweeps the cursor across the menu.
* **Three more approved code patches**, applied in memory to X4 9.00 and
  checked byte for byte first (refused on any other build):
  * X4's pick ray at 0x1d6e0e1 (steering);
  * the UI's mouse feed at 0xa70725 (the ring's shift);
  * X4's layer pick at 0xa24e79 (the perspective branch's scale).
* **The play command adds** `X4VR_HEAD_6DOF=1 X4VR_STEER_PICK=1
  X4VR_HUD_MOUSE=1`.
* Removed: `X4VR_HUD_RAY` and `X4VR_HUD_PICK`, the two attempts that did not
  move the HUD (takes 369–372).

**Known limitations:**
* The start menu shows as a window.
* F6 entered on foot keeps the small overlay.
* Frame pacing at 2816² per eye: a 90 Hz display is starved of about 10–20%
  of its frames (WiVRn shows it as ghosting).

**How to run.** For scored takes, the shipping line (docs/known-good-runs.md,
"Take 375"):

    X4VR_TAKE=<n> X4VR_HEAD_6DOF=1 X4VR_STEER_PICK=1 X4VR_HUD_MOUSE=1 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HEADLOOK_FOOT=1 X4VR_STEER=a X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_LAGLOG=1 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=2816 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=5632 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HEADLOOK_WRITE=1 X4VR_RES=2816x2816 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_POSELOG=1 X4VR_WATCH=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_PROJ_INVPROJ=1 X4VR_CAMDIFF=1 X4VR_LOG=/tmp/x4vr-take<n>.log X4VR_CAMSTAMP=1 X4VR_DECLARE_RENDERED_ROT=2 X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh

For play, the same without the per-frame logging and the instruments:

    X4VR_HEAD_6DOF=1 X4VR_STEER_PICK=1 X4VR_HUD_MOUSE=1 X4VR_HEADLOOK_EXTERNAL=1 X4VR_HEADLOOK_FOOT=1 X4VR_STEER=a X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=2816 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=5632 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HEADLOOK_WRITE=1 X4VR_RES=2816x2816 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_PROJ_INVPROJ=1 X4VR_LOG=/tmp/x4vr-play.log X4VR_DECLARE_RENDERED_ROT=2 X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh

## v0.9.5 — 2026-10-29 — F6's overlay fills its window

The state of take 359 (`take-359-f6-overlay`, code identical to commit
b4197a8). Patola: *"now the overlay covers the whole F6 window, and no
glitch for using F4→F6, and right-click behavior is still working as
before."*

* **Fixed:** the cinematic view's (F6) information overlay covered only
  about half of its window, unreadable and out of keeping with X4's design
  (it represents the fictional screen the scene is shown on).
  * The overlay is X4's UI laid out for the whole flat screen. The canvas
    map that puts the HUD at the angle X4 meant is baked into the UI
    pipelines when they are created.
  * Each such pipeline now has a twin built with X4's own UI vertex stage,
    and the layer binds the twins while F6 is up. In F6, X4's UI is drawn
    exactly as X4 laid it out; everywhere else nothing changes. No shader
    changes.
  * F6 is recognised from X4's state: in the pilot seat, the HUD down, not
    paused, no conversation, and only X4's TopLevelMenu open, held 0.3 s.
  * The canvas cursor is off in F6.
* Tested on the GPU harness under validation (a twin built, bound only in
  F6, no added validation errors) before the take.
* The play command is unchanged.

**Known limitations:** the start menu shows as a window. F6 entered on foot
keeps the small overlay (the signal requires the pilot seat).

## v0.9.4 — 2026-10-29 — F6 is a steady window again

The state of take 358 (code: v0.9.3 plus commit 679e52c). Patola: *"F2, F3,
F4 are now behaving as expected, including the HUD appearing in F2 and F4
and following my head"*; F6 entered from F4 and from the cockpit both
worked.

* **Fixed:** in v0.9.3, the cinematic view (F6) entered from F4 was a window
  glued to the face that followed the head. F6 is drawn through another
  camera; entered from F4, X4 left the player's camera in its external mode,
  so the head was turned into a camera X4 was not drawing. Now the head
  stands down whenever the HUD is down in an external view (F6 hides it), so
  F6 is a steady window, *"like in a television"*.
* The HUD in F2 and F4 follows the head; that HUD is X4's own (vanilla shows
  it in F2/F4, not in F3).
* The play command is unchanged from v0.9.3.

**Known limitations:**
* F6's information overlay covers only about half of its window. It is X4's
  UI laid out for the whole flat screen, shrunk by the canvas scale that puts
  the HUD at the angle X4 meant. Next to be fixed.
* The start menu shows as a window.

## v0.9.3 — 2026-10-28 — the external views are the whole scene

The state of take 354 (`take-354-external-head`, code identical to commit
a8c3b8a). Patola: *"F2, F3 and F4 now worked perfectly, I could even click
elements inside the cameras."*

* **New:** in F2, F3 and F4 the head looks around inside the view, as in the
  cockpit. Each is now the whole scene, not a window in front.
  * X4 culls and hit-tests with the turned camera: elements in the view can
    be clicked.
  * The numpad still orbits F2/F3/F4; X4's orbit is never written.
* **A third approved code patch** (`X4VR_HEADLOOK_EXTERNAL`), applied in
  memory to X4 9.00 and checked byte for byte first. Two sites in X4's
  camera evaluation (0x1929f70):
  * X4's early return at 0x192a27f, the path the external views take;
  * the orbit compose at 0x192a295, which the external views did not reach
    in take 354 and which is kept for completeness.
  For the player's camera outside the cockpit/walking mode, the head's
  rotation is multiplied into X4's result. The view is declared head-turned
  only once that has happened.
* **The play command adds `X4VR_HEADLOOK_EXTERNAL=1`** (below).

**Known limitations:** the cinematic view (F6) and the start menu still show
as a window. F6 is drawn through another camera than the player's.

**How to run** (docs/known-good-runs.md, "Take 354 — THE SHIPPING LINE"):

    X4VR_TAKE=<n> X4VR_HEADLOOK_EXTERNAL=1 X4VR_HEADLOOK_FOOT=1 X4VR_STEER=a X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_LAGLOG=1 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=2816 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=5632 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HEADLOOK_WRITE=1 X4VR_RES=2816x2816 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_POSELOG=1 X4VR_WATCH=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_PROJ_INVPROJ=1 X4VR_CAMDIFF=1 X4VR_LOG=/tmp/x4vr-take<n>.log X4VR_CAMSTAMP=1 X4VR_DECLARE_RENDERED_ROT=2 X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh

## v0.9.2 — 2026-10-28 — the numpad orbits the external views again

The state of take 352 (code identical to commit 1db94d7). Patola: *"F2, F3,
F4 with no drift. So, it's fixed."*

* **Fixed:** in F2 (external) and F3 (target) the numpad no longer orbited
  the view around the ship or the target; it pitched once and froze.
  * The `x4vrmod_headlook` extension zeroed X4's `<lookaround><internal>`
    anglespeed for the whole session, so head-look's written angle would
    stay. The same speed drives those views' orbit.
  * Now X4 keeps its own value. The injector holds it at 0 only while the
    camera is in its cockpit/walking mode, and gives it back in every other
    view.
  * `X4VR_HEADLOOK_SPEED_EXT=1` restores the old extension.
* The play command is unchanged.

**Known limitations:** the external, external-static, target and cinematic
views (F2/F3/F4/F6) and the start menu show as a window.

## v0.9.1 — 2026-10-28 — the volumetric nebula in stereo

The state of take 349 (code identical to commit 46ae135). Patola:
*"Looked from many directions and in many views, from all of them the nebula
looked right. It didn't distort."*

* **Fixed:** in sectors with X4's volumetric fog (Matrix #79B, CEO's Doubt)
  the nebula sat in different parts of the sky in each eye and sheared when
  the head rolled.
  * The fog's ray march takes each pixel's direction by un-projecting the
    near plane.
  * The mod's per-eye inverse projection, right for every shader that
    rebuilds a position, turned that direction by ~18° in opposite senses
    per eye.
  * That module now keeps X4's own inverse projections. The fog has no
    stereo depth of its own, which suits a cloud kilometres away.
  * `X4VR_FOG_RAY_PER_EYE=1` restores the old behaviour.
* The play command is unchanged.

**Known limitations:** the external, external-static, target and cinematic
views (F2/F3/F4/F6) and the start menu show as a window, and the numpad does
not turn the F2/F3/F4 views.

## v0.9.0 — 2026-10-28 — playable in VR

The state of take 343 (`take-343-right-click`, code identical to commit
8ce88d5). Patola, after take 343: *"All the menus, interactions and movement
are good now ... I think the game is entirely playable in VR now."*

**What works**
* In-engine stereo with per-eye lighting at a 110° field, with stable
  shadows (X4 sizes its cascades by 1/tan; the fit is patched in memory).
* **Cockpit:** head-look writes X4's own free-look, so hover and targeting
  keep working. The HUD stays fixed to the cockpit. The mouse-steering
  target is fixed to the cockpit (steering A, the only mode since take 339).
* **Walking:** the head looks around independently; the mouse and arrows
  turn the body; W walks where the body faces. The mouse's up/down is left
  to the head.
* **Menus, all lined up with the cursor:**
  * the map and other full-screen menus;
  * the ESC menu;
  * the cockpit right-click menu, followed from X4's own table of open menus;
  * the compass menus;
  * on foot: interaction menus, NPC dialogues (the cursor starts at the
    options), teleporters, vendors (including Cancel back to the dialogue)
    and the crafting bench.
* WiVRn (default) or SteamVR. gamescope.

**How it touches the game**
* Your own config, input map and content files are opened read-only, once,
  and never written. The mod serves its own forks: `config-x4vrmod.xml`,
  `inputmap-x4vrmod.xml`, `content-x4vrmod.xml`.
* Three data-only extensions are enabled for the mod's sessions only:
  * `x4vrmod_lookaround` (look-around limits);
  * `x4vrmod_nosway` (camera sway off);
  * `x4vrmod_headlook` (holds X4's free-look follower).
* Two approved code patches, applied in memory to X4 9.00 (native Linux).
  Each is checked byte for byte first and refused on any other build:
  * the shadow-cascade fit (`X4VR_CSM_COVER`);
  * the walking camera (`X4VR_HEADLOOK_FOOT`).
* X4's own state is otherwise READ, never called, where X4's function has no
  null check: the steering line, the open-menu table, the conversation.
* Protected UI Mode is untouched; no Lua is installed or run.

**Known limitations (the next work)**
* The external, external-static, target and cinematic views (F2/F3/F4/F6)
  and the start menu show as a window, not the whole scene.
* In some sectors (Matrix #79B, CEO's Doubt) the skybox differs between the
  eyes.

**How to run** (X4VR_TAKE and X4VR_LOG name the log; the same line as
docs/known-good-runs.md, "Take 339 — THE SHIPPING LINE"):

    X4VR_TAKE=<n> X4VR_HEADLOOK_FOOT=1 X4VR_STEER=a X4VR_HEADLOOK_MENU_CENTRE=1 X4VR_HEADLOOK_LAGLOG=1 X4VR_CANVAS_M=1000 X4VR_HEADLOOK_YAW_LIMIT=180 X4VR_STEREO=1 X4VR_HEADLOOK_PITCH_LIMIT=75 X4VR_BINDLESS_PATCH=1 X4VR_H=2816 X4VR_DECLARE_RENDERED_POS=1 X4VR_W=5632 X4VR_ROLL_STEREO=1 X4VR_HEADLOOK_LEAD=1.0 X4VR_HEADLOOK_WRITE=1 X4VR_RES=2816x2816 X4VR_VR=1 X4VR_OFFAXIS=off X4VR_GAMESCOPE=1 X4VR_SBS_RIGHT_LAYER=1 X4VR_HEADLOOK=1 X4VR_EXTENSIONS=1 X4VR_SBS_LAYERS=2 X4VR_UI_WGATE=0.02 X4VR_POSE=1 X4VR_HEADLOOK_RAW=191 X4VR_HEADLOOK_KP=0.25 X4VR_POSELOG=1 X4VR_WATCH=1 X4VR_UI_WGATE_W1=0 X4VR_MV=1 X4VR_PROJ_LIVE=1 X4VR_SBS=1 X4VR_PROJ_INVPROJ=1 X4VR_CAMDIFF=1 X4VR_LOG=/tmp/x4vr-take<n>.log X4VR_CAMSTAMP=1 X4VR_DECLARE_RENDERED_ROT=2 X4VR_MASK_PRESENT=1 X4VR_UI_FOV=1.0 X4VR_IPD=0.064 X4VR_FOV=1.4917 X4VR_BINDLESS_MIRROR=1 X4VR_CAMREAD=1 X4VR_CAMLOOP=1 X4VR_CURSOR_CANVAS=auto X4VR_CSM_COVER=0.663 X4VR_HEADLOOK_GAIN=0.115 ./launch/x4vr-launch.sh
