#pragma once
#include <string>

// KCD NativeFG's adapter for RTX Encore as an invisible frame-generation backend. Everything the rest of the mod
// knows about Encore goes through here; nothing else reads or writes Encore's files.
//
// Interfaces, in order of preference:
//   1. rtx-encore.jsonc (supported settings file, encore_config.h). Encore reads it at start, and its worker watches
//      it and reloads it live: the frame-generation controls (mode, multiplier, dynamic target, 5x/6x) and, through
//      the full reload 0x131F20 -> 0x1503D0 -> 0x332870, Reflex mode and the V-Sync request. Everything else is read
//      at the next start.
//   2. rtx-encore-logs/rtx-encore-status.json (the status file RTX Encore Hub reads): capabilities and state.
//   3. Interop where Encore offers no interface (encore_uir.h): the DX11 present route's HUD-less/UI inputs, the
//      slDLSSGSetOptions detour (formats, pause) and the hidden-DLAA pass-through.
//
// Invisible backend: Encore is loaded as the game's version.dll and initialises before this DLL, so its startup
// settings cannot be changed for the running session. They are kept in its file instead (checked at every start):
// its menu attached but unreachable (menuState.menuKey 255; disableInGameMenu would also drop the DX11 route's
// multiplier callbacks, i.e. 2x only), overlay.showOverlay off, every shortcut bound to nothing (not disableKeybinds,
// which pins the multiplier request at 2x: backend_settings.cpp), and the settings
// KCD NativeFG needs Encore to keep (frame generation for games without it, through DLSS-G from the game's vectors;
// Encore's own upscaling and SR overrides off, so Clarity stays the only DLSS/AA provider).
namespace kc::encore {

struct Capabilities {
    bool present = false;        // RTX Encore loaded (version.dll)
    bool interop = false;        // the exact analysed build (encore_uir active)
    bool status = false;         // rtx-encore-status.json readable
    std::string version, gpu, fg_state, fg_dll, fg_mode;
    int max_multiplier = 2;      // highest maximumFactor of Encore's DLSS-G provider patches
    bool menu_hidden = false;      // Encore's menu cannot be opened this session (attached, key 255)
    bool restart_to_hide = false;  // its startup settings were just written: in effect from the next start
    bool multiplier_path = true;   // Encore will request the selected multiplier: menu module attached at start and
                                   // its request callback not pinned at 2x (read from Encore's state, every 2 s)
};

// Init thread, after encore_uir::install: `own_ui` = [ui] replace_encore_menu.
void init(bool own_ui);
// Render thread, once per frame (time-gated, cheap): refreshes the status.
void on_frame();
const Capabilities& capabilities();

// Frame generation (live). mode 0 off (Clarity's pause), 1 fixed, 2 dynamic.
struct Fg {
    int mode = 1;
    int multiplier = 2;     // fixed, 2-6
    int target_fps = 0;     // dynamic, 0 = the display's refresh rate
    bool up_to_6x = false;  // dynamic may reach 5x / 6x
};
Fg fg();
void set_fg(const Fg& f);

// Read at Encore's start (written now; listed by restart_pending).
struct Startup {
    std::string fg_preset;      // "game", "a", "b", "c" (C = Lite)
    bool fast_fg = true;
    bool high_multiplier_quality = true;
    bool frame_protection = true;
    std::string protection;     // "refined", "classic"
    std::string flip_metering;  // "auto", "true", "false"
};
Startup startup();
void set_startup(const Startup& s);
std::string restart_pending();

// Latency (live through Encore's reload): Reflex 0 game's, 1 On, 2 On + Boost; V-Sync request 0 game's, 1 off, 2 on.
int reflex_mode();
int vsync();
void set_reflex_mode(int mode);
void set_vsync(int v);

}  // namespace kc::encore
