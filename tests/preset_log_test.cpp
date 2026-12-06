// Regression test for reading the DLSS SR model the runtime really runs (upscaler/preset_log.h).
// Lines: real ones from kcd_clarity.log (nvngx_dlss.dll 310.9.16), and the runtime's own format strings
// (found in the DLL) filled in for the refused / driver-override cases.
//   cl /std:c++20 /EHsc /I..\..\src ..\..\tests\preset_log_test.cpp
#include <cstdio>
#include <cstring>

#include "upscaler/preset_log.h"

static int g_fail;
#define CHECK(c, ...)                                   \
    do {                                                \
        if (!(c)) {                                     \
            printf("FAIL %s:%d: ", __FILE__, __LINE__); \
            printf(__VA_ARGS__);                        \
            printf("\n");                               \
            ++g_fail;                                   \
        }                                               \
    } while (0)

using kc::dlss::PresetLog;
using kc::dlss::parse_preset_line;

int main() {
    {  // Real: the transformer hint accepted.
        PresetLog p;
        CHECK(parse_preset_line("[2026-12-02 18:42:57] [tid:36516][NgxDltss::FillCreationParams::<lambda_cef418e50ae0bb979313"
                                "c68b3f92b7fd>::operator ():2763] Info: (Quality) Using App hint Preset K\n", &p),
              "hint line parsed");
        CHECK(!strcmp(p.running, "K") && !p.rejected && !p.overridden, "K accepted (got '%s')", p.running);
    }
    {  // Real: ray reconstruction lines are another feature and must not count.
        PresetLog p;
        CHECK(!parse_preset_line("[tid:36516][NgxRayReconstruction::FillCreationParams::<lambda_5bd3>::operator ():1733] "
                                 "Info: (DLAA) Using Default Overriden Preset Preset_D\n", &p),
              "ray reconstruction ignored");
        CHECK(!p.running[0], "nothing recorded");
    }
    {  // Format string: hint refused, runtime default used.
        PresetLog p;
        CHECK(parse_preset_line("[NgxDltss::FillCreationParams::<lambda>::operator ():2763] Info: (Quality) App hint "
                                "Preset E is not available, using title default Preset K", &p),
              "refused line parsed");
        CHECK(p.rejected && !strcmp(p.running, "K"), "refused E -> K (got '%s')", p.running);
    }
    {  // Format string: E accepted.
        PresetLog p;
        CHECK(parse_preset_line("[NgxDltss::FillCreationParams] Info: (Quality) Using App hint Preset E\r\n", &p), "E line");
        CHECK(!strcmp(p.running, "E") && !p.rejected, "E accepted (got '%s')", p.running);
    }
    {  // Format string: driver override (NVIDIA app); Preset_ prefix stripped.
        PresetLog p;
        CHECK(parse_preset_line("[NgxDltss::FillCreationParams] Info: (DLAA) Using DRS Overridden Preset Preset_L", &p),
              "DRS line");
        CHECK(p.overridden && !strcmp(p.running, "L"), "override L (got '%s')", p.running);
    }
    {  // Unrelated lines.
        PresetLog p;
        CHECK(!parse_preset_line("[NGXSecureLoadFeature:1499] app 876232C feature dlss snippet: version: 310.9.16", &p),
              "unrelated");
        CHECK(!parse_preset_line(nullptr, &p), "null");
    }
    printf(g_fail ? "preset_log_test: %d FAILED\n" : "preset_log_test: all checks passed\n", g_fail);
    return g_fail ? 1 : 0;
}
