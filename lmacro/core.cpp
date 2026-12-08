#include "core.h"
#include "arduino.h"
#include "settings.h"

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <mmsystem.h>

#include <cmath>

#pragma comment(lib, "winmm.lib")

namespace Core {

static LARGE_INTEGER g_freq{};

void Init() {
    QueryPerformanceFrequency(&g_freq);
    timeBeginPeriod(1);
}

void Shutdown() {
    timeEndPeriod(1);
}

void PreciseWaitMs(double ms) {
    if (ms <= 0.0) {
        return;
    }
    LARGE_INTEGER t0{};
    QueryPerformanceCounter(&t0);
    const double target = ms * static_cast<double>(g_freq.QuadPart) / 1000.0;
    for (;;) {
        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        if (static_cast<double>(now.QuadPart - t0.QuadPart) >= target) {
            break;
        }
    }
}

int Round(float v) {
    return static_cast<int>(v >= 0.0f ? std::floor(v + 0.5f) : std::ceil(v - 0.5f));
}

float ScreenMultiplier() {
    return -0.03f * (Settings::Sensitivity() * Settings::AdsSensitivity() * 3.0f)
        * (Settings::Fov() / 100.0f);
}

bool IsMouseDown(int button) {
    switch (button) {
    case 1: return (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
    case 2: return (GetAsyncKeyState(VK_MBUTTON) & 0x8000) != 0;
    case 3: return (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
    case 4: return (GetAsyncKeyState(VK_XBUTTON1) & 0x8000) != 0;
    case 5: return (GetAsyncKeyState(VK_XBUTTON2) & 0x8000) != 0;
    default: return false;
    }
}

bool IsCrouch() {
    return (GetAsyncKeyState(VK_LCONTROL) & 0x8000) != 0
        || (GetAsyncKeyState(VK_RCONTROL) & 0x8000) != 0;
}

bool IsFireDown() {
    return IsMouseDown(1);
}

bool IsAdsDown() {
    return IsMouseDown(3);
}

bool Smoothing(int steps, int totalX, int totalY) {
    if (steps <= 0 || !Arduino::IsConnected()) {
        return false;
    }
    return Arduino::Smoothing(steps, totalX, totalY);
}

} // namespace Core
