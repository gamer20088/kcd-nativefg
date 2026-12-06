#pragma once
#include <dxgi.h>

namespace kc::overlay {
// Called from the Present hook on the render thread (before the real Present).
void begin_frame();
bool visible();
void on_present(IDXGISwapChain* swapchain);
// RT_EndFrame, after hudless::on_end_frame: draws into the frame's final image (works under Encore's present route).
void on_end_frame();
// Called before the real ResizeBuffers: drops our reference to the back buffer.
void on_resize_begin();
}
