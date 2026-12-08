#include "app_state.h"

#include <atomic>

namespace {

std::atomic<bool> g_macroEnabled{ true };

} // namespace

namespace App {

bool IsMacroEnabled() {
    return g_macroEnabled.load(std::memory_order_relaxed);
}

void SetMacroEnabled(bool enabled) {
    g_macroEnabled.store(enabled, std::memory_order_relaxed);
}

} // namespace App
