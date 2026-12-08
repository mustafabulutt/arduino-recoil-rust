// Mouse5 basili + scroll = silah
// Mouse4 tek bas = Holo / Iron | Mouse4 basili + scroll = durbun menusu
// Hook icinde agir is yok — ana dongude islenir (fare takilmasi onlenir).

#include "input.h"
#include "app_state.h"
#include "console_panel.h"
#include "overlay.h"
#include "weapons.h"

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <Windowsx.h>

#include <atomic>
#include <cstdio>

namespace {

static HHOOK g_mouseHook = nullptr;
static std::atomic<int> g_pendingWheelDelta{ 0 };
static std::atomic<int> g_pendingScopeDelta{ 0 };
static std::atomic<bool> g_pendingScopeToggle{ false };
static std::atomic<bool> g_scopeBtnHeld{ false };
static std::atomic<bool> g_scopeScrolledWhileHeld{ false };

static LRESULT CALLBACK LowLevelMouseProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode < 0) {
        return CallNextHookEx(g_mouseHook, nCode, wParam, lParam);
    }
    if (nCode != HC_ACTION) {
        return CallNextHookEx(g_mouseHook, nCode, wParam, lParam);
    }

    const auto* msll = reinterpret_cast<MSLLHOOKSTRUCT*>(lParam);

    if (wParam == WM_XBUTTONDOWN || wParam == WM_XBUTTONUP) {
        if (GET_XBUTTON_WPARAM(msll->mouseData) == XBUTTON1) {
            if (wParam == WM_XBUTTONDOWN) {
                g_scopeBtnHeld.store(true, std::memory_order_release);
                g_scopeScrolledWhileHeld.store(false, std::memory_order_release);
            } else {
                if (g_scopeBtnHeld.load(std::memory_order_acquire)
                    && !g_scopeScrolledWhileHeld.load(std::memory_order_acquire)) {
                    g_pendingScopeToggle.store(true, std::memory_order_release);
                }
                g_scopeBtnHeld.store(false, std::memory_order_release);
            }
        }
        return CallNextHookEx(g_mouseHook, nCode, wParam, lParam);
    }

    if (wParam == WM_MOUSEWHEEL) {
        const short delta = static_cast<short>(HIWORD(msll->mouseData));
        if (delta != 0) {
            if (GetAsyncKeyState(VK_XBUTTON2) & 0x8000) {
                g_pendingWheelDelta.store(delta, std::memory_order_release);
                return 1;
            }
            if (GetAsyncKeyState(VK_XBUTTON1) & 0x8000) {
                g_scopeScrolledWhileHeld.store(true, std::memory_order_release);
                g_pendingScopeDelta.store(delta, std::memory_order_release);
                return 1;
            }
        }
    }
    return CallNextHookEx(g_mouseHook, nCode, wParam, lParam);
}

} // namespace

namespace Input {

void PrintActiveStatus() {
    if (App::IsMacroEnabled()) {
        ConsolePanel::Refresh();
    } else {
        ConsolePanel::RefreshPaused();
    }
}

bool StartMouseHook() {
    if (g_mouseHook) {
        return true;
    }
    g_pendingWheelDelta.store(0, std::memory_order_release);
    g_pendingScopeDelta.store(0, std::memory_order_release);
    g_pendingScopeToggle.store(false, std::memory_order_release);
    g_scopeBtnHeld.store(false, std::memory_order_release);
    g_scopeScrolledWhileHeld.store(false, std::memory_order_release);
    g_mouseHook = SetWindowsHookExW(WH_MOUSE_LL, LowLevelMouseProc, GetModuleHandleW(nullptr), 0);
    return g_mouseHook != nullptr;
}

void StopMouseHook() {
    if (g_mouseHook) {
        UnhookWindowsHookEx(g_mouseHook);
        g_mouseHook = nullptr;
    }
    g_pendingWheelDelta.store(0, std::memory_order_release);
    g_pendingScopeDelta.store(0, std::memory_order_release);
    g_pendingScopeToggle.store(false, std::memory_order_release);
    g_scopeBtnHeld.store(false, std::memory_order_release);
    g_scopeScrolledWhileHeld.store(false, std::memory_order_release);
}

void PumpMessages() {
    MSG msg{};
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
}

void ProcessPending() {
    const int delta = g_pendingWheelDelta.exchange(0, std::memory_order_acq_rel);
    if (delta != 0) {
        Weapons::CycleWeaponMenu(delta);
        if (App::IsMacroEnabled()) {
            Overlay::FlashStatus(Weapons::ActiveWeaponName());
        }
        PrintActiveStatus();
    }

    const int scopeDelta = g_pendingScopeDelta.exchange(0, std::memory_order_acq_rel);
    if (scopeDelta != 0) {
        Weapons::CycleScopeMenu(scopeDelta);
        if (App::IsMacroEnabled()) {
            Overlay::FlashStatus(Weapons::ActiveWeaponName());
        }
        PrintActiveStatus();
    }

    if (g_pendingScopeToggle.exchange(false, std::memory_order_acq_rel)) {
        Weapons::ToggleHoloIron();
        if (App::IsMacroEnabled()) {
            Overlay::FlashStatus(Weapons::ActiveWeaponName());
        }
        PrintActiveStatus();
    }
}

} // namespace Input
