// Read-only probe of the NVIDIA driver profile for KingdomCome.exe (nv_drs.cpp): prints what the driver applies.
// Changes nothing. x64 developer prompt, from build\test:
//   cl /nologo /W4 /std:c++20 /EHsc /MT /DNOMINMAX /DWIN32_LEAN_AND_MEAN /I..\..\src ..\..\tests\nv_drs_probe.cpp
//      ..\..\src\core\nv_drs.cpp
#include "core/nv_drs.h"

#include <cstdarg>
#include <cstdio>

namespace kc {
void logf(const char* fmt, ...) {
    va_list a;
    va_start(a, fmt);
    printf("  log: ");
    vprintf(fmt, a);
    printf("\n");
    va_end(a);
}
}  // namespace kc

using namespace kc::nv_drs;

static const char* where(Location l) {
    static const char* const k[] = {"application profile", "global profile", "base profile", "driver default"};
    return k[int(l)];
}

static void show(const char* what, const Setting& s, std::string (*decode)(uint32_t)) {
    if (!s.id) {
        printf("  %-22s not set anywhere (driver default)\n", what);
        return;
    }
    printf("  %-22s %s = 0x%08X (%s) from the %s%s  [driver name: \"%s\"]\n", what, decode ? decode(s.value).c_str() : "",
           s.value, decode ? "decoded" : "raw", where(s.location), s.is_current_predefined ? ", NVIDIA predefined" : "",
           s.name.c_str());
}

int main(int argc, char** argv) {
    const wchar_t* exe = L"KingdomCome.exe";
    std::wstring arg;
    if (argc > 1) {
        for (const char* c = argv[1]; *c; ++c)
            arg += wchar_t(*c);
        exe = arg.c_str();
    }
    const Profile p = read(exe);
    if (!p.read) {
        printf("nv_drs_probe: not read: %s\n", p.error.c_str());
        return 1;
    }
    printf("profile: \"%s\", %zu settings stored in it\n", p.profile_name.c_str(), p.own.size());
    for (const Setting& s : p.own)
        printf("  0x%08X %-48s %s 0x%08X%s\n", s.id, s.name.c_str(), s.is_dword ? "dword" : "other", s.value,
               s.is_current_predefined ? " (predefined)" : " (user)");
    printf("effective:\n");
    show("Vertical sync", p.vsync, vsync_name);
    show("G-SYNC app state", p.vrr_app, vrr_app_name);
    show("G-SYNC mode", p.vrr_mode, vrr_mode_name);
    show("Max frame rate", p.frame_limit, nullptr);
    show("Pre-rendered frames", p.prerender, nullptr);

    // The DLL's path: load() logs and publishes; current() is null before.
    int fail = 0;
    if (current()) {
        printf("FAIL: current() before load\n");
        ++fail;
    }
    load(exe);
    const Profile* c = current();
    if (!c || !c->read || c->vsync.value != p.vsync.value || c->own.size() != p.own.size()) {
        printf("FAIL: load() differs from read()\n");
        ++fail;
    }
    for (size_t i = 0; c && i < c->own.size(); ++i)
        for (size_t j = i + 1; j < c->own.size(); ++j)
            if (c->own[i].id == c->own[j].id) {
                printf("FAIL: setting 0x%08X listed twice\n", c->own[i].id);
                ++fail;
            }
    if (vsync_name(0x47814940) != "On" || vrr_mode_name(1) != "Full screen" || vsync_name(0x12345678) != "0x12345678") {
        printf("FAIL: value names\n");
        ++fail;
    }
    printf(fail ? "nv_drs_probe: %d FAILED\n" : "nv_drs_probe: all checks passed (read only)\n", fail);
    return fail ? 1 : 0;
}
