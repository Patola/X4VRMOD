# The X4VR_* variables, after the knob cleanup

What the mod still reads, and why each one is still there. The cleanup of 2026-12-02 to
2026-12-04 made every fix the only code path (batch 2) and every tuning number a constant
(batch 3); what remains is below. Nothing here is a fix that can be switched off, except the
two launch-script workarounds Patola chose to keep switchable.

A player never needs any of these: the launcher writes the settings and the shipping
defaults (`launch/defaults.conf`, 24 rows) set the rest. The run line every log starts with
(`env: run =`) lists whatever a run had.

## Player settings (the launcher writes them)

| Variable | What it is |
|---|---|
| `X4VR_H` | eye size in pixels; `X4VR_W` and `X4VR_RES` follow it |
| `X4VR_FOV` | X4's field of view (radians); `X4VR_FOV_FITTED` records a fitted one |
| `X4VR_UPSCALE` | X4's upscaler |
| `X4VR_HEAD_6DOF` | the lean: the head's position in the cockpit |
| `X4VR_VR` | submit to the OpenXR runtime (0: flat side-by-side only) |
| `X4VR_IPD` | the eye distance, when set by hand (`x4vrmod config set ipd`) |
| `X4VR_LANGUAGE` | the loading panel's language |
| `X4VR_GAMEMODE` | Feral GameMode (the launcher's checkbox) |
| `X4VR_AA` | X4's own antialiasing option, served through the config fork |

## Advanced's choices (with their values in the help)

`X4VR_SPACE`, `X4VR_LOADING_PANEL`, `X4VR_HEADLOOK_FOOT`, `X4VR_HEADLOOK_EXTERNAL`,
`X4VR_NEBULA`.

## Kept by Patola's decision

| Variable | Why |
|---|---|
| `X4VR_DECLARE_FIELD` | the declared field (native, wide); issue #3's lever |
| `X4VR_FOG_AB` | the nebula A/B (vanilla against ours, blind) |
| `X4VR_UI_LAYER` | experiment: the UI in a composition layer of its own; a possible direction |
| `X4VR_POSE_ROTATE` | experiment: the picture rotated by the pose in the shaders; a possible direction |
| `X4VR_NODCC` | `=0` stops forcing `RADV_DEBUG=nodcc`, without which antialiasing `none` paints X4's frame with a grid of saturated blocks (AMD); kept switchable, to measure its cost |
| `X4VR_GRAB_CURSOR` | `=0` stops forcing gamescope's `--force-grab-cursor`, without which the first-person view pins to the floor; kept switchable |

## Architecture switches (the launcher always sets them)

The GPU harness builds its cases one piece at a time with these, so they stay switches; no
player can turn one off. `X4VR_HEADLOOK`, `X4VR_MV`, `X4VR_STEREO`, `X4VR_POSE`, `X4VR_SBS`,
`X4VR_SBS_LAYERS`, `X4VR_SBS_RIGHT_LAYER`, `X4VR_BINDLESS_PATCH`, `X4VR_BINDLESS_MIRROR`,
`X4VR_PROJ_LIVE`, `X4VR_MASK_PRESENT`, `X4VR_OFFAXIS`, `X4VR_EXTENSIONS`, `X4VR_LOADING_ART`,
`X4VR_GAMESCOPE`, and `X4VR_CANVAS_M` (the UI canvas's switch as well as its distance).

## Levers of the offline suite and the GPU harness

Scenarios and negative controls the tests set; production never does.

| Variable | Used for |
|---|---|
| `X4VR_MULTIVIEW` | `=0`: the device without multiview, the enable test's control |
| `X4VR_FSR_STEREO`, `X4VR_FFX_STEREO` | `=0`: the upscalers' one-eye controls |
| `X4VR_MV_MASK`, `X4VR_MV_PRESENT_LAYER` | draw or present one layer only |
| `X4VR_SHEAR_NODEPTH` | the vertex-patch cases' depth exclusion |
| `X4VR_CLIP_K*`, `X4VR_CLIP_SHIFT*` | direct per-eye matrices |
| `X4VR_POSE_YAW`, `X4VR_POSE_PITCH`, `X4VR_POSE_ROLL`, `X4VR_POSE_TEST_DX`, `X4VR_POSE_SET` | a pose without a headset, its transport, its descriptor set |
| `X4VR_UI_FOV` | the canvas's UI field, `=0` in the off-axis bring-up |
| `X4VR_MV_POOL_MIB`, `X4VR_MV_POOL_LEARN_MIB` | the doubled images' pool (`0` = every candidate) |
| `X4VR_MIRROR_OFFSET` | where the bindless mirror's twins start |
| `X4VR_TEST_CINEMATIC` | F6 without an injector |
| `X4VR_SELF_REPROJECT` | `on` or `off` force the mod's own reprojection, each picture turned to the head at every headset frame (issue #3, `common/x4vr_reproject.hpp`); unset, it is on only for SteamVR's Windows Mixed Reality driver (a Reverb G2), whose compositor doesn't turn the picture by its declared pose; every other headset and runtime is left as it was |
| `X4VR_TEST_DECLARE_NUDGE` | the declared yaw turned by that many degrees in every other 10 s phase: does the runtime use the pose declared with each picture? (issue #3, `layer/x4vr_declare_nudge.hpp`) |
| `X4VR_TEST_SHOW_DELAY_MS` | gamescope's `SDL_ShowWindow` held back, issue #6's race made on demand (`tests/run-gamescope-show-race.sh`) |
| `X4VR_EYE` | phase 4a's one-eye shear, for `tools/measure_parallax.py` |

## Instruments

Patola's rule: they stay, because players' debug logs need them. `X4VR_DEBUG=1` turns on the
first six (`launch/defaults.conf`'s debug level).

`X4VR_POSELOG`, `X4VR_FOOTLOG`, `X4VR_CAMDIFF`, `X4VR_CAMSTAMP`, `X4VR_HOVERLOG`,
`X4VR_HEADLOOK_LAGLOG`; `X4VR_MV_INVENTORY`, `X4VR_PIPE_INVENTORY`, `X4VR_BINDLESS_SURVEY`,
`X4VR_MV_DUMP*`, `X4VR_MV_PROBE*`, `X4VR_DUMP_MATRICES`, `X4VR_DUMP_PPM`, `X4VR_DUMP_SHADERS`,
`X4VR_UI_DUMP`, `X4VR_COMPLOG`, `X4VR_MEMLOG`, `X4VR_DECLTRACE`, `X4VR_LOG_EVERY_FRAME`,
`X4VR_CSM_DEBUG`, `X4VR_CSM_BANDS`, `X4VR_HUDLESS`, `X4VR_CAMSCAN`, `X4VR_CAMWATCH`,
`X4VR_CAMPROBE_HZ`, `X4VR_PANPROBE`, `X4VR_PARAMSCAN*`, `X4VR_PTRWATCH`, `X4VR_FILEPROBE`,
`X4VR_HOVER_VIEW`, `X4VR_LUA`, `X4VR_LUA_DUMP`, `X4VR_PRESENT_MODE`, `X4VR_VALIDATE`,
`X4VR_VALIDATE_LOG`, `X4VR_WATCH*`.

## Plumbing and diagnosis

| Variable | What it is |
|---|---|
| `X4VR_LOG`, `X4VR_TAKE` | where the log goes; a run's name |
| `X4VR_DEBUG`, `X4VR_DEFAULTS`, `X4VR_DEFAULTED` | the debug level; `=0` applies no defaults (an old command replayed exactly); what was defaulted |
| `X4VR_BUILD`, `X4VR_GAME`, `X4VR_INJECTOR`, `X4VR_LAYER_MANIFEST`, `X4VR_NEEDS_STEAM` | where things are; GOG's X4 without Steam |
| `X4VR_NO_CONFIG`, `X4VR_NO_INJECT`, `X4VR_NO_LAYER` | run without a component, to tell which one a problem is in |
| `X4VR_APP` | X4's application name, which the layer recognises X4 by, should X4 ever rename it |
| `X4VR_X11`, `X4VR_SDL_DRIVER`, `X4VR_DECORATED`, `X4VR_FOSSILIZE` | the window system and the Vulkan layer chain, for a machine that needs them |
| `X4VR_VK_EXTENSIONS_FROM`, `X4VR_VK_INSTANCE_EXTENSIONS`, `X4VR_VK_DEVICE_EXTENSIONS` | not settings: the runtime's Vulkan extension lists and which runtime gave them. `x4vrmod run` asks for them before X4 starts and the layer uses them, because asking from inside X4's `vkCreateInstance` hangs X4 under SteamVR on a Vulkan loader older than 1.4.345 (issue #7; `common/x4vr_xr_asked.hpp`) |

The launch script's three experiments (`X4VR_ZEROVRAM`, another workaround for the AMD blocks;
`X4VR_ONE_EYE`, a one-eye render mode; `X4VR_WINDOWS_FULLSCREEN`, a gamescope option from
before stereo) went at the end of the cleanup, on 2026-12-04.
