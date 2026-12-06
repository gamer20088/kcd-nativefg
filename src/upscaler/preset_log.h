#pragma once
#include <cstring>

// The DLSS SR model the runtime actually picked, from its creation log (NgxDltss lines; NgxRayReconstruction lines
// are a different feature). Formats in nvngx_dlss.dll 310.9.16:
//   "(%s) Using App hint Preset %s", "(%s) App hint Preset %s is not available, using title default Preset %s",
//   "(%s) Using DRS Overridden Preset %s", "(%s) Using Default Overriden Preset %s"
// Header-only so tests/preset_log_test.cpp checks it against real lines.
namespace kc::dlss {

struct PresetLog {
    char running[8] = {};  // letter, e.g. "K"
    bool rejected = false;
    bool overridden = false;
};

// Updates *out from one NGX log line; false if the line says nothing about the SR preset.
inline bool parse_preset_line(const char* m, PresetLog* out) {
    if (!m || !strstr(m, "NgxDltss"))
        return false;
    static const char kRefused[] = "is not available, using title default Preset ";
    static const char kHint[] = "Using App hint Preset ";
    static const char kDrs[] = "Using DRS Overridden Preset ";
    static const char kDefault[] = "Using Default Overriden Preset ";
    const char* used = nullptr;
    if (const char* a = strstr(m, kRefused)) {
        out->rejected = true;
        used = a + sizeof(kRefused) - 1;
    } else if (const char* b = strstr(m, kHint)) {
        used = b + sizeof(kHint) - 1;
    } else if (const char* c = strstr(m, kDrs)) {
        out->overridden = true;
        used = c + sizeof(kDrs) - 1;
    } else if (const char* d = strstr(m, kDefault)) {
        used = d + sizeof(kDefault) - 1;
    }
    if (!used)
        return false;
    if (!strncmp(used, "Preset_", 7))
        used += 7;
    size_t n = 0;
    while (n + 1 < sizeof(out->running) && used[n] && used[n] != ' ' && used[n] != '\n' && used[n] != '\r')
        ++n;
    memcpy(out->running, used, n);
    out->running[n] = 0;
    return n > 0;
}

}  // namespace kc::dlss
