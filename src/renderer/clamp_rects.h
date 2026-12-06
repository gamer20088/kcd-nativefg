#pragma once
#include <windows.h>

// The edge clamp's fill region (canary.cpp, ClampFill::run): the band bx x by beyond the sub-rect sw x sh of a
// mw x mh mip, minus the sub-rect itself, as at most two scissor rectangles. `bottom`: the sub-rect sits in the
// bottom-left corner (water reflection layout) instead of the top-left. tests/clamp_rects_test.cpp checks the
// coverage is exact.
namespace kc::canary {

inline UINT clamp_rects(UINT mh, UINT sw, UINT sh, UINT bx, UINT by, bool bottom, RECT out[2]) {
    UINT n = 0;
    const LONG y0 = bottom ? LONG(mh - by) : 0, y1 = bottom ? LONG(mh) : LONG(by);
    if (bx > sw)
        out[n++] = {LONG(sw), y0, LONG(bx), y1};  // right of the sub-rect, full band height
    if (by > sh)                                    // below (above, bottom layout) it, sub-rect width
        out[n++] = bottom ? RECT{0, LONG(mh - by), LONG(sw), LONG(mh - sh)} : RECT{0, LONG(sh), LONG(sw), LONG(by)};
    return n;
}

}  // namespace kc::canary
