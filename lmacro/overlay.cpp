#include "overlay.h"

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <string>

namespace {

constexpr UINT kHideTimerId = 1;
constexpr UINT kDisplayMs = 1100;
constexpr int kOverlayW = 420;
constexpr int kOverlayH = 48;
constexpr int kOverlayAboveCenter = 200; // ekran ortasinin px uzerinde
constexpr wchar_t kClassName[] = L"lmacroStatusOverlay";

HWND g_hwnd = nullptr;
HFONT g_font = nullptr;
std::wstring g_text;

void PlaceOnPrimaryMonitorCenterUpper(HWND hwnd) {
    HMONITOR mon = MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi{ sizeof(mi) };
    if (!GetMonitorInfoW(mon, &mi)) {
        const int sw = GetSystemMetrics(SM_CXSCREEN);
        const int sh = GetSystemMetrics(SM_CYSCREEN);
        const int centerY = sh / 2;
        const int y = centerY - kOverlayAboveCenter - kOverlayH / 2;
        SetWindowPos(hwnd, HWND_TOPMOST, (sw - kOverlayW) / 2, y, kOverlayW, kOverlayH, SWP_NOACTIVATE);
        return;
    }
    const int x = mi.rcWork.left + (mi.rcWork.right - mi.rcWork.left - kOverlayW) / 2;
    const int centerY = (mi.rcWork.top + mi.rcWork.bottom) / 2;
    const int y = centerY - kOverlayAboveCenter - kOverlayH / 2;
    SetWindowPos(hwnd, HWND_TOPMOST, x, y, kOverlayW, kOverlayH, SWP_NOACTIVATE);
}

void RestoreForeground(HWND prev) {
    if (!prev || prev == g_hwnd || !IsWindow(prev)) {
        return;
    }
    const HWND console = GetConsoleWindow();
    if (prev == console) {
        return;
    }
    const DWORD fgThread = GetWindowThreadProcessId(prev, nullptr);
    const DWORD ourThread = GetCurrentThreadId();
    BOOL attached = FALSE;
    if (fgThread != ourThread) {
        attached = AttachThreadInput(ourThread, fgThread, TRUE);
    }
    SetForegroundWindow(prev);
    if (attached) {
        AttachThreadInput(ourThread, fgThread, FALSE);
    }
}

LRESULT CALLBACK OverlayWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_ACTIVATE:
        return 0;
    case WM_TIMER:
        if (wp == kHideTimerId) {
            KillTimer(hwnd, kHideTimerId);
            ShowWindow(hwnd, SW_HIDE);
            return 0;
        }
        break;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc{};
        GetClientRect(hwnd, &rc);
        FillRect(hdc, &rc, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        if (!g_text.empty()) {
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(255, 0, 0));
            HFONT old = static_cast<HFONT>(SelectObject(hdc, g_font ? g_font : GetStockObject(SYSTEM_FONT)));
            DrawTextW(hdc, g_text.c_str(), -1, &rc, DT_CENTER | DT_SINGLELINE | DT_VCENTER);
            if (old) {
                SelectObject(hdc, old);
            }
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

} // namespace

namespace Overlay {

bool Init() {
    if (g_hwnd) {
        return true;
    }

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = OverlayWndProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = kClassName;
    if (!RegisterClassExW(&wc)) {
        return false;
    }

    g_font = CreateFontW(
        -28, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

    g_hwnd = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE,
        kClassName,
        L"",
        WS_POPUP,
        0, 0, kOverlayW, kOverlayH,
        nullptr, nullptr, wc.hInstance, nullptr);
    if (!g_hwnd) {
        return false;
    }

    SetLayeredWindowAttributes(g_hwnd, RGB(0, 0, 0), 0, LWA_COLORKEY);
    PlaceOnPrimaryMonitorCenterUpper(g_hwnd);
    ShowWindow(g_hwnd, SW_HIDE);
    return true;
}

void Shutdown() {
    if (g_hwnd) {
        DestroyWindow(g_hwnd);
        g_hwnd = nullptr;
    }
    if (g_font) {
        DeleteObject(g_font);
        g_font = nullptr;
    }
    UnregisterClassW(kClassName, GetModuleHandleW(nullptr));
}

void FlashStatus(const char* gunAndScopeUtf8) {
    if (!g_hwnd || !gunAndScopeUtf8) {
        return;
    }

    int need = MultiByteToWideChar(CP_UTF8, 0, gunAndScopeUtf8, -1, nullptr, 0);
    if (need <= 0) {
        return;
    }
    g_text.resize(static_cast<size_t>(need));
    MultiByteToWideChar(CP_UTF8, 0, gunAndScopeUtf8, -1, g_text.data(), need);
    if (!g_text.empty() && g_text.back() == L'\0') {
        g_text.pop_back();
    }

    for (auto& ch : g_text) {
        if (ch == L'(') {
            ch = L'+';
        } else if (ch == L')') {
            ch = L' ';
        }
    }
    while (!g_text.empty() && g_text.back() == L' ') {
        g_text.pop_back();
    }

    const HWND prevFg = GetForegroundWindow();

    KillTimer(g_hwnd, kHideTimerId);
    PlaceOnPrimaryMonitorCenterUpper(g_hwnd);
    ShowWindow(g_hwnd, SW_SHOWNOACTIVATE);
    SetWindowPos(
        g_hwnd, HWND_TOPMOST, 0, 0, 0, 0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    InvalidateRect(g_hwnd, nullptr, FALSE);
    UpdateWindow(g_hwnd);
    SetTimer(g_hwnd, kHideTimerId, kDisplayMs, nullptr);

    RestoreForeground(prevFg);
}

} // namespace Overlay
