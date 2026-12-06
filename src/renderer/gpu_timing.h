#pragma once
#include <d3d11.h>

#include <cstdint>

// GPU time per frame segment, from D3D11 timestamp queries (no CPU stall: results are read 4 frames late).
// Segments of one engine frame, measured between the points below on the immediate context:
//   scene: previous RT_EndFrame -> engine TAA draw (geometry, lighting, effects; the sub-rect when below native,
//          plus our sub-rect padding/clamp fills)
//   dlss:  TAA draw: our prepare pass + DLSS/DLAA evaluation + write-back (or the engine's own TAA)
//   post:  after the TAA draw -> RT_EndFrame (full-resolution post effects, interface, UI capture, overlay)
// Wall-clock segments: with a CPU-bound frame they include GPU idle time, so compare them together with
// gpu_busy_ms (the sum) and the CPU frame time.
//   fills: GPU time of our sub-rect fills (edge clamp / canary), summed per frame from a timestamp pair around each
//          fill. Part of "scene". Pairs are not serialising, so a fill overlapping engine work may read a little
//          high or low; the sum is the measure, not single fills.
namespace kc::gpu_timing {

enum class Point { TaaBegin, TaaEnd };

struct Stats {
    bool valid = false;
    float scene_ms = 0, dlss_ms = 0, post_ms = 0, frame_ms = 0;  // EMA over ~1 s
    float cpu_ms = 0;                                            // CPU time between RT_EndFrame calls
    float fill_ms = 0;                                           // EMA: sub-rect fills, summed per frame (in scene)
    float fill_count = 0;                                        // EMA: fills timed per frame
    uint64_t fill_overflow = 0;                                  // frames with more fills than the query pool
    uint64_t frames = 0;
};

void set_enabled(bool on);
bool enabled();
// Render thread, at the start of RT_EndFrame (closes the previous frame and opens the next).
void on_end_frame();
// Render thread, around the engine's TAA draw.
void mark(ID3D11DeviceContext* ctx, Point p);
// Render thread, around one sub-rect fill (canary / edge clamp) on the immediate context.
void fill_begin(ID3D11DeviceContext* ctx);
void fill_end(ID3D11DeviceContext* ctx);
const Stats& stats();

}  // namespace kc::gpu_timing
