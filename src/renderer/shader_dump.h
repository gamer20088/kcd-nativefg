#pragma once
#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cwchar>
#include <mutex>
#include <string>
#include <vector>

#include "core/log.h"

// Diagnostic, off unless [dlss] dump_shaders lists DXBC hashes (as the log prints them, e.g. "2a2a242e,1db8dafe"):
// when the game creates a listed pixel or compute shader, its bytecode is written once to
// kcd_clarity_shaders\<ps|cs>_<hash>.dxbc next to the DLL, for offline disassembly (which edge-clamp consumers
// sample how far outside the sub-rect). Changes no rendering.
namespace kc::shader_dump {
struct State {
    std::mutex mutex;
    std::wstring dir;
    std::vector<uint32_t> wanted;  // set before the hooks, read-only afterwards
    std::vector<uint32_t> written;
};
inline State& state() {
    static State s;
    return s;
}

// Parses "2a2a242e, 1db8dafe ..." (hex, any separators), at most 32 hashes.
inline std::vector<uint32_t> parse(const wchar_t* list) {
    std::vector<uint32_t> v;
    while (list && *list && v.size() < 32) {
        wchar_t* end = nullptr;
        const unsigned long h = std::wcstoul(list, &end, 16);
        if (end == list) {
            ++list;
            continue;
        }
        if (h)
            v.push_back(uint32_t(h));
        list = end;
    }
    return v;
}

inline void configure(const std::wstring& mod_dir, const wchar_t* list) {
    State& s = state();
    s.wanted = parse(list);
    s.dir = mod_dir + L"kcd_clarity_shaders\\";
    if (!s.wanted.empty())
        logf("shader_dump: %zu hashes listed, writing to kcd_clarity_shaders", s.wanted.size());
}

inline void on_create(bool compute, uint32_t hash, const void* code, SIZE_T size) {
    State& s = state();
    if (s.wanted.empty() || !hash || !code)
        return;
    bool listed = false;
    for (uint32_t w : s.wanted)
        listed |= w == hash;
    if (!listed)
        return;
    std::lock_guard lock(s.mutex);
    for (uint32_t w : s.written)
        if (w == hash)
            return;
    s.written.push_back(hash);
    CreateDirectoryW(s.dir.c_str(), nullptr);
    wchar_t name[32];
    swprintf(name, 32, L"%ls_%08x.dxbc", compute ? L"cs" : L"ps", hash);
    FILE* f = nullptr;
    if (_wfopen_s(&f, (s.dir + name).c_str(), L"wb") == 0 && f) {
        fwrite(code, 1, size, f);
        fclose(f);
        logf("shader_dump: wrote %s %08x (%zu bytes)", compute ? "cs" : "ps", hash, size_t(size));
    } else {
        logf("shader_dump: could not write %s %08x", compute ? "cs" : "ps", hash);
    }
}
}  // namespace kc::shader_dump
