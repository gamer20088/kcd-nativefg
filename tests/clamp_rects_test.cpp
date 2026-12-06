// Exactness of the edge clamp's split fill (renderer/clamp_rects.h): the rectangles must cover exactly the pixels
// the former single scissor rectangle covered minus the sub-rect (where its pixel shader discarded), with no overlap.
//   cl /std:c++20 /EHsc /I..\..\src ..\..\tests\clamp_rects_test.cpp
#include <cstdio>
#include <vector>

#include "renderer/clamp_rects.h"

int main() {
    int fail = 0;
    long long cases = 0, saved = 0, total = 0;
    for (UINT mw = 1; mw <= 24; ++mw)
        for (UINT mh = 1; mh <= 18; ++mh)
            for (UINT sw = 1; sw <= mw; ++sw)
                for (UINT sh = 1; sh <= mh; ++sh)
                    for (UINT bx = sw; bx <= mw; bx += 3)
                        for (UINT by = sh; by <= mh; by += 2)
                            for (int bottom = 0; bottom < 2; ++bottom) {
                                ++cases;
                                RECT r[2];
                                const UINT n = kc::canary::clamp_rects(mh, sw, sh, bx, by, bottom != 0, r);
                                const UINT top = bottom ? mh - sh : 0;
                                const LONG oy0 = bottom ? LONG(mh - by) : 0, oy1 = bottom ? LONG(mh) : LONG(by);
                                for (UINT y = 0; y < mh; ++y)
                                    for (UINT x = 0; x < mw; ++x) {
                                        const bool in_old = LONG(x) < LONG(bx) && LONG(y) >= oy0 && LONG(y) < oy1;
                                        const bool in_sub = x < sw && y >= top && y < top + sh;
                                        const bool want = in_old && !in_sub;
                                        int hits = 0;
                                        for (UINT i = 0; i < n; ++i)
                                            hits += LONG(x) >= r[i].left && LONG(x) < r[i].right &&
                                                    LONG(y) >= r[i].top && LONG(y) < r[i].bottom;
                                        if (hits != (want ? 1 : 0)) {
                                            if (fail++ < 10)
                                                printf("FAIL mip %ux%u sub %ux%u band %ux%u bottom %d at (%u,%u): %d hits\n",
                                                       mw, mh, sw, sh, bx, by, bottom, x, y, hits);
                                        }
                                        total += in_old;
                                        saved += in_old && in_sub;
                                    }
                            }
    printf(fail ? "clamp_rects_test: %d FAILED\n" : "clamp_rects_test: all checks passed (%lld cases)\n", fail ? fail : (int)cases);
    if (!fail) printf("  pixel shader invocations avoided: %.1f%% of the former scissor area\n", 100.0 * saved / total);
    return fail ? 1 : 0;
}
