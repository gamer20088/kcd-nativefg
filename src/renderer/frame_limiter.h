#pragma once

// Frame limiter for KCD1 with RTX Encore. RTX Encore's own Reflex limit only rewrites the frame limit of the game's
// slReflexSetOptions calls ("[REFLEX-CAP] replay"); KCD1 (DirectX 11, no Reflex integration) never makes one, and
// Encore adds no CPU-wait fallback (its MENU-AND-OVERLAY.md), so its limit has no effect here.
//
// This one waits on the render thread at the end of each rendered frame, just before the frame is presented
// (CD3D9Renderer::RT_EndFrame), with a high-resolution waitable timer and a short spin for the last ~0.3 ms.
// One control: the limit is the frame rate on screen. Frame generation off: rendered frames per second. On: presented
// frames per second, so rendering is limited to limit / the multiplier DLSS-G is actually running (it follows
// multiplier changes and dynamic frame generation live). Late frames are not caught up (no bursts after a hitch).
namespace kc::frame_limiter {

void configure(int fps);  // 0 = off
int fps();
// Render thread, once per rendered frame, before Present. `fg_factor`: presented frames per rendered frame now.
void wait(unsigned fg_factor);
// The rendered-frame limit in force (0 = off).
float rendered_limit();

}  // namespace kc::frame_limiter
