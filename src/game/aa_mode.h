#pragma once

// KCD1's anti-aliasing modes (r_AntialiasingMode; WHGame's name table at RVA 0x29D4570: NO AA, SMAA 1X, SMAA 1TX,
// SMAA 2TX, FXAA 1X, then three deprecated MSAA modes) and Clarity's choice between them, DLAA and DLSS.
//
// Compatibility: Clarity builds the motion vectors for DLSS and for RTX Encore at the engine's temporal resolve draw
// (CPostAA, PostAA.cfx), which only SMAA 1TX and SMAA 2TX run. So:
//   - DLAA / DLSS need a temporal mode underneath (they replace its resolve); with any other mode selected in the
//     game, Clarity switches the engine to SMAA 2TX while DLSS is on.
//   - Off, SMAA 1X and FXAA have no temporal pass: no game motion vectors, so RTX Encore falls back to its own
//     motion estimation, and the map/menu zero-vector fix stays off (it would otherwise freeze every frame).
namespace kc::aa {

enum Native { Off = 0, Smaa1x = 1, Smaa1tx = 2, Smaa2tx = 3, Fxaa = 4, kNativeCount = 5 };

const char* name(int mode);
bool temporal(int mode);  // SMAA 1TX / 2TX
// The mode the renderer uses (g_AntialiasingModeActive), -1 if unknown.
int active();
// Render thread, once per frame: requests the engine mode Clarity's selection needs (through the console, so the
// engine's own change callback runs). `dlss_output`: DLAA/DLSS on screen; `native`: the mode wanted otherwise
// (-1 = leave the game's). Returns the mode the game switched to on its own (its options menu), or -1.
int update(bool dlss_output, int native);

}  // namespace kc::aa
