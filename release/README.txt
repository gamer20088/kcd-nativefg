KCD NativeFG
============

Adds DLSS, DLAA and frame generation to Kingdom Come: Deliverance (the first game,
DirectX 11), with an in-game menu on the Delete key.

Unofficial. Not affiliated with Warhorse Studios, Deep Silver or NVIDIA.

Requirements
------------
- Kingdom Come: Deliverance, Steam 1.9.x.
- NVIDIA RTX graphics card, recent driver, Hardware-accelerated GPU scheduling on.

Install (recommended)
---------------------
Close the game and run Install-NativeFG.ps1 from this folder (right-click > Run with
PowerShell). It is the only thing you run: it downloads everything else automatically from
official sources, checks every file, backs up what it replaces and installs.
Start the game, restart it once, press Delete.

Install (manual)
----------------
1. Close the game. Open the game folder (Steam: right-click the game > Manage > Browse local files).
2. Install the frame generation runtime and NVIDIA Streamline 2.14.16 files listed under
   Credits below, as that runtime's own instructions describe.
3. Copy dinput8.dll into Bin\Win64 (next to KingdomCome.exe).
4. Start the game, restart it once, then press Delete for the menu.

Settings
--------
Everything is in the menu (Delete). It saves to Bin\Win64\kcd_clarity.ini.

Conflicts
---------
Can't be combined with other mods that use a dinput8.dll (Ultimate ASI Loader, the full
KCD1 Clarity).

Uninstall
---------
Run the installer with -Action Uninstall, or delete dinput8.dll, kcd_clarity.ini and
kcd_clarity.log from Bin\Win64.

Credits and licenses
--------------------
KCD NativeFG is MIT licensed and based on KCD1 Clarity (eonflux7). Frame generation runtime:
RTX Encore 2.5.0 by SilyNoMeta (https://github.com/SilyNoMeta/rtx-encore), not included.
NVIDIA DLSS, DLSS Frame Generation, Reflex and Streamline under NVIDIA's licenses; no NVIDIA
files are included. Built with the NVIDIA DLSS SDK, Dear ImGui (MIT) and MinHook
(BSD 2-Clause). License texts are in the licenses folder.
Source and bug reports: https://github.com/gamer20088/kcd-nativefg
