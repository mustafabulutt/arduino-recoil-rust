#include "console_panel.h"
#include "weapons.h"

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace {

constexpr int kPadX = 2;
constexpr int kPanelRows = 3;
constexpr int kClearMarginRows = 10;
constexpr int kMaxLineBuf = 128;

HANDLE g_out = INVALID_HANDLE_VALUE;
constexpr WORD kWeaponNameColor = FOREGROUND_GREEN | FOREGROUND_INTENSITY;
constexpr WORD kPausedColor = FOREGROUND_RED | FOREGROUND_INTENSITY;

void EnsureConsole() {
    if (g_out == INVALID_HANDLE_VALUE) {
        g_out = GetStdHandle(STD_OUTPUT_HANDLE);
    }
}

void WriteAt(int x, int y, const char* text, WORD attr) {
    if (!text || x < 0 || y < 0) {
        return;
    }
    SetConsoleTextAttribute(g_out, attr);
    COORD pos{ static_cast<SHORT>(x), static_cast<SHORT>(y) };
    SetConsoleCursorPosition(g_out, pos);
    std::fputs(text, stdout);
}

void ClearRow(int y, int width, WORD attr) {
    if (y < 0 || width <= 0) {
        return;
    }
    COORD pos{ 0, static_cast<SHORT>(y) };
    DWORD written = 0;
    const DWORD count = static_cast<DWORD>(width);
    FillConsoleOutputCharacterA(g_out, ' ', count, pos, &written);
    FillConsoleOutputAttribute(g_out, attr, count, pos, &written);
}

void WriteBoxBorder(int boxLeft, int y, int innerW, char left, char fill, char right, WORD attr) {
    char line[kMaxLineBuf]{};
    if (innerW + 2 >= kMaxLineBuf) {
        return;
    }
    line[0] = left;
    for (int i = 0; i < innerW; ++i) {
        line[1 + i] = fill;
    }
    line[1 + innerW] = right;
    line[2 + innerW] = '\0';
    WriteAt(boxLeft, y, line, attr);
}

void ClearPanelArea(int panelTop, int consoleW, int consoleH, WORD attr) {
    const int y0 = (std::max)(0, panelTop - kClearMarginRows);
    const int y1 = (std::min)(consoleH - 1, panelTop + kPanelRows + kClearMarginRows);
    for (int row = y0; row <= y1; ++row) {
        ClearRow(row, consoleW, attr);
    }
}

void DrawPanel(const char* text, WORD textColor) {
    EnsureConsole();

    CONSOLE_SCREEN_BUFFER_INFO csbi{};
    if (!GetConsoleScreenBufferInfo(g_out, &csbi)) {
        return;
    }

    const int consoleW = csbi.srWindow.Right - csbi.srWindow.Left + 1;
    const int consoleH = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
    if (consoleW < 12 || consoleH < kPanelRows + 4 || !text) {
        return;
    }

    const int titleLen = static_cast<int>(std::strlen(text));
    const int innerW = titleLen + kPadX * 2;
    const int panelTop = (consoleH - kPanelRows) / 2;
    const int boxLeft = (consoleW - innerW - 2) / 2;
    const WORD normalAttr = csbi.wAttributes;

    ClearPanelArea(panelTop, consoleW, consoleH, normalAttr);

    const int boxTop = panelTop;
    WriteBoxBorder(boxLeft, boxTop, innerW, '+', '-', '+', normalAttr);

    const int textRow = boxTop + 1;
    WriteAt(boxLeft, textRow, "|", normalAttr);
    WriteAt(boxLeft + 1 + kPadX, textRow, text, textColor);
    const int tailX = boxLeft + 1 + innerW - kPadX;
    for (int x = boxLeft + 1 + kPadX + titleLen; x < tailX; ++x) {
        WriteAt(x, textRow, " ", normalAttr);
    }
    WriteAt(boxLeft + 1 + innerW, textRow, "|", normalAttr);

    WriteBoxBorder(boxLeft, boxTop + 2, innerW, '+', '-', '+', normalAttr);

    SetConsoleTextAttribute(g_out, normalAttr);
    COORD home{ 0, static_cast<SHORT>(csbi.srWindow.Bottom) };
    SetConsoleCursorPosition(g_out, home);
    std::fflush(stdout);
}

} // namespace

namespace ConsolePanel {

void Refresh() {
    DrawPanel(Weapons::ActiveWeaponName(), kWeaponNameColor);
}

void RefreshPaused() {
    DrawPanel("DURDURULDU", kPausedColor);
}

} // namespace ConsolePanel
