# KCD NativeFG

DLSS, DLAA and DLSS Frame Generation for **Kingdom Come: Deliverance** (the first game, DirectX 11), with an in-game
menu on the **Delete** key.

KCD NativeFG gives frame generation the game's real motion vectors and depth, separates the HUD so it doesn't warp,
pauses frame generation in menus, and adds DLSS upscaling and DLAA in place of the game's own anti-aliasing. Frame
generation itself is run by [RTX Encore](https://github.com/SilyNoMeta/rtx-encore) 2.5.0, which KCD NativeFG controls
in the background: you only use the NativeFG menu.

Unofficial. Not affiliated with Warhorse Studios, Deep Silver, NVIDIA or the RTX Encore project. Based on
[KCD1 Clarity](https://github.com/eonflux7/kcd1-clarity).

## Features

**Graphics**
- Anti-aliasing: the game's own modes (SMAA 1X, 1TX, 2TX, FXAA, off), **DLAA**, or **DLSS** upscaling at Quality,
  Balanced, Performance or Ultra Performance.
- DLSS model choice (J, K, L, M, and E when the DLSS runtime supports it), with the model actually running shown live.
- Stable pause-menu backgrounds (no DLSS shimmer), the game's motion blur kept under DLAA, sharper textures.

**Frame generation** (through RTX Encore)
- Off, Fixed (2x to 6x; 5x and 6x experimental) or Dynamic (adapts the multiplier to a target frame rate).
- The game's real motion vectors and depth instead of motion estimated from the image.
- HUD recomposition: the compass, status icons and interaction text are recomposed instead of interpolated, so they
  don't warp.
- Pauses automatically on the map, inventory and loading screens; optional on/off key.
- Live status: requested and running multiplier, rendered and estimated output frame rate.

**Display**
- Frame rate limit, NVIDIA Reflex, V-Sync (game setting, off or on).
- FPS counter in any corner.
- Your NVIDIA driver profile for the game (V-Sync, G-SYNC, frame cap), shown read only. KCD NativeFG never changes
  driver settings.

**Advanced**
- Rebindable menu key, launch hint, rendering fixes (camera-cut guard, occluder cleanup, edge clamp, shadow noise,
  inventory portrait alignment), diagnostics.

Settings save automatically to `Bin\Win64\kcd_clarity.ini`. Settings that need a restart are marked in the menu.

## Requirements

- Kingdom Come: Deliverance, Steam version **1.9.x**, DirectX 11.
- An NVIDIA RTX graphics card, a recent driver, and Hardware-accelerated GPU scheduling on.
- **RTX Encore 2.5.0** (exact build) and the NVIDIA **Streamline 2.14.16** runtime files. The installer downloads
  both from their official releases. Neither is included in this repository.
- Optional: Windows HDR with NVIDIA RTX HDR (NVIDIA App). Tested working together.

## Install

Close the game, download `Install-KCDEncore.ps1` from the [latest release](../../releases/latest), then in
PowerShell, in the folder you saved it to:

```powershell
powershell -ExecutionPolicy Bypass -File .\Install-KCDEncore.ps1
```

The installer:
1. finds the game through Steam (or pass `-GameDir "<...>\KingdomComeDeliverance"`);
2. downloads RTX Encore 2.5.0 (installed as `version.dll`), the Streamline 2.14.16 files and this release's
   `dinput8.dll`, and checks every file against a pinned SHA-256;
3. backs up everything it replaces into `Bin\Win64\.kcd-encore\`, then installs.

Then:
1. Start the game. "Press Delete for KCD NativeFG" appears at the top of the screen.
2. **Restart the game once.** On the first start KCD NativeFG configures RTX Encore (`rtx-encore.jsonc`), and RTX
   Encore reads its settings only when the game starts.
3. Press **Delete** to open the menu.

**Updating from v1.x:** run the installer with `-Action Update`. It keeps your `kcd_clarity.ini` and
`rtx-encore.jsonc`. You no longer set anything in RTX Encore's own menu; the NativeFG menu replaces it.

**Other installer actions:** `-Action Status`, `-Action Rollback` (undoes the last install or update),
`-Action Uninstall` (removes only the files it installed and restores what was there before). `-Release v1.2.0`
installs an older release.

**Manual install:** install RTX Encore 2.5.0 and the Streamline 2.14.16 files as RTX Encore's documentation
describes, then copy `dinput8.dll` from the release into `Bin\Win64` (next to `KingdomCome.exe`).

**Other mods:** another mod that installs a `dinput8.dll` (Ultimate ASI Loader, the full KCD1 Clarity) can't be used
together with this one. The installer refuses to replace one unless you pass `-Force`, and backs it up first.

## How it works with RTX Encore

RTX Encore runs DLSS Frame Generation; KCD NativeFG feeds it and controls it. At each start KCD NativeFG sets the
RTX Encore options it depends on in `rtx-encore.jsonc` (DLSS frame generation from the game's motion vectors, no RTX
Encore upscaling, its menu key, overlay and shortcuts off) and keeps a backup of the file the first time. RTX Encore's
own menu, overlay and start-up banner are hidden, and multiplier, mode and the other frame generation settings are
chosen in the NativeFG menu.

To get RTX Encore's own menu back, set `replace_encore_menu=0` under `[ui]` in `kcd_clarity.ini` with the game
closed, then start the game twice: the first start restores RTX Encore's settings, the second uses them.

KCD NativeFG checks RTX Encore's exact build before touching it. With any other RTX Encore version, its RTX Encore
features switch off and the game runs without them.

## Known limitations

- Tested on one system (RTX 3080 Ti, 2560x1440). 2x and 3x frame generation are verified in gameplay; 4x and above
  are available but unverified.
- RTX Encore 2.5.0 and Streamline 2.14.16 only.
- Multipliers above 2x apply from the next game start.

## Troubleshooting

`Bin\Win64\kcd_clarity.log` records what loaded and why a feature is off. **Advanced > Diagnostics** in the menu
shows the same live. When reporting a problem, include `kcd_clarity.log` and `Bin\Win64\rtx-encore-logs\rtx-encore.log`.

Game at the wrong resolution until you alt-tab, or its menus ignore the mouse: check that
`kcd_clarity.log` says `dpi: set to system DPI-aware` or `dpi: already DPI-aware`.

## Building

Needs Visual Studio 2022 (or Build Tools) with the C++ x64 tools. Run `build.cmd`; the output is
`build\dinput8.dll`. CMake downloads MinHook, Dear ImGui and the needed DLSS SDK files and checks their hashes.
Regression tests are in `tests/`; the build command is at the top of each file.

## Credits and licenses

- **[KCD1 Clarity](https://github.com/eonflux7/kcd1-clarity)** and its contributors: the base of this mod (TAA hook,
  motion vector and depth reconstruction, engine research). MIT license, see [LICENSE](LICENSE).
- **[RTX Encore](https://github.com/SilyNoMeta/rtx-encore)** by SilyNoMeta: the frame generation this mod drives. Not
  included; the installer downloads it from its releases.
- **NVIDIA**: DLSS, DLSS Frame Generation, Reflex, Streamline and the DLSS SDK, under NVIDIA's licenses. See
  [THIRD_PARTY.md](THIRD_PARTY.md).
- [Dear ImGui](https://github.com/ocornut/imgui) (MIT) and [MinHook](https://github.com/TsudaKageyu/minhook)
  (BSD 2-Clause).

Version history: [CHANGELOG.md](CHANGELOG.md).

Kingdom Come: Deliverance © Warhorse Studios / Deep Silver. This repository contains none of the game's files.
