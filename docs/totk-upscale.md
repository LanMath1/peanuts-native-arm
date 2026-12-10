# Temporal upscaling for Tears of the Kingdom (design study)

Branch `totk-upscale`. Status: **study; the frame checked on the Odin 2 (below). Nothing of the upscaling implemented yet.**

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

## The frame in Peanuts' replay (Odin 2, 2026-12-10)

Checked on the Odin 2 (Turnip, Adreno 740) with update 1.4.3 at 30 fps, on the Great Sky Island (Link running in grass, the
screenshot taken through `DM_CTL shot`). The scene is **1600x896** there (the window 1600x900). The passes of that size in one
frame, from `DM_VK_RT_LOG=1600x896` turned on live (`DM_CTL env`, which now reaches the replay on Linux too), frame 2252:

| Passes | Targets (VkFormat) | Draws | What it is (the recomp's names) |
|---|---|---|---|
| 0–22, 24–35 | c0 RGBA8 (37), c1 RGBA8 sRGB (43), c3 RGBA8 (37), **c5 B10G11R11 float (122)**, depth **D32 float (126)**; from pass 24 also c7 R32 float (100) | about 3,000 (the replay splits the pass every 150 draws) | the **G-buffer**, with the **light target** (c5) among its targets and the scene depth |
| 23 | c0 R32 float (100) alone | 1 | a full-screen pass into the R32F target that joins the G-buffer as c7 |
| 36–37 | c0 = the light target, depth **D16 (124)** | 12 | the **lighting**, with its D16 depth (`light_z`) |
| 38–42 | c0 = the light target, the scene depth (39: no depth) | 63 | after the lighting: the transparents, fog and particles; the first of them is the recomp's **effects point** |
| 43 | c0 another B10G11R11 target (serial 5560), the scene depth | 1 | a full-screen pass (to be identified: the copy of the scene) |
| 44 | c0 = the light target, no depth | 1 | a full-screen pass (to be identified) |

So the shape the recomp recognises is there in Peanuts' replay: the same light target format at the scene size, the D32 scene
depth, the D16 lighting depth, the lighting then the effects into the light target. Phase 1's recognition can key on it: the
first pass with a B10G11R11 colour target and the D32 depth at the scene size arms the frame; the first pass into the light
target with the scene depth after a D16 pass is the effects point.

### Phase 1 results (Odin 2, 2026-12-10)

- **The scaling pass.** There is no pass of the window's size (1600x900): the game scales the scene to **1920x1080** and Peanuts
  presents that to the window. The first 1920x1080 pass of a frame is one draw, a full-screen triangle (fragment shader
  `ac58fc18eda5f387`, linear filter) that samples the light target (the same texture as the G-buffer's c5) into a 1920x1080
  B10G11R11 target; the HUD is drawn into that target in the passes after it. That draw is what the upscaler replaces, and the
  HUD stays as the game draws it.
- **The camera block on 1.4.3.** The scene's camera is the vertex stage's **c1**, 0x940 bytes: projection at **0x70**
  (row-major, last row 0 0 -1 0, aspect 16:9, no offset of its own) and view-projection at **0x30**, as in the recomp. Checked
  live: the view-projection's last row equals minus the view's row 2 (0x20). Two such blocks are jittered a frame; the other
  0x940 blocks (shadow, reflection and off-centre cameras) fail the checks and are left alone. (The `c4` of the plan's text is
  the recomp's numbering of the same slot.)
- **The recognition** (`DM_VK_TOTK_UPSCALE=1`, live) finds every stage each gameplay frame: G-buffer about pass 34–38 of the
  frame's passes, lighting 74–79, effects 112–117, scaler 157–164 (pass numbers count the replay's split passes).
- **The jitter** (`DM_VK_TOTK_JITTER`, live, default 1 under `DM_VK_TOTK_UPSCALE`): a Halton (2, 3) phase a frame (16 phases at
  1600 to 1920), applied by an inline uniform update of 0x30..0xaf at the camera block's bind (`vka_rp_ub_defer`); an offset
  already in the block is taken out first. Without an upscaler the picture shimmers by a sub-pixel, seen on the Odin 2;
  0 updates failed.
- Diagnostic: `DM_VK_RT_LOG_CAM=1` (live) adds to each `rt log draw` the vertex stage's uniform slots, with any perspective
  projection found in them.
- Passes 43–44 are still to identify (they sit before the scaler and may matter for phase 2's inputs).

How to repeat: the TotK folder's `game.env` gets `DM_CTL='<folder>/ctl.txt'`; with the game in the world, append to that file
`env DM_VK_RT_LOG_LINES=200000`, `env DM_VK_RT_LOG=1600x896`, then after a second `env DM_VK_RT_LOG=`; the lines are in
`logs/last-run.log` (`rt log pass`, `rt log draw`). `shot <path>` takes a screenshot.

### Phase 2 results (Odin 2, 2026-12-10)

- `DM_VK_TOTK_UPSCALE=1` with `DM_VK_TOTK_MODE` (live): **3 GSR2** (default), 2 FSR 1, 1 the game's own bilinear scaler.
- The game's scaler is an indexed full-screen triangle into the 1920x1080 B10G11R11 target. In its place the replay ends the
  pass, runs `vka_dlss_totk` (vka_dlss.c) into that target and skips the draw; the HUD that follows is drawn over it as before.
- Camera motion: `gsr2/totk_mv.comp` takes each render pixel's depth (GL depth, NVN near = -w: z = 2d - 1) back to last
  frame's clip space through one matrix, last view-projection x this frame's inverse, both without jitter (made on the CPU in
  double from the c1 block of a G-buffer draw, the jitter taken out). Motion in render pixels (last minus this, DLSS's
  convention), the depth reversed for GSR2 (which reads reversed depth). History resets on a missing camera or a skipped frame.
- Jitter handed to GSR2 in render pixels: x = sx * w / 2, y = -sy * h / 2 (`DM_VK_TOTK_YSG`, live, flips the y convention).
- Checked on the Odin 2 at render scale 1.0 (1600x896 to 1920x1080): GSR2 every frame, 0 failures; edges, grass and hair
  resolved where the bilinear scaler stair-steps; no trail seen on the scenery or on Link when turning the camera and running.
- The in-game menu (Start + Select, Game tab, Temporal upscaling) has every switch, all live: the upscaler on or off, GSR2 /
  FSR 1 / the game's bilinear, the render scale (100% to 50%: the menu writes the state page the profile's stub reads at each
  view sizing, loader.c), GSR2's motion clarity and RCAS sharpening.
- Checked at render scales 0.5 to 0.67 on the Odin 2: the game makes its targets at that size (0.67: 1072x600, the viewport
  at 0,0), GSR2 to 1920x1080 every frame, the picture whole and in place; GPU about 22 ms a frame at 0.67 (30 fps).
- Still to check: the GPU cost against the bilinear scaler at the same scale, and FSR 3.1 (mode 4 is not wired for TotK yet).

### FSR 4 on the NPU through Vela (Odin 3, 2026-12-10)

- `DM_VK_TOTK_MODE=5` (the menu's "FSR 4 (Vela, NPU)"): AMD FSR 4.1.1 through an FFX API provider loaded at run time,
  `DM_VK_FSR4_LIB=<path>/amd_fidelityfx_upscaler_vk.so` (Vela's provider, GPL-3.0, not shipped: the user's own Vela install; only
  the API's MIT headers are in the tree, `dm/gfx/vk_android/ffx/`). With `VELA_NPU=1` and Vela's `VK_LAYER_VELA_npu` + `fsr4npud`
  the network runs on the Hexagon NPU; `FSR4_VK_ASSET_ROOT` names the FSR 4.1.1 assets.
- What it took in the replay (vka_dlss.c `f4_*`, vka_dev.c):
  - the device is made through the provider's negotiation (`ffxQuery` VK prepare device: descriptor buffers and the rest of its
    contract); feature structures it does not know (the replay's feedback-loop dynamic state and three others) are taken out for
    the negotiation and put back after it;
  - inputs in SHADER_READ_ONLY_OPTIMAL (COMPUTE_READ) around the dispatch, the depth reversed in R32F, the motion in R16G16F, the
    output into an RGBA16F work image blitted to the game's target; HDR + auto exposure; near / far / fov from the projection;
  - the provider records with the driver's own entry points: `vka_enc_sync()` first, so the encoder thread's queued calls land
    before it and no two threads record into the command buffer at once (without it the GPU hung on the second frame);
  - a frame the provider refuses goes to GSR2; a context it refuses turns FSR 4 off for the run (GSR2).
- Checked on the AYN Odin 3 (armadaOS, Adreno 830, Vela 0.23.1 provider with its NPU layer build 26): render 1072x600 to
  1920x1080, `Vela NPU: on`, HTP about 3.9 ms a frame, 0 fallbacks, 0 timeouts over 2,400 frames, 30 fps with the GPU about
  23 ms a frame. On the GPU alone (`VELA_NPU=0`) it runs too (800x448, GPU about 20 ms a frame).

### Phase 3 progress

- The translator transform (the recomp's patch 0015, `MotionPrevious.cs`) is ported: `host/totk-motion/translator.patch`
  (not applied by default: it changes the translator, so the shader chain version, and every game's library). Peanuts' changes:
  last frame's banks at slot bank + 32 (35..48; 26 and 27 are the host's own banks) and the operand's slot field widened to
  6 bits; `dmsh_xlate` answers a job's `"motion_prev": true` and writes `"motion_prev": {"location", "banks"}` to the res.json.
  Checked on three of TotK's busiest G-buffer vertex shaders: last frame's position at output 15, banks c4 + c7 (camera,
  object place) or c4 + c14..c16.
- Still to do: the variant modules in the library (vk_android_build.py, the library format, the replay's reader), last
  frame's block for each bank at each draw (the game's two alternating copies), and the second draw of moved objects with the
  variant and a motion fragment shader over the camera motion.

## Risks and open questions

- The scene recognition is game-specific and was found by hand in the recomp; it must be checked against Peanuts' replay of the same frames (pass order, formats), which may differ (render passes kept or split differently).
- The camera block's layout (c1: view-projection 0x30, projection 0x70, checked on 1.4.3) and the two-copy rule are per update: 1.4.3 is the one both projects support.
- Peanuts translates shaders at install, so phase 3 changes the build and every TotK install (a pack rebuild), and the pack format gains variants.
- Mobile cost: the object pass draws moving objects twice; the replay thread is the tighter budget on the Odin.
- Mixed licences only in phase 4 (GPL-3.0); phases 1–3 use MIT code from the recomp (keep its notices).

## Sources

- totk-pc-recomp v0.5.2 (`a08476d`): `docs/architecture.md` (DLAA, FSR, chunked replay), `docs/settings.md` (Motion vectors and DLSS), `runtime/vk_dlaa.c`, `runtime/vk_mvprev.c`, `tools/xlate/patches/0015-motion-previous-position.patch`.
- Vela (`5de1650`): `npu-layer/README.md`, `npu-layer/vela_npu_ext.h`, `provider/README.md`, `LICENSING.md`.
- Peanuts: `dm/gfx/vk_android/vka_exec.c` (`dlss_eval`, the replay loop), `vka_dlss.c`, `vka_draw.c` (`OP_BIND_UBO`), `dm/gfx/tools/dmsh_xlate/Program.cs`, `dm/games/0100F2C0115B6000/README.md`.
