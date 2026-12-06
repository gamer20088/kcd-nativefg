#include "core/nv_drs.h"

#include <windows.h>

#include <atomic>
#include <cstdio>
#include <cstring>
#include <memory>

#include "core/log.h"

// NVAPI without the SDK: nvapi64.dll exports only nvapi_QueryInterface; functions are looked up by their fixed IDs.
// Struct layouts follow nvapi.h (NVDRS_SETTING_V1, NVDRS_APPLICATION_V4/V3/V2); a wrong version is answered with
// NVAPI_INCOMPATIBLE_STRUCT_VERSION, never a misread.
namespace kc::nv_drs {
namespace {

using NvStatus = int;
constexpr NvStatus kOk = 0, kEndEnumeration = -7, kIncompatibleVersion = -9, kSettingNotFound = -160,
                   kExecutableNotFound = -166;

constexpr size_t kUnicode = 2048;  // NvAPI_UnicodeString: NvU16[2048]

#pragma pack(push, 8)
struct BinarySetting {
    uint32_t length;
    uint8_t data[4096];
};
struct DrsSetting {  // NVDRS_SETTING_V1
    uint32_t version;
    uint16_t name[kUnicode];
    uint32_t id;
    uint32_t type;      // 0 dword, 1 binary, 2 string, 3 wstring
    uint32_t location;  // 0 current profile, 1 global, 2 base, 3 default
    uint32_t is_current_predefined;
    uint32_t is_predefined_valid;
    union {
        uint32_t u32;
        BinarySetting binary;
        uint16_t wsz[kUnicode];
    } predefined;
    union {
        uint32_t u32;
        BinarySetting binary;
        uint16_t wsz[kUnicode];
    } current;
};
struct DrsProfile {  // NVDRS_PROFILE_V1
    uint32_t version;
    uint16_t name[kUnicode];
    uint32_t gpu_support;
    uint32_t is_predefined;
    uint32_t num_apps;
    uint32_t num_settings;
};
#pragma pack(pop)
static_assert(sizeof(DrsSetting) == 0x3020, "NVDRS_SETTING_V1 is 0x3020 bytes");

constexpr uint32_t make_version(size_t size, uint32_t v) { return uint32_t(size) | (v << 16); }

using QueryFn = void*(__cdecl*)(uint32_t);
using InitFn = NvStatus(__cdecl*)();
using CreateSessionFn = NvStatus(__cdecl*)(void**);
using DestroySessionFn = NvStatus(__cdecl*)(void*);
using LoadSettingsFn = NvStatus(__cdecl*)(void*);
using FindApplicationFn = NvStatus(__cdecl*)(void*, const uint16_t*, void**, void*);
using GetGlobalProfileFn = NvStatus(__cdecl*)(void*, void**);
using GetProfileInfoFn = NvStatus(__cdecl*)(void*, void*, DrsProfile*);
using EnumSettingsFn = NvStatus(__cdecl*)(void*, void*, uint32_t, uint32_t*, DrsSetting*);
using GetSettingFn = NvStatus(__cdecl*)(void*, void*, uint32_t, DrsSetting*);
using GetSettingNameFn = NvStatus(__cdecl*)(uint32_t, uint16_t*);

std::string narrow(const uint16_t* w) {
    std::string s;
    for (size_t i = 0; i < kUnicode && w[i]; ++i)
        s += w[i] < 128 ? char(w[i]) : '?';
    return s;
}

Setting convert(const DrsSetting& d) {
    Setting s;
    s.id = d.id;
    s.name = narrow(d.name);
    s.is_dword = d.type == 0;
    s.value = s.is_dword ? d.current.u32 : 0;
    s.predefined = s.is_dword ? d.predefined.u32 : 0;
    s.is_predefined_valid = d.is_predefined_valid != 0;
    s.is_current_predefined = d.is_current_predefined != 0;
    s.location = static_cast<Location>(d.location <= 3 ? d.location : 3);
    return s;
}

std::string hex(uint32_t v) {
    char b[16];
    snprintf(b, sizeof(b), "0x%08X", v);
    return b;
}

}  // namespace

Profile read(const wchar_t* exe) {
    Profile p;
    HMODULE nv = LoadLibraryW(L"nvapi64.dll");
    if (!nv) {
        p.error = "nvapi64.dll not found (no NVIDIA driver)";
        return p;
    }
    auto q = reinterpret_cast<QueryFn>(GetProcAddress(nv, "nvapi_QueryInterface"));
    auto fn = [&](uint32_t id) { return q ? q(id) : nullptr; };
    auto init = reinterpret_cast<InitFn>(fn(0x0150E828));
    auto create = reinterpret_cast<CreateSessionFn>(fn(0x0694D52E));
    auto destroy = reinterpret_cast<DestroySessionFn>(fn(0xDAD9CFF8));
    auto load = reinterpret_cast<LoadSettingsFn>(fn(0x375DBD6B));
    auto find_app = reinterpret_cast<FindApplicationFn>(fn(0xEEE566B2));
    auto global = reinterpret_cast<GetGlobalProfileFn>(fn(0x617BFF9F));
    auto info = reinterpret_cast<GetProfileInfoFn>(fn(0x61CD6FD6));
    auto enum_settings = reinterpret_cast<EnumSettingsFn>(fn(0xAE3039DA));
    auto get = reinterpret_cast<GetSettingFn>(fn(0x73BF8338));
    auto get_name = reinterpret_cast<GetSettingNameFn>(fn(0xD61CBE6E));
    if (!init || !create || !destroy || !load || !find_app || !global || !info || !enum_settings || !get ||
        !get_name) {
        p.error = "NVAPI DRS functions not available";
        return p;  // the module stays loaded: the driver's own D3D path has it loaded anyway
    }
    NvStatus st = init();
    void* session = nullptr;
    if (st != kOk || (st = create(&session)) != kOk || (st = load(session)) != kOk) {
        p.error = "NVAPI DRS session failed (" + std::to_string(st) + ")";
        if (session)
            destroy(session);
        return p;
    }

    // The application's profile. NVDRS_APPLICATION grew over versions: try the newest first.
    std::wstring w(exe);
    std::vector<uint16_t> name(kUnicode, 0);
    for (size_t i = 0; i < w.size() && i + 1 < kUnicode; ++i)
        name[i] = uint16_t(w[i]);
    auto app = std::make_unique<uint8_t[]>(32768);
    void* profile = nullptr;
    const size_t app_sizes[] = {4 + 4 + 4 * 4096 + 4 + 4096, 4 + 4 + 4 * 4096 + 4, 4 + 4 + 4 * 4096};
    st = kIncompatibleVersion;
    for (uint32_t i = 0; i < 3 && st == kIncompatibleVersion; ++i) {
        memset(app.get(), 0, 32768);
        const uint32_t v = make_version(app_sizes[i], 4 - i);
        memcpy(app.get(), &v, 4);
        st = find_app(session, name.data(), &profile, app.get());
    }
    if (st == kOk && profile) {
        auto pi = std::make_unique<DrsProfile>();
        memset(pi.get(), 0, sizeof(DrsProfile));
        pi->version = make_version(sizeof(DrsProfile), 1);
        if (info(session, profile, pi.get()) == kOk)
            p.profile_name = narrow(pi->name);
        auto s = std::make_unique<DrsSetting>();
        for (uint32_t i = 0; i < 512; ++i) {
            memset(s.get(), 0, sizeof(DrsSetting));
            s->version = make_version(sizeof(DrsSetting), 1);
            uint32_t count = 1;
            if (enum_settings(session, profile, i, &count, s.get()) != kOk || count == 0)
                break;
            Setting c = convert(*s);
            if (c.name.empty()) {
                std::vector<uint16_t> n(kUnicode, 0);
                if (get_name(c.id, n.data()) == kOk)
                    c.name = narrow(n.data());
            }
            bool seen = false;  // EnumSettings can list a setting more than once (per GPU)
            for (const Setting& o : p.own)
                seen |= o.id == c.id;
            if (!seen)
                p.own.push_back(c);
        }
    } else if (st != kExecutableNotFound) {
        p.error = "profile lookup failed (" + std::to_string(st) + ")";
    }

    // Effective value of each decoded setting: the application profile, else the global profile; GetSetting reports
    // where the value comes from. Not found anywhere: the driver default (left id 0 = unknown).
    void* global_profile = nullptr;
    global(session, &global_profile);
    auto effective = [&](uint32_t id, Setting* out) {
        auto s = std::make_unique<DrsSetting>();
        for (void* h : {profile, global_profile}) {
            if (!h)
                continue;
            memset(s.get(), 0, sizeof(DrsSetting));
            s->version = make_version(sizeof(DrsSetting), 1);
            const NvStatus r = get(session, h, id, s.get());
            if (r == kOk) {
                *out = convert(*s);
                if (out->name.empty()) {
                    std::vector<uint16_t> n(kUnicode, 0);
                    if (get_name(id, n.data()) == kOk)
                        out->name = narrow(n.data());
                }
                if (h == global_profile && out->location == Location::CurrentProfile)
                    out->location = Location::Global;
                return;
            }
            if (r != kSettingNotFound)
                return;
        }
    };
    effective(kVsyncMode, &p.vsync);
    effective(kVrrAppOverride, &p.vrr_app);
    effective(kVrrMode, &p.vrr_mode);
    effective(kFrameRateLimit, &p.frame_limit);
    effective(kPrerenderLimit, &p.prerender);
    destroy(session);
    p.read = true;
    return p;
}

namespace {
Profile g_profile;
std::atomic<bool> g_loaded{false};

const char* where(const Setting& s) {
    if (!s.id)
        return "driver default";
    static const char* const k[] = {"application profile", "global profile", "base profile", "driver default"};
    return k[int(s.location)];
}
}  // namespace

void load(const wchar_t* exe) {
    g_profile = read(exe);
    const Profile& p = g_profile;
    if (!p.read) {
        logf("driver: NVIDIA profile not read: %s", p.error.c_str());
    } else {
        logf("driver: NVIDIA profile \"%s\" (%zu settings), read only", p.profile_name.c_str(), p.own.size());
        logf("driver:   Vertical Sync %s (%s); G-SYNC %s (%s); G-SYNC application state %s (%s); max frame rate %u "
             "(%s)",
             p.vsync.id ? vsync_name(p.vsync.value).c_str() : "application setting", where(p.vsync),
             p.vrr_mode.id ? vrr_mode_name(p.vrr_mode.value).c_str() : "default", where(p.vrr_mode),
             p.vrr_app.id ? vrr_app_name(p.vrr_app.value).c_str() : "Allow", where(p.vrr_app),
             p.frame_limit.id ? (p.frame_limit.value & 0xFFFF) : 0u, where(p.frame_limit));
        for (const Setting& s : p.own)
            if (!s.is_current_predefined)
                logf("driver:   user setting 0x%08X \"%s\" = 0x%08X", s.id, s.name.c_str(), s.value);
    }
    g_loaded.store(true, std::memory_order_release);
}

const Profile* current() { return g_loaded.load(std::memory_order_acquire) ? &g_profile : nullptr; }

std::string vsync_name(uint32_t v) {
    switch (v) {
    case 0x60925292: return "Use the 3D application setting";
    case 0x08416747: return "Off";
    case 0x47814940: return "On";
    case 0x32610244: return "1/2 refresh rate";
    case 0x71271021: return "1/3 refresh rate";
    case 0x13245256: return "1/4 refresh rate";
    case 0x18888888: return "Fast";
    default: return hex(v);
    }
}

std::string vrr_app_name(uint32_t v) {
    switch (v) {
    case 0: return "Allow";
    case 1: return "Force off";
    case 2: return "Disallow";
    case 3: return "ULMB";
    case 4: return "Fixed refresh";
    default: return hex(v);
    }
}

std::string vrr_mode_name(uint32_t v) {
    switch (v) {
    case 0: return "Off";
    case 1: return "Full screen";
    case 2: return "Full screen and windowed";
    default: return hex(v);
    }
}

}  // namespace kc::nv_drs
