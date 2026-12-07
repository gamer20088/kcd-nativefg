# KCD NativeFG

Adds **DLSS**, **DLAA** and **frame generation** to **Kingdom Come: Deliverance** (the first game, DirectX 11), with
an in-game menu on the **Delete** key.

Unofficial. Not affiliated with Warhorse Studios, Deep Silver or NVIDIA.

## What it does

- **DLAA or DLSS** in place of the game's anti-aliasing: sharper, steadier image, or more FPS with DLSS
  (Quality, Balanced, Performance, Ultra Performance).
- **Frame generation** (2x to 6x, or Dynamic toward a target FPS) using the game's real motion data, so movement
  looks clean.
- **No warped HUD:** the compass, icons and interaction text stay sharp while frames are generated.
- **Pauses by itself** on the map, inventory, menus and loading screens.
- **In-game menu** (Delete): graphics, frame generation, FPS limit, NVIDIA Reflex, V-Sync, FPS counter. Changes save
  automatically.
- Handles Windows display scaling (tested at 125 %).

## Requirements

- Kingdom Come: Deliverance, Steam version 1.9.x.
- An NVIDIA RTX graphics card with a recent driver, Hardware-accelerated GPU scheduling on.

## Install

1. Close the game.
2. Download `Install-NativeFG.ps1` (or the zip, which contains it) from the [latest release](../../releases/latest).
3. Right-click `Install-NativeFG.ps1` > **Run with PowerShell**, or in PowerShell in that folder:

   ```powershell
   powershell -ExecutionPolicy Bypass -File .\Install-NativeFG.ps1
   ```

   That's the only thing you run: it finds the game and downloads **everything else automatically** (the mod, the
   frame generation runtime and NVIDIA's files) from official sources, checks every file and backs up anything it
   replaces. Nothing else to download or set up.
4. Start the game, **restart it once** (the first start sets things up), then press **Delete**.

**Update:** run it again with `-Action Update` (your settings are kept).
**Uninstall:** `-Action Uninstall` (puts back exactly what was there before). `-Action Rollback` undoes the last
install or update.

**Can't be combined with** other mods that use a `dinput8.dll` (Ultimate ASI Loader, the full KCD1 Clarity).

## Problems?

- Look in `Bin\Win64\kcd_clarity.log`, or **Advanced > Diagnostics** in the menu: it says what loaded and why
  something is off.
- Wrong resolution until you alt-tab, or the game's menus ignore the mouse: the log should say
  `dpi: set to system DPI-aware`.
- When reporting a bug, attach every `.log` file from `Bin\Win64` and its subfolders.

Known limits: tested on an RTX 3080 Ti at 2560x1440. 2x and 3x frame generation are verified in play, 4x and above
are not. Multiplier changes apply right away.

## Building

Visual Studio 2022 (or Build Tools) with C++ x64. Run `build.cmd`; output `build\dinput8.dll`. How it works inside:
[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Credits and licenses

- **[KCD1 Clarity](https://github.com/eonflux7/kcd1-clarity)** and its contributors: the base of this mod. MIT
  license, see [LICENSE](LICENSE).
- **[RTX Encore](https://github.com/SilyNoMeta/rtx-encore) 2.5.0** by SilyNoMeta: the frame generation runtime this mod
  drives. Not included; the installer downloads it from its official release.
- **NVIDIA**: DLSS, DLSS Frame Generation, Reflex and Streamline 2.14.16 (downloaded by the installer from NVIDIA's
  release), under NVIDIA's licenses.
- [Dear ImGui](https://github.com/ocornut/imgui) (MIT), [MinHook](https://github.com/TsudaKageyu/minhook)
  (BSD 2-Clause).

Details: [THIRD_PARTY.md](THIRD_PARTY.md). Version history: [CHANGELOG.md](CHANGELOG.md).

Kingdom Come: Deliverance © Warhorse Studios / Deep Silver. This repository contains none of the game's files.
