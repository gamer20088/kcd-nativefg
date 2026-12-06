#pragma once
#include <cstdint>
#include <string>
#include <vector>

// Read-only view of the NVIDIA driver profile (DRS) that applies to this executable: the settings an NVIDIA
// Control Panel / Profile Inspector / G-SYNC tool override sets for it. Uses NVAPI's DRS read calls only
// (CreateSession, LoadSettings, FindApplicationByName, EnumSettings, GetSetting, GetSettingNameFromId); never
// SetSetting or SaveSettings, so it cannot change the driver configuration.
//
// Read once at start, on the init thread: driver profile changes apply to a process at its start anyway, so this is
// what governs the running session. Setting names come from the driver itself, so a wrong ID guess cannot show a
// wrong label.
namespace kc::nv_drs {

enum class Location { CurrentProfile = 0, Global = 1, Base = 2, Default = 3 };

struct Setting {
    uint32_t id = 0;
    std::string name;  // from the driver (NvAPI_DRS_GetSettingNameFromId); empty if it has none
    bool is_dword = true;
    uint32_t value = 0;     // current value (dword settings)
    uint32_t predefined = 0;  // NVIDIA's own value for this profile, if is_predefined_valid
    bool is_predefined_valid = false;
    bool is_current_predefined = false;  // the value is NVIDIA's, not a user change
    Location location = Location::Default;
};

// Settings the menu decodes (IDs from NVIDIA's NvApiDriverSettings.h).
constexpr uint32_t kVsyncMode = 0x00A879CF;     // Vertical sync
constexpr uint32_t kVrrAppOverride = 0x10A879CF;  // G-SYNC application state (per application)
constexpr uint32_t kVrrMode = 0x1194F158;       // G-SYNC mode (global: off / full screen / full screen and windowed)
constexpr uint32_t kFrameRateLimit = 0x10835002;  // Max frame rate (FPS, 0 = off; upper bits are flags)
constexpr uint32_t kPrerenderLimit = 0x007BA09E;  // Max pre-rendered frames (Low latency mode)

struct Profile {
    bool read = false;         // NVAPI present and the session loaded
    std::string error;         // why not, if !read
    std::string profile_name;  // the profile KingdomCome.exe belongs to ("" = global only)
    std::vector<Setting> own;  // settings stored in that profile (user-set or predefined)
    // Effective values (profile, else global, else driver default) of the decoded settings; id 0 = not readable.
    Setting vsync, vrr_app, vrr_mode, frame_limit, prerender;
};

// Reads the profile for `exe` (file name, e.g. "KingdomCome.exe"). Thread: any but the render thread (tens of ms).
Profile read(const wchar_t* exe);

// The running game's profile, read once by the init thread (load) and logged; the menu reads it with current(),
// which returns nullptr until it is loaded.
void load(const wchar_t* exe);
const Profile* current();

// Decoded value names for the menu and log; "0x…" for values this table does not know.
std::string vsync_name(uint32_t v);
std::string vrr_app_name(uint32_t v);
std::string vrr_mode_name(uint32_t v);
}  // namespace kc::nv_drs
