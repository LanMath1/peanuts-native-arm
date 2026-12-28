# Linux port: reference notes

Problems found while bringing the builder and the host to ARM Linux handhelds (AYN Odin 2 / Pocknix, AYN Odin 3 / ArmadaOS),
what caused them and how they were fixed. Newest first.

## A game's folder taken to another console closed at its first frame (0.2.8)

- **Symptom:** `CRASH sig=11 addr=0 pc=0` right after the first present, with `[RED] vk: no libvulkan.so` before it (games installed on Pocknix, run on ArmadaOS).
- **Cause:** the host opened `libvulkan.so`, which ArmadaOS does not have (only `libvulkan.so.1`). A game installed there gets a copy in its `lib/`; one brought from elsewhere has none.
- **Fix:** on Linux the host opens `libvulkan.so.1` first (`vka_dev.c`, `vka_readiness.c`).

## PlayStation buttons were empty boxes in the builder (0.2.8)

- **Cause:** the app's font (Lexend) has no ✕ ○ □ △.
- **Fix:** `ui.c` `ps_shape` draws them. `NXB_PAD=ps` shows them with no controller there.

## 60 fps did not really reach the FPSLocker games (0.1.6)

- **Symptom:** Kirby and the Forgotten Land at 60 crashed on a job worker after some minutes; at 30, its own rate, it did not.
- **Cause:** the frame rate of the games with reviewed FPSLocker rows (`fpslocker` / `fps_memory`, `fpslocker_plan` / `fps_plan`, `fps_plan_120` in `game.tsv`) is set by the Android launcher: it passes the rows (`DM_FPSLOCKER`, `DM_FPSLOCKER_PLAN`, `DM_FPSLOCKER_INTERVAL`) and a frame limit (`DM_FPS_LIMIT`), and the host's limiter waits only on Android. On Linux only `DM_FPS_TARGET` reached the host: the game's interval changed without the memory writes that keep its logic in step.
- **Fix:** `plat_linux.c` (`fps_env`) makes the launcher's environment from the pack's rows and the player's choice (unset: the profile's default, Game owned for `fps_owned_default`; 0: Game owned; a rate: that cap through the rows), and starts Game owned when the plan names no build of this main, as Android does. `hle_fpslock.c` lets the frame limit and Hold 60 work on Linux too. Games without these rows keep the frame step (`DM_FPS_TARGET`) as before.

## The builder crashed every time Steam closed it (0.1.5)

- **Symptom:** a core dump of `nxb` at every exit from Game Mode; the stack is `_XIOErrorFunction` → `gameoverlayrenderer.so` → address 0.
- **Cause:** when Steam stops the app, gamescope drops its X connection. Xlib calls its I/O error handler, which Steam's overlay (preloaded) hooks; the hook called a null pointer.
- **Fix:** `nxb` installs its own `XSetIOErrorHandler` (and `XSetIOErrorExitHandler` on libX11 1.7+) that ends the process at once (`x11_init`).

## Movies crashed the game when it was started from Steam (0.1.5)

- **Symptom:** `CRASH sig=11 pc=av_buffer_unref+0x14 lr=av_frame_unref+0x84` on the first frame of a movie (Super Mario Odyssey on the Odin 3); the log reports a libavcodec build the system does not have (62.28.102 against the system's 62.28.103).
- **Cause:** a non-Steam shortcut inherits `LD_LIBRARY_PATH` with Steam's runtime folders (`steamrtarm64`), which carry their own FFmpeg. The host opened that one by name, and looked up libavutil's functions by name too, so the frame functions could come from a different build than the decoder.
- **Fix:** `run.sh` (launcher 6) drops the inherited `LD_LIBRARY_PATH` and keeps only the game folder's `lib/`. `movie_avc_linux.c` tries the versioned names first and resolves libavutil's functions through the libavcodec handle, so both always come from the same build.
- **Check:** a standalone harness of `movie_avc_linux.c` decodes a 90-frame 480x272 H.264 stream with the system FFmpeg 8 (`units 90 pictures 90`).

## Every build failed on a fresh install: "the importer build failed" (0.1.4)

- **Symptom:** the importer's CMake test compile fails; `peanuts-port/bin/gcc: line 2: /var/home/armada/Workspace/peanuts-port/toolchain/zig-aarch64-linux-0.17.1/zig: No such file or directory`.
- **Cause:** the compiler wrappers in the tools package carried the absolute path of the machine the toolchain was first set up on. The console that made the package still had a built importer, so it never noticed.
- **Fix:** `make_appimage.sh` writes the wrappers as `setup_tools.sh` does (zig found next to them, `-target aarch64-linux-gnu`) and refuses to package an absolute path; `nxb` rewrites old wrappers at start (`tools_heal`) and drops the importer they built.

## Values with an apostrophe broke game.env (0.1.5)

- **Cause:** the builder and the in-game menu wrote `KEY='value'` without escaping; a value with `'` (a path under "Link's Awakening") made the file a shell syntax error, and `run.sh` stopped before the game.
- **Fix:** both write `'` as `'\''` and read it back (`kv_unquote`, `env_unquote`).

## Input lagged and the menu stalled

- **Cause:** the controller rescan opened every `/dev/input/event*` node once a second, 24 to 55 ms each on these consoles, on the input thread.
- **Fix:** `input_linux.c` keeps what each node was (by device number and change time) and opens only new or changed nodes.

## No "preparing shaders" screen and no profile options on Linux

- **Cause:** the Android app passes `DM_PROFILE_PAIRS`, the aspect plan and the profile's option patches; the Linux host never set them.
- **Fix:** `plat_linux.c` (`profile_env`) sets `DM_PROFILE_PAIRS` from `<pack>/kit/pairs.bin`, `DM_PACK_DIR`, `DM_ASPECT_PLAN` and `DM_OPTION_PATCHES` from the pack's `game.tsv`.

## A Steam shortcut only showed after a restart of Steam

- **Cause:** the app wrote `shortcuts.vdf`, which Steam reads when it starts.
- **Fix:** `builder/steam_live.c` asks the running Steam through its browser's debugging port (127.0.0.1:8080, which Pocknix and ArmadaOS open at every start): `SteamClient.Apps.AddShortcut`, `SetCustomArtworkForApp`, `RemoveShortcut` in the page `SharedJSContext`. Steam gives the id and writes the file itself, about 0.1 s later. Steam closed, another user's, or without the port: the file, as before.

## The app could close by itself when it lost the keyboard focus

- **Symptom:** `X Error of failed request: BadWindow, X_SetInputFocus`, 2.5 s after a game ended without the focus coming back to the app.
- **Cause:** the window's number was read before `SDL_CreateRenderer`, which makes the window again with another number. Giving the focus back asked for a window that was gone, and Xlib's default error handler ends the program.
- **Fix:** `builder/nxb.c` reads the number after the renderer and again at each use, and a refused request only goes to the log.

## Copies of a save left the console's save out

- **Symptom:** a copy brought back in Mario Kart 8 Deluxe held `save/` only; `save_device/` stayed as it was.
- **Fix:** the copies, the restore and the import take both folders (`save_dev`, `SAVE_SWAP` in `builder/ui.c`). An older copy without it leaves `save_device/` alone.

## The gyro's sensitivity did nothing with a controller

- **Cause:** `DM_MOTION_SENS` scales the phone's own sensors (`hle_hid.c`, source 1); a controller's motion device comes in through `dm_motion_set_hid`, already in rad/s.
- **Fix:** `input_linux.c` scales the rotation (`input_motion_sens`), at the start and live from the in-game menu.

## The games' kits (`.pnk`)

- `host/pn_kits.py` does what the Android app's `PnkFeedClient`, `PnkTrust` and `PnkStore.placeForPack` do; `builder/kits.c` runs it in the background (`sync <title IDs>`) for the games in the folder that no profile builds. The format: `peanuts-docs/development/pnk-kits.md` of Peanuts Native.
- **Trust:** the project's root key (in the script) signs `delegations.toml`, which names the release keys and their dates; those sign the list (`feed.json.sig`, over its bytes) and each `kit.toml` (or the kit brings its own certificate); `kit.toml` has the SHA-256 of each part. An older list than the one here is refused, and so is a kit with a program in it. Ed25519 is in the script: the tools' Python has no module for it.
- **Placing:** a kit's `profile/*.tsv`, shader tables and seeds go over `peanuts-native/games/<title ID>/`, where the packer, the host's profile generator, `game_status.py` and the builder already look. The tools' own folder stays beside it (`<title ID>.pnk-base`), `<title ID>.pnk` names the kit placed. New tools replace the whole tree, so the marker goes with it and the next start places the kits again from `<root>/kits/in`.
- **A game the tools have too:** its kit is used only when it is newer than the one in `kits/games/<title ID>.tsv` and builds a version the tools do not; an update of the app that brings the game removes the kit.
- **Ahead of the base:** `OWN_FEATURES` in the script names what a kit may ask for that this port's host already does. Now `movies.eos-last-time`: `md_eos_pts` in `engine/host/hle_movie.c`, the end-of-stream output without a picture keeps the last picture's time (Spyro Reignited Trilogy's title screen). It goes when the base brings its own.
- **Unreal games** (`/ue_shaders/` rows in the profile's `shader_map.tsv`; many of the kits): their shader archives are decoded by the base's own split (`DM_UE_DECODE`, `_nxaes`), which `peanuts_build.py` offers only to a game with a `pc_build.tsv`. `PN_OOZ_ANY=1` offers it to every game: the pack is made only when the shaders found are exactly the profile's.
- **When the base moves:** `pn_kits.py check-abi` compares the features, epochs, table names and root key in the script with the source's (needs the full checkout: `crates/` and `app/src/main/assets` are not in the package).

## A system update took the tools' Python away (ArmadaOS, Python 3.15)

- **Symptom:** nothing installs: `nxb: .../peanuts-port/env/bin/python cannot import capstone / lz4 (tools env missing)`; installed games still run. Seen on the Odin 3 with a fresh package and with the one before it.
- **Cause:** `peanuts-port/env` was a venv over `/usr/bin/python3`, its modules in `lib/python3.14`. ArmadaOS went to Python 3.15 in an update; the venv then looks in `lib/python3.15`, and the compiled modules (`lz4`, `zbic`, `_nxyaz0`, `_nxaes`) are 3.14's.
- **Fix:** the package carries its own Python (`appimage/make_python.sh`, conda-forge's 3.14 with its libraries beside it, the CA certificates and the wheels). It needs only the console's glibc. `make_appimage.sh` refuses an env without the `own-python` mark.
- **With it:** installing over the old tools removes `peanuts-port/env` first (the venv's `pyvenv.cfg`, left there, sent the new Python to `/usr`), and the app looks for its paths again after an installation (on a console's first start it kept the system's Python until it was opened again).
- **`patch` is not on ArmadaOS:** `third_party/ooz/build.sh` needs it, so no Unreal game nor Bayonetta 3 could be installed there. The Oodle worker (`.build/ooz/unoodle`) is built with the package.
- **`baseline 3: outside the epochs 0 to 0`** with a kit: `games/game.py` reads `peanuts-docs/reference/env_*.tsv`, which the package left out. They go in now; with them the 518 profiles of the app and of the kits it takes are made from a tree like the package's.

## A game's inventory screen at 16 fps, the CPU busy in our own code

- **Symptom:** Minecraft Dungeons: 30 fps in the level, 16 in the inventory; one thread at 58 ms of CPU a frame. The log: `placed memory: 5888 placements: ... protections read 82148 ms`.
- **Cause:** a game that makes and frees texture memory every frame (six 1.7 MB textures here) has each range placed anew, and each placement read the protections from the whole text of `/proc/self/maps` (7,692 lines, 14 ms). The base keeps a snapshot because Android refuses the kernel's `PROCMAP_QUERY` call to apps; a range mapped anew always finds it stale.
- **Fix:** on Linux `prot_runs` asks the kernel for the addresses of the range alone (`PROCMAP_QUERY`, Linux 6.11): 0.013 ms. The first 16 answers of a run are compared with the text; a difference, or a kernel without the call, goes back to the snapshot. `DM_VK_MAPS=1,query=0` turns it off.
- **The 30 fps** were ours too: a profile with `fps_modes` and no `fps_target` was started in the game's own mode; the Android app starts it in the mode of the profile's `fps_limit`. `fps_env` (`plat_linux.c`) does the same now.

## Touches never reached the game, and not always the menu

- **Symptom:** no game answered the touchscreen; the in-game menu did or did not, by the console and the day.
- **Cause:** the host heard only core button events, and gave them to the menu alone. gamescope delivers touches in one of two ways (the root window's `STEAM_TOUCH_CLICK_MODE`: 1 a click, 4 the touch itself), and its Xwayland runs with `-noTouchPointerEmulation`: in mode 4 a client that does not ask for XInput 2 touches gets nothing.
- **Fix:** `front_x11.c` asks for `XI_TouchBegin/Update/End` (libXi, opened at run time) besides the button; each finger belongs to the menu or to the game from its first contact to its last. The game's go through `dm_touch_set`, in the coordinates of its picture (`nxhost_picture_rect`, `vka_present.c`: a touch on the bars is nobody's). The preparing screen and the text box answer a tap too. The app needed nothing: SDL makes mouse events of touches.
- **A game reads touches in handheld mode only** (`dm_opmode() == 0`, the menu's 720p), as on the console.
- **Testing without a finger:** a small Wayland compositor with a `wl_touch` and a rootful `Xwayland -noTouchPointerEmulation` on it (it needs `zwp_linux_dmabuf_v1` version 4 for the GPU); XTEST clicks for mode 1. A server that does emulate the pointer was tried too: one tap is still one.

## One game without a profile left every other one unchecked

- **Symptom:** `nxb: game_status.py failed`, and no game's host updated on its own. Seen when a game built with a kit is there and the kit is not.
- **Cause:** `game.load` ends the script (`SystemExit`), which `except Exception` does not take. Fixed in `game_status.py`: that game is `noprofile` and the others are checked.

## Open, upstream (not in this repository's code)

These crash in code shared with the Android host. Drafts for an upstream report:

- **Kirby and the Forgotten Land, Odin 2:** `CRASH sig=11 addr=0x1000200006194 pc=main+0x72db3c` on a job worker (thread `0x100f`) after about 7 minutes of play (60 fps target, running near 30); the loaded pointer `0x0501000200006188` looks like two 32-bit fields. Backtrace `main+0x68add4 main+0x6d9e80 main+0x78a5b8 main+0x78a1d0 main+0x78a7c4 main+0x808a64`, the same job frames (`main+0x6d9e80 main+0x78a5b8`) as the open "crash after Continue with the silent sink" in the profile's README. Audio was the real ALSA output.
- **Tears of the Kingdom 1.4.3, Odin 2:** `CRASH sig=11` in `fence_syncs` (`vka_worker.c:375`) from `mtl_sub_commit` ← `nvnQueueSubmitCommands`, after 8:38 of play at 30 fps: an `OP_CALL` in a submitted list points to `0x4168b04598`, which is not mapped. Same family as issue #61 (list memory overwritten or freed while a list still calls into it).
  A later run on the same console stopped at 35 s with a GPU hang (`vkWaitSemaphores -4`, the device lost) in submission 908 (3372 draws). If both come from list memory that was reused while still referenced, the GPU would execute stale commands. Being tested with `DM_VK_WORKER=0` (submissions replayed inline).
