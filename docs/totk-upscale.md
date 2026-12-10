# Temporal upscaling for Tears of the Kingdom (design study)

Branch `totk-upscale`. Status: **study, nothing implemented yet.**

Goal: give *The Legend of Zelda: Tears of the Kingdom* 1.4.3 (`0100F2C0115B6000`, v720896) the temporal upscalers the host
already runs for Switch 2 games with DLSS (GSR 2, FSR 3.1, FSR 1 with the jitter taken out), and later FSR 4 on the Hexagon
NPU (Vela). The scene would be drawn smaller (`DM_RENDER_SCALE`, which the profile already has) and brought back to full size
with history, instead of the game's own scaling.

The obstacle: TotK on the Switch 1 never calls DLSS, so it hands the host no jitter, no motion vectors and no "here is the
scene" moment. Everything a temporal upscaler needs has to be made by the replay. The static recompilation
[totk-pc-recomp](https://github.com/valentderah/totk-pc-recomp) (MIT, v0.5.2, commit `a08476d`) already does exactly this for
the same game and the same update, on a code base of the same family (an NVN front end from MacNativeGames, replayed into
Vulkan, Ryujinx's shader translator). This study maps its solution onto Peanuts' host.

## What totk-pc-recomp does (runtime/vk_dlaa.c, vk_mvprev.c, vk_exec_draw.c; translator patch 0015)

| Piece | How | Where |
|---|---|---|
| The scene | Recognises the deferred frame: a G-buffer pass with the scene depth (D32F at the scene size) and the R11G11B10F **light target**; lighting and transparents draw into the light target; the upscaler runs at the first pass into the light target after the lighting, before fog and particles (`effects_point`), so post effects and the HUD read the upscaled picture. The game's FXAA and its copy of the scene onto itself are skipped, the dynamic resolution is held at 100 %. | `vk_dlaa.c` (arming, `effects_point`, the scaling pass whose draw is replaced by a blit of the upscaler's output) |
| Jitter | A sub-pixel Halton (2, 3) offset every frame. On 1.4.3 it goes into the game's camera (the projection's centre terms and the view-projection, where the game copies them into its camera blocks: `dlaa_cam_jitter`), because moving only the viewport made water flicker (the game's full-screen passes rebuild positions with the camera). On other updates: the viewport of the scene's draws. | `vk_dlaa.c` `next_jitter`, `halton`, `vk_dlaa_camera_copied`, `cam_offset` |
| Camera motion | Scene depth reprojected through this frame's and last frame's view-projection of the scene camera block (constant bank **c4**), in double precision on the CPU. | `vk_dlaa.c` |
| Object motion | Scene draws whose position reads an object's own blocks (bones **c5**, place **c7**, **c6**, the clock **c14**) are drawn a second time with a vertex-shader variant that computes last frame's position from last frame's blocks and writes the difference into the motion image. The game keeps each object's blocks in two copies that take turns (`addr` this frame, `addr ± step` the next; `step` = the block size rounded to 256 bytes); last frame's bytes come from last frame's **uniform snapshot**, and `vk_mvprev_find` picks which copy was last frame's (`self`, `side`, `nearer`, `none`). | `vk_mvprev.c`, `vk_exec_draw.c` (`vk_mvobj_execute`, `mvobj_draw_`), translator patch `0015-motion-previous-position.patch` |
| The variant shader | Ryujinx translator transform `MotionPrevious.cs`: every operation the position depends on that reads a user bank c3..c16 is computed again reading slot bank + 15 (18..31), where the runtime binds last frame's block; the result goes to a free user output. The runtime is told the output location and the banks the position depends on (an object none of whose banks changed held still). | `tools/xlate/patches/0015-motion-previous-position.patch` (376 lines) |
| Upscalers | DLSS through the driver's NGX; FSR 3.1 compiled from FidelityFX SDK 1.1.4; FSR 4 through AMD's signed FSR SDK 2.4 libraries (Windows; enables `VK_KHR_cooperative_matrix` and `VK_EXT_shader_float8`). All share the arming, jitter, motion vectors and result copy. | `vk_dlaa.c` `evaluate` / `fsr_evaluate`, `vk_fsr3.cpp`, `vk_ffx.c` |

Costs they measured: the object pass about 0.04 ms GPU and 0.8 ms of the replay thread per frame at 1080p on a desktop.

## Where each piece goes in Peanuts' host

| Piece | Peanuts | Notes |
|---|---|---|
| Upscalers | `dm/gfx/vk_android/vka_dlss.c` (GSR 2 3-pass, FSR 1), `vka_fsr3.c` (FSR 3.1), dispatched from `vka_exec.c` `dlss_eval` (`OP_DLSS`, `DM_VK_DLSS`) | Already take colour, depth, motion, jitter, input and output rectangles (`p_dlss`). TotK needs an evaluation that is not an `OP_DLSS`: the replay builds a `p_dlss` itself at the scene's end and calls the same path. |
| The scene | `vka_exec.c` replay loop: `OP_SET_RT` (`vka_rp_set_rt`), `OP_DRAW*`, `OP_BARRIER`, `OP_CLEAR_*` | Port the recognition of `vk_dlaa.c` (G-buffer, light target, effects point, scaling pass) as a per-game rule, keyed by the profile (a `game.tsv` row), not a heuristic for every game. |
| Render size | `DM_RENDER_SCALE` (profile `patches.py`: the view size function `main+0xd5c24`) | Already fixes the 3D views at 0.5–1.0 and turns the dynamic resolution off below 1.0. The upscaler then replaces the game's scaling pass. |
| Constant banks per draw | `vka_draw.c` `OP_BIND_UBO`: `d->b.ubo[stage][index] = {addr, size}` (index = bank) | The camera block (c4) is read from guest memory at the scene's end; object blocks need a per-frame snapshot of what the scene draws bound (new: the recomp's uniform snapshot). |
| Variant shader | `dm/gfx/tools/dmsh_xlate` (offline, at install) over `dm/third_party/ryujinx` | Port `MotionPrevious.cs` and the `IGpuAccessor` query; the job gets a `motion_prev` flag for the profile's scene vertex shaders; the pack carries the variants. Translation is offline, so this changes the build and the pack, not only the host. |
| FSR 4 | Vela's provider (`fsr4vk` + Vela overlay, GPL-3.0) built natively for aarch64, its network on the NPU through `VK_LAYER_VELA_npu` (`VELA_NPU=1`) | Odin 3 / armadaOS with Vela's NPU part only. GPL-3.0: the host binary that links it would be conveyed under GPL-3.0 (Peanuts is MIT, which allows it). Not before phases 1–3 work. |

## Plan

Each phase ends playable and switchable off (`DM_TOTK_TAA=0`, default off until it is good).

1. **The scene and the jitter.** Recognise the scene in the replay (log: G-buffer, light target, effects point, scaling pass found per frame); jitter in the viewport first (simplest), measure the water flicker, then the camera-block jitter of 1.4.3. Acceptance: the log finds the scene every gameplay frame on the Great Sky Island and in the Depths; with jitter on and no upscaler, the picture only shimmers by a sub-pixel.
2. **Camera motion and GSR 2.** Camera motion vectors from depth and c4 (this and last frame's view-projection); a motion debug view (as `dlaa_mvdebug`); build the `p_dlss` at the scene's end and run GSR 2 / FSR 3.1 / FSR 1 through `dlss_eval`'s path at `DM_RENDER_SCALE=0.5`–`0.75`. Acceptance: still and panning views are steady and sharp; Link, whom the camera follows, smears (no object motion yet) — the known limit of this phase.
3. **Object motion.** Port translator patch 0015 into `dmsh_xlate` (pack format and build), the uniform snapshot and the previous-copy pick (`vk_mvprev.c`), and the second draw of moving objects. Acceptance: Link and enemies without trails; replay-thread cost measured on the Odin 2.
4. **FSR 4 on the NPU** (Odin 3, Vela). Vela's provider for aarch64, fed from the same inputs, the network on the NPU. Licence decision before this phase.

## Risks and open questions

- The scene recognition is game-specific and was found by hand in the recomp; it must be checked against Peanuts' replay of the same frames (pass order, formats), which may differ (render passes kept or split differently).
- The c4 layout (where the view-projection sits) and the two-copy rule are per update: 1.4.3 is the one both projects support.
- Peanuts translates shaders at install, so phase 3 changes the build and every TotK install (a pack rebuild), and the pack format gains variants.
- Mobile cost: the object pass draws moving objects twice; the replay thread is the tighter budget on the Odin.
- Mixed licences only in phase 4 (GPL-3.0); phases 1–3 use MIT code from the recomp (keep its notices).

## Sources

- totk-pc-recomp v0.5.2 (`a08476d`): `docs/architecture.md` (DLAA, FSR, chunked replay), `docs/settings.md` (Motion vectors and DLSS), `runtime/vk_dlaa.c`, `runtime/vk_mvprev.c`, `tools/xlate/patches/0015-motion-previous-position.patch`.
- Vela (`5de1650`): `npu-layer/README.md`, `npu-layer/vela_npu_ext.h`, `provider/README.md`, `LICENSING.md`.
- Peanuts: `dm/gfx/vk_android/vka_exec.c` (`dlss_eval`, the replay loop), `vka_dlss.c`, `vka_draw.c` (`OP_BIND_UBO`), `dm/gfx/tools/dmsh_xlate/Program.cs`, `dm/games/0100F2C0115B6000/README.md`.
