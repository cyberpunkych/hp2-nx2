# Porting Harry Potter 2 (Flipendo / SurrealEngine) to Nintendo Switch 2

Russian version: [PORTING.ru.md](PORTING.ru.md)

Standalone note for the repository `cyberpunkych/hp2-nx2`. It repeats the shared process, so you need no other file. Written on 2026-12-30 from the project notes and the public repository.

This is a handoff for an agent that will port a similar game: a PC game from the Unreal Engine 1 era that runs on an open-source engine replacement. It covers *Harry Potter and the Chamber of Secrets* (PC, 2002) on Switch 2.

The engine and platform code were first brought up with the first game in the same series, which uses the same engine. This file repeats everything you need from that work.

Evidence labels used in this file:

- **Measured / hardware**: a number or result recorded from a console run.
- **Host**: seen only on a PC build or by static inspection. Not proof for the console.
- **Source**: read from the published source tree on 2026-12-30.
- **Release text**: stated in a GitHub release or README.
- **Not measured / not verified**: nobody recorded a result. Treat it as an open question, not as a pass.

## 1. Status in one page

| Item | Value |
| --- | --- |
| Repository | [cyberpunkych/hp2-nx2](https://github.com/cyberpunkych/hp2-nx2) |
| Upstream | [Flipendo](https://github.com/kroplabeskidu/flipendo) `v1.11` (`3c73840f`), on [SurrealEngine](https://github.com/dpjudas/SurrealEngine) pinned at `e679ce6f9f914eef3209b484971aa56bceb4d54b` |
| Release described here | `v1.0.3` (2026-12-30), the commit tagged `v1.0.3` |
| NRO | `Flipendo-HP2-Switch2.nro`, 26464080 bytes, SHA-256 `2476ac0840d9d4ff02ccae2a30c0ef497c321d42b02be825232a70cbc64213d9` |
| Renderer | Vulkan through OunceVK |
| Works on hardware (owner's report) | "Works well": copyright card, menu, gameplay |
| Fixed in `v1.0.3` | The castle and grounds forgot opened chests and played scenes, because their state files were saved empty. See section 9. |
| Not measured | FPS, P99, long frames, load times over a session |

## 2. The process in order

1. Build the engine for Linux and pass its tests.
2. Launch the game on the desktop with the user's own files. Reach a level **before** touching the console.
3. Start from the working Switch 2 platform layer of the first game, not from upstream.
4. Give the port its own runtime folder, NRO name, icon and splash, so both games can sit on one card.
5. Route the HP2 front end (New Game, Load Game, Options, slots) through the console window and pad.
6. Fix the first black or solid-colour screen, then menu, level, sound, save.
7. Check level transitions in both directions, then save, exit, start, load.
8. Turn logs and the FPS counter off, clean the tree, publish.

## 3. Switch 2 environment: toolchain, launch, GPU facts

### Toolchain

| Item | Value |
| --- | --- |
| Docker image | `ounce-devkit:latest`. The user supplies it. It is not on GitHub and must not be published. |
| Build the image | `docker build --network=host -t ounce-devkit <path to vendor/ounce-devkit>` |
| Contents | devkitA64 (GCC 16.2.0), libounce (the Switch 2 libnx-style library), OunceVK (Vulkan driver based on Mesa NVK), libkaihen. It also holds Switch 1 libnx and libdeko3d. |
| Environment | `source /opt/devkitpro/switch2vars.sh` |
| CMake toolchain | `/opt/devkitpro/libounce/cmake/Switch2.cmake` |
| Compiler flags | `-mcpu=cortex-a78c+crypto -mtp=soft -D__SWITCH__ -D__SWITCH2__` |
| Vulkan library | `libvulkan.a` is a linker script: `INPUT(-louncevk -lstdc++ -lm)` |
| Surface creation | `vkCreateViSurfaceNN` on the default `NWindow` |

Traps that apply to any project:

- `__SWITCH__` is defined on Switch 2 as well. Code guarded only by `__SWITCH__` compiles for both consoles. Where they differ, test `__SWITCH2__`.
- The image contains deko3d for Switch 1. Linking it for Switch 2 can succeed at symbol level and still give no renderer. Use Vulkan through OunceVK.
- OunceVK is linked statically. `dlopen("libvulkan.so.1")` cannot work: a statically linked program that calls `dlopen` does not link with libounce. Get entry points from the linked `vkGetInstanceProcAddr`.
- Switch 2 portlibs in this image have no zlib. Vendor it or build it.
- Run the container with `--user "$(id -u):$(id -g)"` and mount the source at the same path, or generated files end up owned by root.
- Never run an AArch64 helper on the build host. If CMake builds a code generator or a packer, build a separate host copy.
- Do not run `pacman -Syu` or `docker prune` against the shared image. One bad update breaks every port that uses it.

### Launching homebrew

1. Start kaiHEN on the console. It must be started again after every reboot.
2. Hold **R** while starting a **native Switch 2 title**. hbmenu opens with full application memory.
3. Start the NRO from hbmenu.
4. Do not use Album or applet mode. The memory limit is too small for a game.
5. If the NRO exits on **+**, ignore a **+** that was already held at launch.

### GPU facts recorded on a real Switch 2 (2026-12-22)

| Item | Value |
| --- | --- |
| Device name | `Switch 2 GPU (NVK model 0x808)` |
| Vulkan API / driver | 1.4.0 / 26.2.2 |
| Device extensions | 137 |
| Swapchain in the probe | 1280x720, format 37 `R8G8B8A8_UNORM`, 3 images |
| `VK_FORMAT_B8G8R8A8_UNORM` (44) as swapchain format | Not supported. Request format 37. |
| Working depth format | D32 |
| BC1, BC2, BC3 | Upload, sampling and rendering passed |
| BC4 | Partly reported |
| BC5, BC6H, BC7 | Not reported. Test them before relying on them. |
| Descriptor indexing | Runtime arrays, partially bound, update-after-bind, variable count and non-uniform indexing all passed with GPU readback |
| Clip space | Vulkan Y points down. A deko3d or OpenGL renderer needs a negative-height viewport or an equivalent flip. |

## 4. Bring-up ladder: prove each layer before the game

Do not start with the game. Each step below removes one class of unknowns. The samples are small private projects that were built beside the ports; they are not in this repository, but each takes little code to recreate.

| Step | What it proves | Recorded result |
| --- | --- | --- |
| 1. Console hello (libounce text) | Toolchain, NRO packing | Built, 340024 bytes. Runtime was never tested. |
| 2. SDL2 hello | SDL2 video and pad, exit to hbmenu | Booted on hardware |
| 3. Vulkan hello (textured cube, depth, uniform buffer, swapchain) | OunceVK, VI surface, shaders, present | Confirmed on hardware 2026-12-22, 9633848 bytes |
| 4. Capability probe | Formats, features, limits | Ran on hardware. Its bindless test failed. |
| 5. Bindless diagnostic (one descriptor feature per row, GPU readback) | Which descriptor feature really fails | Every row passed on hardware |
| 6. Game: compile, link, NRO structure check | Host-side completeness | See the game sections |
| 7. Game: window and one clear colour on screen | Present path inside the engine | See the game sections |
| 8. Game: menu, then level, then sound, then save | Real function | See the game sections |

**The lesson of steps 4 and 5.** The probe reported that bindless sampling failed. The driver was fine. The probe had two bugs: its descriptor pool lacked `VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT`, and its expected colour was wrong. Audit your own test before you blame the driver or write a fallback. No fallback renderer was needed.

### NRO structure check, every build

- `HOMEBREW` at offset 0x08 and `NRO0` at offset 0x10.
- `ASET` block present, so title and icon show in hbmenu.
- The ELF is AArch64.
- Record size in bytes and SHA-256. Everything after this refers to a build by its hash.

## 5. Building this port

```bash
git clone --recursive https://github.com/cyberpunkych/hp2-nx2.git
cd hp2-nx2
bash tools/switch2/build-switch2.sh        # -> dist/switch2/Flipendo-HP2-Switch2.nro
```

Environment variables: `OUNCE_DEVKIT_IMAGE` (default `ounce-devkit:latest`), `SWITCH2_BUILD` (build folder), `FLIPENDO_SWITCH2_DIAG` (default `ON`; the published NROs were built with it on). The script applies the engine patches, cross-compiles, packs `SurrealEngine.pk3`, and packages the NRO.

Desktop reference build and tests:

```bash
bash tools/apply_patches.sh
cmake -S src/engine -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-linux --target SurrealEngine FlipendoTests
build-linux/FlipendoTests        # v1.0.3: 54 tests, 0 failed
python3 tools/check_repo.py
```

### Where changes go

`src/engine/` is a pinned submodule and stays clean. Every engine change is a patch file in `src/surreal-patches/`; `routes.txt` decides which patch owns which file.

| Patch | Holds |
| --- | --- |
| `0001` game detection | Accepts the game folder even with an unknown executable checksum |
| `0002` launcher flags | Settings, autolaunch, `ShowFpsCounter`, `EnableLogging` |
| `0003` cursor focus | Mouse capture |
| `0004` switch2 platform | VI window, pad, touch, splash, startup log |
| `0005` switch2 volk | Static OunceVK loader |
| `0010` engine fixes | Generic engine bugs, OpenAL-to-`audout` output, save writer |
| `0100`-`0140` | KnowWonder core, physics, actors, rendering, audio |
| `0200` hp2 | Harry Potter 2 additions |

Game code lives in `src/knowwonder/`, `src/hp1/` and `src/hp2/`.

### Build failures and fixes

| Failure | Fix |
| --- | --- |
| fontconfig, X11, gio, `sys/un.h` not found | A Switch 2 branch in CMake without these; fonts from romfs |
| `zipdir: not found` while packing resources | CMake built the packer for AArch64. Build a host copy and call it by full path. |
| volk links but the driver is never pulled in | OunceVK exports the same `vk*` names that volk uses for its pointers. Rename volk's pointers to `volk_pfn_vk*` and start from the static `vkGetInstanceProcAddr`. |
| `SurrealEngine.pk3` hash differs on every build | It stores pack times. Compare names and contents, not the hash. |
| Folder button does nothing | The console has no folder dialog. Paths come from `Settings.json`. |

### SD card layout and settings

```text
sdmc:/switch/Flipendo-HP2-Switch2.nro
sdmc:/switch/flipendo2/SurrealEngine/Settings.json
sdmc:/switch/flipendo2/games/HP2/      System, Maps, Textures, Sounds, Music (your PC copy)
sdmc:/switch/flipendo2/games/HP2/Save/ slots Slot1-Slot6
```

`Settings.json`: `Games.SearchList` holds full paths to game folders; the engine does not search below them. If the file is missing, the NRO creates it with the path above. `ShowFpsCounter` and `EnableLogging` default to `false`. With logging on, the NRO writes `startup.log` and `SE-Log-LastRun.txt`.

The executable must be `System/Game.exe`. Any checksum is accepted, but no other name: the detection patch checks only `Game.exe`. READMEs up to `v1.0.2` also named `HP2.exe`; that was wrong.

## 6. What broke during engine bring-up

These problems were met on the first game of the series and fixed in the engine patches that this repository also contains. If you start from this code, you should not meet them again. If you start from upstream Flipendo, expect all of them. The numbers and build hashes come from the first game. The short commit ids in this section are from its history: `74b7c03` is public in [hp1-nx2](https://github.com/cyberpunkych/hp1-nx2), the others are private.

### Screen and startup

| Symptom | Cause | Fix |
| --- | --- | --- |
| Launcher black | The bitmap present function threw the pixels away | Draw the bitmap to the framebuffer; later through Vulkan |
| "No known game found" | Executable SHA-1 not in the database | Accept a matching executable name with any checksum |
| Game folder not found | `SearchList` empty and no folder dialog | Default path; create the settings file |
| Teal screen, A does nothing (`v1.11.3`) | The splash waited in every window, and its frame size was 0x0 | Wait only in the game launch window; start on A (`74b7c03`) |
| FPS counter setting returns to off | A UTF-8 BOM broke JSON parsing | Strip the BOM; do not rewrite a file that failed to load |

The engine **requires bindless textures** and stops if three descriptor-indexing features are missing. The console supports them (see the GPU table). The array has 16536 slots. A four-sampler fallback was studied and not needed.

### First click crashed

Clicking a menu item killed the process with no message. About nine diagnostic builds narrowed it: pad button, key event, console event, script function, `Actor.PlaySound`, and finally `USound::CheckSoundSamples`. The diagnostic build had no audio device, and the sample loader called `GetDevice()->AddSound` on null. **Lesson:** a diagnostic build that turns a subsystem off must have every call to it guarded. A null `dxRootWindow` in this log was normal, not the bug.

### Sound

The bundled OpenAL has no Switch back end. The engine opens a **loopback device**, renders blocks of 1024 frames, and sends them to `audout` with four buffers from one thread. That thread is joined at exit.

### Controls

- The left stick first moved the character and the mouse together. Give each stick one job: left moves, right looks.
- Wand aiming was tied to frames, so it sped up with FPS. Timed movement at 180 counts per second fixed it. The menu cursor uses 220 pixels per second, scaled by mouse sensitivity.
- Changing camera feel for one mode changed it everywhere. The owner disliked it, so the old camera was restored outside spell learning.
- That change broke touch dragging, which had to be restored. **After any input change, test pad, touch, menu, camera and aiming together.**

| Control | Key sent |
| --- | --- |
| A | Enter |
| B, Plus | Escape |
| X | Space |
| Y, Minus | Tab |
| L (hold) | Shift: game runs 2.5 times as fast |
| R | Ctrl (jump) |
| ZL | Alt |
| ZR, touch | Left mouse button |

### The 250 ms freeze on every spell

Every release of ZR froze the picture. The first explanations were plausible and only partly right: first-use sound decode, a cache flush after preloading, dynamic lights, particles. They caused some of the first-cast cost. A video then showed the **same freeze on a menu click with no spell**. The cause was the diagnostic code: 26 to 96 log lines, each flushed to the SD card, on every ZR release. After those lines were turned off (`0106090`), the owner confirmed the freeze was gone.

**Lesson:** look for the smallest action that still shows the problem, and suspect your own logging first.

### A fix that broke the picture

To cut the cost of particles, their live count was capped at 12. The spell-training figure is drawn by particles that must stay alive along a path, so it became a short trail. The fix exempts systems with a `Pattern` (`f3e5f42`). It was then lost when another branch was merged and had to be restored (`6ecc96c`). **Lesson:** after each performance cap, check the effects that rely on the thing you capped, and keep a list of fixes that every branch must contain.

### Saves

1. The second save into a slot failed: `rename` does not replace a file. The old file is now removed first.
2. Then the game hung while saving, with a 0-byte `SaveN.tmp`. Log lines pointed at different places in each capture, so they misled.
3. A bisect decided it. Build `d8bf23bc` saved (confirmed by the owner). Build `ace956b6` hung. The difference was a new writer that kept the whole package in memory and wrote it at the end.
4. The old writer, which writes each step through to the file, was restored (`3c944c4`).

The exact blocking call was never found. The notes do not contain an explicit hardware confirmation for the first build with the restored writer; later releases include it.

## 7. Diagnosing silent deaths, hangs and black screens

There is no crash report you can rely on. A process that breaks a kernel policy disappears and returns to hbmenu with nothing written. What worked:

1. **Flushed breadcrumbs.** Write `BEGIN x` before and `OK x` after each startup stage, and flush every line. Start them before the logging library exists. The last line gives the stage, not always the exact call.
2. **Narrow by halves.** Add breadcrumbs only inside the last open stage. Several rounds are normal.
3. **A missing line is not proof of the stall point.** In one save hang the last line moved between captures while the cause stayed in the same place. Confirm with a bisect between a good and a bad build.
4. **Match the log to the build.** Print a build id in the log. Without one, check that the log contains a string that only the new build prints. Time was lost more than once by reading logs from an older NRO.
5. **For a black screen, split the chain.** Present a constant colour. Then read back the image being scanned out. Then read back the render target after each draw. Force one thing at a time: constant pixel shader, copy blend, solid geometry. If the constant colour appears, presentation works and the fault is upstream.
6. **A menu drawn with a CPU framebuffer proves nothing about Vulkan.**
7. **Turn diagnostics off by default.** Every flushed line costs an SD write. Per-line flushing caused a major false performance problem in two different ports of this project.

### Platform rules that cost days

- **Privileged system calls kill the process.** The game policy does not allow `svcMapProcessCodeMemory` (0x77) and its neighbours 0x73-0x78, or 0x4B, 0x4C, 0x50, 0x51. There is no error code: the call never returns. `svcMapPhysicalMemory` (0x2C) returned 0xFA01.
- **`std::thread::detach` throws.** `pthread_detach` returns 88 (ENOSYS), so libstdc++ throws `std::system_error`; the message can be just `error`. Keep every thread joinable and join it at exit.
- **`rename` does not replace an existing file.** It fails with "File exists". Remove or move the old file first.
- **`std::filesystem::copy_file` can leave an empty file.** Found on the original Switch. Empty files of the same kind were also found in Harry Potter 2 saves on a Switch 2. libstdc++ truncates the target, then calls `fchmod`, which the SD driver refuses, and returns before copying. Write your own read/write copy, check the size, then swap files.
- **`memalign` for a multi-gigabyte block can return null** even when memory exists, because the heap starts small. Raise the heap with `svcSetHeapSize` before the first allocation.
- **Settings files edited on a PC may start with a UTF-8 BOM.** Strip it before parsing, or every option silently returns to default.
- **Blocking USB reads can hang exit.** Use asynchronous transfers with a short wait (50 ms worked).
- **Libraries linked twice.** If a vendored library and a system one share names (FFmpeg did), headers of one version can meet code of the other. Fields shift and data looks corrupt. Put the vendored include path first and print the library version at run time.

### Measuring frame time without fooling yourself

- Use the same save, the same route and the same duration. A different place in the level is a different test.
- Report average FPS, P99, the count over 33.3 ms and 50 ms, and the longest frame. Average alone hides stutter.
- Keep records in memory and write them after the run. A logger that did work inside the frame once cost about 10 ms per frame and halved the result.
- Host milliseconds are not console milliseconds. Use the PC only for correctness and for relative counts.
- Change one thing at a time and keep the previous NRO. Revert changes that measure no gain.

## 8. Copying builds and collecting logs

- Copy with `gio copy -T <file> "mtp://…/SD Card/switch/<name>.nro"`. A plain `cp` into the MTP mount failed with "Operation not supported" and can remove the old file.
- **Always read the file back and compare SHA-256.** A finished copy is not proof.
- Keep every NRO that ran on hardware in a folder named by its hash. You will need it for a bisect.
- If two consoles or cards are connected, identify the right one by a marker folder before writing.
- Back up the save folder and hash it before and after a test. Use a separate test save where the port supports it.
- USB identities seen on this project: stock `057e:2060`; homebrew MTP `057e:201d` or `057e:2000`; NX2 Capture `057e:4e58`; control plugin `057e:4e59`. Only one USB client can own the port at a time, so close MTP before capture and the reverse.
- MTP hides `sdmc:/kaihen/` and the `Nintendo/` folder. Nothing is wrong if you cannot see them.
- On Linux, USB access without root needs a udev rule for the device id.

Optional capture tool: [NX2 Capture](https://github.com/cyberpunkych/NX2Capture) links into the NRO and streams its own frames and log to a PC (`nx2cap stream -o clip.avi --log nx2cap.log`). It sees only the NRO, not HOME or hbmenu. The stream is limited to 30 FPS, so a clip's file rate is not the game's frame rate; read the on-screen counter instead. Automatic screenshots on slow frames caused their own FPS collapse and were turned off. **Remove the capture code before a public release.**

## 9. Work specific to Harry Potter 2

### Desktop first

The Linux build ran the user's own install and reached the first level after New Game: Privet Drive with its intro scene. Detected version: 433; SHA-1 of that `Game.exe`: `28b0e54af165c1ad170d5132e4ac7ca986d06484`. Harmless messages in that log: missing `save` folder, missing level cache on the first new game, cutscene warnings. This step proved the game data and the engine before any console problem could hide them.

### Differences from the first game

- The original front end lived in `Game.exe` as Windows dialogs. Flipendo reimplements it in `src/hp2/HP2FrontEnd.cpp`. On the console it must work with the pad and touch before the engine starts.
- There are six slots, `Save/Slot1` to `Slot6`. Each has the save and one state file per visited level (`*_pa.usa`).
- Separate runtime folder `flipendo2`, so settings and saves never mix with the first game.
- Script and sound extensions are in `0200-hp2.patch`.

A solid-colour screen on an early build was fixed in the NRO with hash `95bf558d…`. After it the owner reported that the game works well. The notes do not describe the cause in detail.

### Fixed in v1.0.3: hub levels forgot what you did

**What happens.** The castle and grounds are visited again and again. Their state is kept in `*_pa.usa` files copied between the slot folder and a cache folder. Those copies came out **empty**, so opened chests and finished scenes came back after leaving a level or loading a save.

**Cause (found on the original Switch).** `std::filesystem::copy_file` truncates the target, calls `fchmod`, gets an error from the SD driver, and returns before copying. The damage was also seen on a Switch 2: in saves made before the fix, all 14 `*_pa.usa` files of one slot and the `Save0.bmp` pictures of two slots were 0 bytes. Which build wrote them is not recorded.

**State here.** `v1.0.0` to `v1.0.2` have the bug; `v1.0.3` has the fix. The save code is the same, file for file, as in the original Switch port. In test saves made with the `v1.0.3` NRO on a Switch 2 the hub files were 1.3-2.8 MB and `Save0.bmp` was 11878 bytes. The release text of the original Switch port says this save code was tested on a Switch 2: a chest and a scene were kept after leaving, returning and restarting.

**Where the fix is:** new files `src/knowwonder/KWSafeFile.h/.cpp`, `src/hp2/HP2HubFiles.h/.cpp` and `src/tests/TestHubFiles.cpp`, and the calls to them in `src/hp2/HP2Persist.cpp` and `src/knowwonder/KWSave.cpp`. The method: write `<name>-new.<ext>`, check its size, move the old file to `<name>-old.<ext>`, move the new one into place, and recover leftovers at startup. If a save fails, the slot keeps the level state of its last good save. State that was already lost cannot be restored.

### Other fixes that exist only in sibling ports

| Item | State here |
| --- | --- |
| Voice clips lose their last MPEG frame | The fix is not in this repository. Effect on this game on Switch 2 not measured. |
| Ambient sounds decoded on first entry stall the game | Only sounds stored in the level's own package are preloaded, not ambient sounds from other packages. Not measured on Switch 2. |
| Worker threads alive at exit crash the next launch | The two workers that caused it on the original Switch (sound decode and music) do not exist here; the threads this port starts are joined. A second launch is not recorded as tested. |
| Each level load is slower than the last | Caused by a slow memory query in the original Switch driver. This port turns the same query on, but in the linked Switch 2 driver it returns 0 at once and does not walk the heap, so that cause is absent. Load times are not measured. |
| Slot labelled Empty asks to replace a game, and B does not cancel | Seen on the original Switch. Not checked here. |
| Particle trails without a `Pattern` are cut by a live cap of 12 | The original Switch ports exempt lesson figures by class; this repository does not. Whether this game shows the fault was not checked. |

## 10. Checklist before you call it done

- [ ] NRO structure, size and SHA-256 recorded; card copy read back and equal.
- [ ] Starts with no `Settings.json`, with a valid one, and with one that has a BOM.
- [ ] Splash, front end by pad and by touch, all six slots, Options.
- [ ] New Game reaches Privet Drive and plays its scene; skipping works.
- [ ] Movement, camera, jump (R), fast-forward (L), spells.
- [ ] Open a chest in a hub, leave, return: it stays open. Save, restart, load: it stays open. No `*_pa.usa` file is 0 bytes.
- [ ] Save twice into the same slot. Load after a restart.
- [ ] Ten level changes in one session: note each load time.
- [ ] Dialogue ends are complete. Music starts and stops.
- [ ] Exit and start again from the same hbmenu, then start a new game.
- [ ] 20 minutes with a frame-time record in a crowded hall and outdoors.
- [ ] Logs and FPS counter off by default. No game files in the repository, NRO or release.

## 11. What carries over and what does not

**To any PC game on Switch 2:** the platform split in CMake; static Vulkan loader; host-built tools; OpenAL loopback to `audout`; default paths plus a settings file; BOM handling; logs off by default; the save rules (remove before rename, no `copy_file`, check size); timed input; the click test for false hitches.

**To another UE1 / SurrealEngine game:** patches `0003`-`0005` and most of `0010`; the diagnostic order window, menu, click, level, sound, save; the bindless requirement; ambient-sound preloading.

**Check again for each game:** executable names and versions, native function numbers, front end, save format, audio formats, particle systems, turn-speed rules.

**Does not carry over:** KnowWonder game code for a non-KnowWonder title, class names used in particle exemptions, exact stick speeds, any statement about speed.

## 12. Publishing

1. Get the owner's approval for each release. A private build is not permission to publish.
2. Start from a clean publication tree. Export tracked files only. Leave out game files, dumps, keys, `ounce-devkit`, logs and machine paths.
3. Search the tree and the NRO for game data: archive magics, executables, and code generated from a game.
4. Check inherited CI before publishing. Upstream workflows that trigger on `release: published` will start on your release.
5. Attach the NRO, `SHA256SUMS` and `README.md`. Write the SHA-256 and size in the README.
6. Download the published NRO and compare its hash with the tested file.
7. State what was tested, on which build, and what was not. If the released file differs from the tested file, say so.
8. Rebuilds are not expected to match byte for byte. Never promise that they do.

## 13. Open questions and thin evidence

- "Works well" is the only hardware verdict. There is no FPS, load-time or soak measurement for Switch 2.
- For the hub fix there is a short written test result and file sizes, but no full playthrough. State lost before `v1.0.3` stays lost.
- The homebrew menu shows 1.11 for `v1.0.2` and 1.0.3 for `v1.0.3`.
- The cause of the early solid-colour screen is not described in the notes.
- Docked mode, a second launch and a full playthrough are not recorded.
- The published NRO is built with the diagnostic flag on. The cost of that flag was not measured.

## 14. Where the evidence came from

Project notes: `hp2-desktop-launch.md`, `hp2-switch2-port.md`, `hp2-switch2-release-check.md`, `hp2-nx2-v1.0.2-logging.md`, the `flipendo-*` series for the shared engine, the Vulkan probe and capture notes. Public text and source: this repository and hp2-nx, read on 2026-12-30. The project notes are private and are not in this repository. No new console run was made for this file.
