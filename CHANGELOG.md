# Changelog

## v2.0.0

**KCD NativeFG now has its own in-game menu and controls RTX Encore in the background.**

- **In-game menu on Delete**, in four tabs (Graphics, Frame Generation, Display, Advanced). Settings save
  automatically, and settings that need a restart are marked. A "Press Delete for KCD NativeFG" hint shows for a few
  seconds at launch (Advanced > Controls turns it off). The menu works from the title screen on.
- **RTX Encore as a hidden backend.** Frame generation mode, multiplier and quality options are set in the NativeFG
  menu. RTX Encore's own menu, overlay, shortcuts and start-up banner are hidden; KCD NativeFG sets the RTX Encore
  options it needs in `rtx-encore.jsonc` at start and keeps a backup of the file. `[ui] replace_encore_menu=0` brings
  RTX Encore's menu back.
- **Fixed and Dynamic frame generation** from the menu: Fixed 2x to 6x (5x and 6x experimental), or Dynamic with a
  target frame rate. Fixes 3x and above running at 2x.
- **DLSS upscaling and DLAA.** Anti-aliasing can be the game's own modes, DLAA, or DLSS at Quality, Balanced,
  Performance or Ultra Performance, with a DLSS model choice and the running model shown. DLAA is now the default
  on-screen image (`[general] output=1`; was 0).
- **Image:** stable pause-menu backgrounds without DLSS shimmer, the game's motion blur kept under DLAA, sharper
  textures (mip bias), sky motion vectors fixed, inventory portrait alignment under DLSS.
- **Performance:** no DLSS inference while its image isn't shown, a cheaper edge clamp at screen borders, coarse and
  temporal shadow-noise options.
- **Display:** frame rate limiter (counts generated frames), NVIDIA Reflex, V-Sync override, FPS counter, and a read-only
  view of the game's NVIDIA driver profile (V-Sync, G-SYNC, frame cap). Driver settings are never changed.
- **Diagnostics:** GPU timing per frame segment, backend status and a log line for every feature that is off and why.
- **Display scaling:** the game is made DPI-aware at start (what Windows' "Override high DPI scaling: Application"
  does), so at a Windows display scale above 100 % it starts at the right resolution and its menus take the mouse,
  without that per-file setting (which is lost when Steam moves the game). The NativeFG menu cursor also stays on the
  pointer if the window and the image ever differ in size.
- Removed: `[encore] fg_multiplier` and `[encore] arch_spoof` (the multiplier is now set in the menu).
- Installer: defaults to v2.0.0. The release no longer ships a `kcd_clarity.ini`; the mod writes one with its defaults
  on first start, and `-Action Update` keeps yours.

## v1.2.0 (2026-11-25)

- **Higher multipliers in RTX Encore's own menu.** v1.0.0 and v1.1.0 redirected RTX Encore's `slDLSSGSetOptions`
  pointer into `dinput8.dll`. RTX Encore then treated this add-on as the frame generation provider and limited the
  multiplier to 2x, greying out everything above. The options hook is now an in-place detour inside `sl.dlss_g.dll`,
  so RTX Encore recognises the real Streamline provider. `[encore] options_detour` (default 1; 0 restores the old
  behaviour). Verified in gameplay at 3x (RTX Encore reports `actualPresented=3`); 4x-6x unverified.
- **Menu detection:** with a 3D scene, a pause now needs both many interface draws and high coverage. This ends the
  random frame generation pauses in busy scenes; map, inventory and loading protection are unchanged.
- **RTX Encore overlay:** its real menu-visible state is read, guarded by a code-byte check of RTX Encore 2.5.0, with
  its menu key as the fallback. While the overlay is open, the HUD-less and UI inputs are withheld so it stays solid.
- `[encore] fg_multiplier` default -1 follows the multiplier chosen in RTX Encore.
- `[encore] arch_spoof`: an unsuccessful GPU-architecture experiment, off by default.
- Documentation: why RTX Encore lists DLSS SR while the game's own anti-aliasing is on screen.
- Unchanged: game motion vectors and depth, UIAlpha recomposition, HUD, compass, status icon and interaction text
  protection, native game AA with optional DLAA, Windows HDR + RTX HDR compatibility.

## v1.1.0-experimental (2026-11-25)

- `fg_multiplier`: passes the RTX Encore multiplier to DLSS-G. Did not lift RTX Encore's 2x menu limit.

## v1.0.0 (2026-11-25)

- Game motion vectors and depth for RTX Encore, DLSS-G UI recomposition (HUD-less + UI alpha), menu pausing.
  Verified at 2x.
