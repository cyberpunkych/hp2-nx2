# Flipendo for Nintendo Switch 2 — Harry Potter 2

This repository is the Switch 2 port of [Flipendo](https://github.com/kroplabeskidu/flipendo) for KnowWonder's **Harry Potter and the Chamber of Secrets**, built on [SurrealEngine](https://github.com/dpjudas/SurrealEngine).

**You need your own copy of the game.** This repository and the release NRO contain no Harry Potter maps, packages, music, textures, movies, or other purchased game files.

Flipendo's own code is GPL-3.0. `src/engine/` is SurrealEngine (zlib). Harry Potter is a trademark of Warner Bros. Entertainment. Game data is copyright EA / KnowWonder and is not included.

## What the release contains

A GitHub release for this port should contain only:

| File | Purpose |
| --- | --- |
| `Flipendo-HP2-Switch2.nro` | Playable homebrew binary. SHA-256 `2476ac0840d9d4ff02ccae2a30c0ef497c321d42b02be825232a70cbc64213d9` (26464080 bytes). Romfs inside the NRO holds original SurrealEngine UI resources (`SurrealEngine.pk3` and Noto fonts) and the copyright splash, not game data. |
| `SHA256SUMS` | Checksum of that NRO. |
| `README.md` | These instructions. |

Do not attach maps, packages, music, textures, movies, `Game.exe`, or a dumped game folder.

On launch this NRO shows an English copyright splash that names cyberpunkych and https://github.com/cyberpunkych/hp2-nx2. The splash stays until A is pressed and shows the prompt `Press A to continue`. That A leaves the splash and opens the HP2 front end: New Game, Load Game, Options, and Quit, with save slots. The homebrew icon is an original green drawing of a closed diary, a gold "2", and the title `Chamber of Secrets`. Neither image uses purchased game art.

The copyright splash source is `tools/switch2/release-art/copyright-splash.bmp`. The NRO icon source is `tools/switch2/release-art/nro-icon.jpg`. The splash is drawn from `src/surreal-patches/0004-switch2-platform.patch` (`SwitchBitmapPresenter` in `SurrealWidgets/src/window/switch/switch_bitmap_present.cpp`). The icon is embedded by `tools/switch2/docker-package-nro-inner.sh`.

## Supply your own game files

Copy the install folder from a PC copy of **Harry Potter and the Chamber of Secrets** (2002). The folder must contain at least:

```
HP2/
  System/     Game.exe, *.u, *.ini, *.int
  Maps/       *.unr
  Textures/   *.utx
  Sounds/     *.uax
  Music/      *.umx
```

On the Switch 2 SD card, place that folder at:

```
sdmc:/switch/flipendo2/games/HP2/
```

Runtime files for this NRO stay under `sdmc:/switch/flipendo2`, so it can sit beside the HP1 port in `sdmc:/switch/flipendo`.

The engine looks up the folder from `Games.SearchList` in:

```
sdmc:/switch/flipendo2/SurrealEngine/Settings.json
```

If that file is missing, or `SearchList` is empty, the Switch 2 NRO uses exactly:

```json
"SearchList": ["sdmc:/switch/flipendo2/games/HP2"]
```

A working example is in [`tools/switch2/Settings.json.example`](tools/switch2/Settings.json.example):

```json
{
  "Games": {
    "LastSelected": 0,
    "SearchList": ["sdmc:/switch/flipendo2/games/HP2"]
  },
  "RenderDevice": {
    "Antialias": "MSAA4x",
    "Bloom": false,
    "BloomAmount": 128,
    "Gamma": "D3D9",
    "GammaCorrectScreenshots": false,
    "Hdr": false,
    "HdrScale": 128,
    "Light": "Normal",
    "Type": "Vulkan",
    "UseDebugLayer": false,
    "UseVSync": true
  },
  "ShowFpsCounter": false,
  "EnableLogging": false
}
```

The Switch Folders tab cannot add a path. Leave `SearchList` empty, or omit `Settings.json`, and the NRO uses the HP2 folder above. A non-empty `SearchList` is used as written.

If `Settings.json` is missing, the NRO creates it with `"ShowFpsCounter": false`, `"EnableLogging": false`, and the default `SearchList`. The FPS counter and FPS graph stay hidden unless that field is `true`. A missing field is treated as `false`. A UTF-8 BOM on `Settings.json` is accepted, and `"ShowFpsCounter": true` is kept across launches. If an existing `Settings.json` fails to load, the NRO does not rewrite that file.

Log files stay off unless `Settings.json` has `"EnableLogging": true`. A missing `EnableLogging` field is treated as `false`. With the default, the NRO writes no `startup.log`, `SE-Log-LastRun.txt`, or crash log under `sdmc:/switch/flipendo2/`. Settings and saves are unchanged.

The game executable must be `System/Game.exe`. No other name works, including `HP2.exe`. The checksum does not matter: the Switch 2 build does not reject a Harry Potter install because the executable has a different checksum.

HP2 saves are written under the game folder's `Save/` directory, for example `sdmc:/switch/flipendo2/games/HP2/Save/`.

Since 1.0.3 the castle and grounds keep opened chests and played scenes. Earlier versions saved the state of those levels as empty files. State that was already lost cannot be restored: those levels start fresh once, then keep their state.

## Run the NRO on Switch 2

1. Copy `Flipendo-HP2-Switch2.nro` to the SD card, for example `sdmc:/switch/Flipendo-HP2-Switch2.nro`.
2. Copy your game files to `sdmc:/switch/flipendo2/games/HP2/` as above.
3. Leave `sdmc:/switch/flipendo2/SurrealEngine/Settings.json` absent, or with an empty `SearchList`. The NRO then uses `"SearchList": ["sdmc:/switch/flipendo2/games/HP2"]`.
4. Keep `sdmc:/switch/flipendo2/` writable. The NRO already embeds `SurrealEngine.pk3` and Noto fonts in romfs.
5. Launch the NRO from the homebrew menu. The copyright splash stays up until you press A. That A opens the HP2 menu.
6. Confirm the file hash before copying:

```sh
sha256sum Flipendo-HP2-Switch2.nro
# 2476ac0840d9d4ff02ccae2a30c0ef497c321d42b02be825232a70cbc64213d9
```

Controls used on this port:

| Input | Action |
| --- | --- |
| Left stick | Move in game; move the menu cursor |
| Right stick | Look |
| ZR | Click / fire (same as left mouse) |
| A | Enter |
| B or Plus | Escape |
| Touch screen | Move the cursor and hold click |

The FPS counter and FPS graph stay hidden by default. Set `"ShowFpsCounter": true` in `Settings.json` to show both. That value stays true after the next launch.

Logging is off by default. Set `"EnableLogging": true` in `Settings.json` to write `startup.log` and `SE-Log-LastRun.txt`. Leave the field out, or set it to `false`, and the NRO writes no log files to the SD card.

## Build

You need:

- Git
- Docker
- A local Switch 2 SDK image tagged `ounce-devkit:latest` (this repository does not ship SDK files or credentials)

Clone with the SurrealEngine submodule, then build:

```sh
git clone --recursive https://github.com/cyberpunkych/hp2-nx2.git
cd hp2-nx2
bash tools/switch2/build-switch2.sh
```

`tools/switch2/build-switch2.sh`:

1. Applies `src/surreal-patches/` to the pinned SurrealEngine submodule.
2. Cross-compiles inside `ounce-devkit:latest`.
3. Packs original SurrealEngine UI resources into `SurrealEngine.pk3`.
4. Writes `dist/switch2/Flipendo-HP2-Switch2.nro`.

The published playable NRO was built with `FLIPENDO_SWITCH2_DIAG=ON`. A rebuild is not expected to match the published SHA-256 byte for byte.

Linux desktop tests, without the Switch SDK:

```sh
bash tools/apply_patches.sh
cmake -S src/engine -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-linux --target SurrealEngine FlipendoTests
build-linux/FlipendoTests
python3 tools/check_repo.py
```

Do not commit game files. `.gitignore` already rejects `*.u`, `*.unr`, `*.utx`, `*.uax`, `*.umx`, and `*.usa`.

## Source layout

| Path | Role |
| --- | --- |
| `src/knowwonder/`, `src/hp1/`, `src/hp2/` | Flipendo game code |
| `src/engine/` | SurrealEngine submodule |
| `src/surreal-patches/` | Switch 2 and Flipendo engine patches |
| `tools/switch2/` | NRO, pk3, and Switch 2 build scripts |
| `tools/switch2/release-art/` | Original copyright splash BMP and NRO icon JPEG |
| `docs/` | Desktop docs plus Switch 2 port notes |

Desktop Flipendo documentation remains in `CONTRIBUTING.md` and `docs/`. Switch 2 packaging notes are in `docs/NRO_PACKAGING.md` and `docs/PK3_PACKAGING.md`. Notes for porting a similar game are in [PORTING.md](https://github.com/cyberpunkych/hp2-nx2/blob/main/PORTING.md), in Russian in [PORTING.ru.md](https://github.com/cyberpunkych/hp2-nx2/blob/main/PORTING.ru.md).
