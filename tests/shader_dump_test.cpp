// Test of the [dlss] dump_shaders diagnostic: list parsing, only listed hashes written, each once.
// x64 developer prompt, from build\test:
//   cl /nologo /W4 /std:c++20 /EHsc /MT /DNOMINMAX /DWIN32_LEAN_AND_MEAN /I..\..\src ..\..\tests\shader_dump_test.cpp
#include "renderer/shader_dump.h"

#include <cstdarg>

namespace kc {
static int g_logs;
void logf(const char*, ...) { ++g_logs; }
}  // namespace kc

static int g_fail;
#define CHECK(c, msg)                         \
    do {                                      \
        if (!(c)) {                           \
            printf("FAIL line %d: %s\n", __LINE__, msg); \
            ++g_fail;                         \
        }                                     \
    } while (0)

static long file_size(const std::wstring& p) {
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"rb") || !f)
        return -1;
    fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    fclose(f);
    return n;
}

int main() {
    using namespace kc::shader_dump;
    auto v = parse(L"2a2a242e,1db8dafe  CAB46041;x 010972dd");
    CHECK(v.size() == 4 && v[0] == 0x2a2a242e && v[2] == 0xcab46041 && v[3] == 0x010972dd, "parse");
    CHECK(parse(L"").empty() && parse(nullptr).empty(), "empty list");

    wchar_t tmp[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    const std::wstring dir = std::wstring(tmp) + L"kc_shader_dump_test\\";
    CreateDirectoryW(dir.c_str(), nullptr);
    const std::wstring out = dir + L"kcd_clarity_shaders\\";
    DeleteFileW((out + L"ps_2a2a242e.dxbc").c_str());
    DeleteFileW((out + L"cs_1db8dafe.dxbc").c_str());
    DeleteFileW((out + L"ps_11111111.dxbc").c_str());

    configure(dir, L"2a2a242e,1db8dafe");
    const char code[40] = "DXBC";
    on_create(false, 0x2a2a242e, code, sizeof(code));
    on_create(false, 0x2a2a242e, code, 8);  // second creation: not rewritten
    on_create(true, 0x1db8dafe, code, 20);
    on_create(false, 0x11111111, code, sizeof(code));  // not listed
    CHECK(file_size(out + L"ps_2a2a242e.dxbc") == 40, "listed ps written once, full size");
    CHECK(file_size(out + L"cs_1db8dafe.dxbc") == 20, "listed cs written");
    CHECK(file_size(out + L"ps_11111111.dxbc") < 0, "unlisted not written");

    state().wanted.clear();  // off: nothing happens
    on_create(false, 0x11111111, code, sizeof(code));
    CHECK(file_size(out + L"ps_11111111.dxbc") < 0, "off writes nothing");

    printf(g_fail ? "shader_dump_test: %d FAILED\n" : "shader_dump_test: all checks passed\n", g_fail);
    return g_fail ? 1 : 0;
}
