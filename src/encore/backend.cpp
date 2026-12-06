#include "encore/backend.h"

#include <windows.h>

#include <algorithm>
#include <cstdlib>
#include <vector>

#include "core/log.h"
#include "encore/backend_settings.h"
#include "encore/encore_config.h"
#include "encore/encore_uir.h"

namespace kc::encore {

namespace ec = encore_config;

namespace {

Capabilities g_caps;
bool g_attached_at_start;
std::wstring g_status_path;
std::string g_pending;

bool as_bool(const std::string& v, bool def) { return v.empty() ? def : v == "true"; }
int as_int(const std::string& v, int def) { return v.empty() ? def : atoi(v.c_str()); }

void mark_pending(const char* name) {
    if (g_pending.find(name) == std::string::npos)
        g_pending += g_pending.empty() ? name : std::string(", ") + name;
}

// Settings Encore reads at start (backend_settings.cpp). Returns true if any value had to change (then it holds from the
// next start).
bool enforce(bool own_ui) {
    const std::vector<ec::Entry> change = backend_settings_changes(own_ui);
    if (change.empty())
        return false;
    ec::set_many(change);
    return true;
}

}  // namespace

void init(bool own_ui) {
    const std::wstring& jsonc = encore_uir::jsonc_path();
    g_caps.present = !jsonc.empty();
    g_caps.interop = encore_uir::active();
    if (!g_caps.present) {
        logf("encore: RTX Encore not loaded; frame generation unavailable");
        return;
    }
    g_status_path = jsonc.substr(0, jsonc.find_last_of(L"\\/") + 1) + L"rtx-encore-logs\\rtx-encore-status.json";
    // What Encore read when it started (it initialises before this DLL), then what it reads next time.
    const bool attached_at_start = ec::get("compatibility", "disableInGameMenu") != "true";
    const bool unreachable_at_start = ec::get("menuState", "menuKey") == "255";
    const bool changed = enforce(own_ui);
    g_caps.menu_hidden = own_ui && unreachable_at_start;
    g_caps.restart_to_hide = (own_ui && !unreachable_at_start) || !attached_at_start;
    g_attached_at_start = attached_at_start;
    g_caps.multiplier_path = attached_at_start;  // refined from Encore's own state by on_frame (request_gate)
    encore_uir::set_track_encore_menu(attached_at_start);
    if (own_ui)
        encore_uir::hide_startup_banner();  // invisible backend: no "RTX Encore | Insert opens the menu" at start
    logf("encore: backend %s; Encore's menu %s this session (multiplier path %s)%s",
         own_ui ? "invisible" : "with its own UI (recovery)",
         !attached_at_start ? "not attached" : g_caps.menu_hidden ? "attached, unreachable" : "attached, on its key",
         attached_at_start ? "ready" : "missing: 2x only until the next start",
         changed ? "; its startup settings were updated and apply from the next start" : "");
    on_frame();
}

// The multiplier path from what Encore holds now (not from its file): its menu module attached at start (the request
// callback exists) and its request callback not pinned at 2x (disableKeybinds or "game" mode in force).
static void update_multiplier_path() {
    const encore_uir::RequestGate g = encore_uir::request_gate();
    const bool path = g_attached_at_start && (!g.known || (!g.shortcuts_off && !g.game_mode));
    static int logged = -1;
    const int key = (path ? 1 : 0) | (g.known ? 2 : 0) | (g.shortcuts_off ? 4 : 0) | (g.game_mode ? 8 : 0) |
                    (g.dynamic ? 16 : 0) | (g.multiplier << 8) | (g.requested << 16);
    if (key != logged) {
        logged = key;
        if (g.known)
            logf("encore: present-route request %dx (Encore multiplier %d%s%s%s); multiplier path %s", g.requested,
                 g.multiplier, g.shortcuts_off ? ", disableKeybinds in force: pinned at 2x" : "",
                 g.game_mode ? ", mode \"game\": 2x" : "", g.dynamic ? ", dynamic" : "",
                 path ? "ready" : "blocked");
        else
            logf("encore: present-route request unknown (guard); multiplier path %s", path ? "assumed" : "blocked");
    }
    g_caps.multiplier_path = path;
}

void on_frame() {
    static ULONGLONG next;
    if (!g_caps.present || GetTickCount64() < next)
        return;
    next = GetTickCount64() + 2000;
    update_multiplier_path();
    HANDLE h = CreateFileW(g_status_path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        g_caps.status = false;
        return;
    }
    std::string text(64 * 1024, '\0');
    DWORD n = 0;
    ReadFile(h, text.data(), static_cast<DWORD>(text.size()), &n, nullptr);
    CloseHandle(h);
    text.resize(n);
    g_caps.status = n > 0;
    g_caps.version = ec::value_in(text, "mod", "version");
    g_caps.gpu = ec::value_in(text, "gpu", "architecture");
    g_caps.fg_state = ec::value_in(text, "frameGeneration", "state");
    g_caps.fg_dll = ec::value_in(text, "frameGeneration", "dll");
    g_caps.fg_mode = ec::value_in(text, "frameGeneration", "mode");
    int best = 2;
    for (size_t p = text.find("\"maximumFactor\""); p != std::string::npos; p = text.find("\"maximumFactor\"", p + 1))
        best = std::max(best, atoi(text.c_str() + text.find(':', p) + 1));
    g_caps.max_multiplier = std::clamp(best, 2, 6);
}

const Capabilities& capabilities() { return g_caps; }

Fg fg() {
    Fg f;
    const std::string mode = ec::get("frameGeneration", "mode");
    f.mode = !encore_uir::fg_enabled() ? 0 : mode == "dynamic" ? 2 : 1;
    f.multiplier = std::clamp(as_int(ec::get("frameGeneration", "multiplier"), 2), 2, 6);
    f.target_fps = std::clamp(as_int(ec::get("frameGeneration", "dynamicTargetFrameRate"), 0), 0, 1000);
    f.up_to_6x = as_bool(ec::get("frameGeneration", "dynamicExperimental56"), false);
    return f;
}

void set_fg(const Fg& f) {
    encore_uir::set_fg_enabled(f.mode != 0);  // Clarity's pause: instant, resources kept
    if (f.mode == 0)
        return;
    // Encore's worker applies these live from its file (its "live control config update").
    ec::set_many({{"frameGeneration", "mode", ec::str(f.mode == 2 ? "dynamic" : "fixed")},
                  {"frameGeneration", "multiplier", std::to_string(std::clamp(f.multiplier, 2, 6))},
                  {"frameGeneration", "dynamicTargetFrameRate", std::to_string(std::clamp(f.target_fps, 0, 1000))},
                  {"frameGeneration", "dynamicExperimental56", f.up_to_6x ? "true" : "false"}});
}

Startup startup() {
    Startup s;
    s.fg_preset = ec::get("dlssPresets", "dlssFgPreset");
    if (s.fg_preset.empty())
        s.fg_preset = "game";
    s.fast_fg = as_bool(ec::get("imageQuality", "fastFrameGeneration"), true);
    s.high_multiplier_quality = as_bool(ec::get("imageQuality", "highMultiplierQuality"), true);
    s.frame_protection = as_bool(ec::get("imageQuality", "frameProtection"), true);
    s.protection = ec::get("imageQuality", "protectionTuning");
    if (s.protection.empty())
        s.protection = "refined";
    s.flip_metering = ec::get("frameGeneration", "flipMeteringBypass");
    if (s.flip_metering.empty())
        s.flip_metering = "auto";
    return s;
}

void set_startup(const Startup& s) {
    const Startup cur = startup();
    if (s.fg_preset != cur.fg_preset && ec::set("dlssPresets", "dlssFgPreset", ec::str(s.fg_preset.c_str())))
        mark_pending("FG model");
    if (s.fast_fg != cur.fast_fg && ec::set("imageQuality", "fastFrameGeneration", s.fast_fg ? "true" : "false"))
        mark_pending("Fast FG");
    if (s.high_multiplier_quality != cur.high_multiplier_quality &&
        ec::set("imageQuality", "highMultiplierQuality", s.high_multiplier_quality ? "true" : "false"))
        mark_pending("High-multiplier quality");
    if (s.frame_protection != cur.frame_protection &&
        ec::set("imageQuality", "frameProtection", s.frame_protection ? "true" : "false"))
        mark_pending("Frame protection");
    if (s.protection != cur.protection && ec::set("imageQuality", "protectionTuning", ec::str(s.protection.c_str())))
        mark_pending("Protection tuning");
    if (s.flip_metering != cur.flip_metering &&
        ec::set("frameGeneration", "flipMeteringBypass",
                s.flip_metering == "auto" ? ec::str("auto") : s.flip_metering))
        mark_pending("3x+ pacing");
}

std::string restart_pending() {
    if (g_caps.restart_to_hide)
        return g_pending.empty() ? "frame generation backend settings" : g_pending + ", frame generation backend settings";
    return g_pending;
}

int reflex_mode() {
    const std::string v = ec::get("nativeMenuFeatures", "reflexMode");
    return v == "on" ? 1 : v == "on-boost" ? 2 : 0;
}

int vsync() {
    const std::string v = ec::get("nativeMenuFeatures", "vsync");
    return v == "off" ? 1 : v == "on" ? 2 : 0;
}

void set_reflex_mode(int mode) {
    static const char* const kNames[] = {"game", "on", "on-boost"};
    ec::set("nativeMenuFeatures", "reflexMode", ec::str(kNames[std::clamp(mode, 0, 2)]));
}

void set_vsync(int v) {
    static const char* const kNames[] = {"game", "off", "on"};
    ec::set("nativeMenuFeatures", "vsync", ec::str(kNames[std::clamp(v, 0, 2)]));
}

}  // namespace kc::encore
