KCD NativeFG
============

DLSS, DLAA and DLSS Frame Generation for Kingdom Come: Deliverance (the first game, DirectX 11),
with an in-game menu on the Delete key. Frame generation is run by RTX Encore 2.5.0, which
KCD NativeFG controls in the background.

Unofficial. Not affiliated with Warhorse Studios, Deep Silver, NVIDIA or the RTX Encore project.

Requirements
------------
- Kingdom Come: Deliverance, Steam 1.9.x, DirectX 11.
- NVIDIA RTX graphics card, recent driver, Hardware-accelerated GPU scheduling on.
- RTX Encore 2.5.0 (exact build) and the NVIDIA Streamline 2.14.16 runtime files.

Install (recommended)
---------------------
Run Install-KCDEncore.ps1 from the release page. It downloads RTX Encore and Streamline from
their official releases, checks every file, backs up what it replaces and installs.

Install (manual)
----------------
1. Close the game. Open the game folder (Steam: right-click the game > Manage > Browse local files).
2. Install RTX Encore 2.5.0 and the Streamline 2.14.16 files as RTX Encore's documentation describes.
3. Copy dinput8.dll into Bin\Win64 (next to KingdomCome.exe).
4. Start the game, then restart it once: on the first start KCD NativeFG configures RTX Encore,
   which reads its settings only when the game starts.
5. Press Delete for the menu.

Settings
--------
Everything is in the menu (Delete). It saves to Bin\Win64\kcd_clarity.ini.

Conflicts
---------
Another mod that installs a dinput8.dll (Ultimate ASI Loader, the full KCD1 Clarity) can't be
used together with this one.

Uninstall
---------
Run the installer with -Action Uninstall, or delete dinput8.dll, kcd_clarity.ini and
kcd_clarity.log from Bin\Win64. To restore RTX Encore's own settings, rename
rtx-encore.jsonc.nativefg-backup back to rtx-encore.jsonc.

Credits and licenses
--------------------
KCD NativeFG is MIT licensed and based on KCD1 Clarity (eonflux7). Frame generation by
RTX Encore (SilyNoMeta), not included. NVIDIA DLSS, DLSS Frame Generation, Reflex and
Streamline under NVIDIA's licenses; no NVIDIA files are included. Built with the NVIDIA
DLSS SDK, Dear ImGui (MIT) and MinHook (BSD 2-Clause). License texts are in the licenses
folder. Source and bug reports: https://github.com/gamer20088/kcd-nativefg
