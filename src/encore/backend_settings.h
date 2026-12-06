#pragma once
#include <vector>

#include "encore/encore_config.h"

namespace kc::encore {

// The rtx-encore.jsonc values that make RTX Encore an invisible frame-generation backend for KCD NativeFG (own_ui),
// or give it its own UI back (recovery), that differ from the file now (encore_config's current path). Encore reads
// them at its next start. Kept apart from backend.cpp so tests can run it on a real rtx-encore.jsonc.
std::vector<encore_config::Entry> backend_settings_changes(bool own_ui);

}  // namespace kc::encore
