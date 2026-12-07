# Third-party components

None of these are committed to this repository. CMake downloads them at configure time and checks their SHA-256
hashes (pinned in `CMakeLists.txt` and `cmake/dlss-sdk-*.sha256`).

| Component | Version | License | Source |
|---|---|---|---|
| MinHook | v1.3.3 | BSD 2-Clause | https://github.com/TsudaKageyu/minhook |
| Dear ImGui | v1.91.5 | MIT | https://github.com/ocornut/imgui |
| miniz (setup only) | 3.0.2 | MIT | https://github.com/richgel999/miniz |
| NVIDIA DLSS SDK (NGX) | v310.9.1 | NVIDIA RTX SDKs license (`LICENSE.txt` in the SDK) | https://github.com/NVIDIA/DLSS |

Downloaded by the installer at install time, never included in this repository or its releases (official sources,
SHA-256 pinned in `installer/setup.cpp` and `tools/Install-KCDSmoothFrames.ps1`):

| Component | Version | Author / license | Source |
|---|---|---|---|
| RTX Encore (frame generation runtime, installed as `version.dll`) | 2.5.0 | SilyNoMeta; terms of its own repository | https://github.com/SilyNoMeta/rtx-encore |
| NVIDIA Streamline SDK runtime files (`sl.*`, `nvngx_dlss.dll`, `nvngx_dlssg.dll`) | 2.14.16 | NVIDIA, NVIDIA's license | https://github.com/NVIDIA-RTX/Streamline |

The DLSS SDK headers and `nvsdk_ngx_s.lib` are used at build time only. `nvngx_dlss.dll` is NVIDIA's runtime and is
covered by NVIDIA's license, not by this project's MIT license.

Kingdom Come: Deliverance and its files are © Warhorse Studios / Deep Silver. This repository contains none of the
game's code, assets or shaders. It references addresses and byte patterns in `WHGame.dll`.
