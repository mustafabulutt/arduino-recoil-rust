#include "arduino.h"

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <initguid.h>
#include <ntddser.h>
#include <setupapi.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#pragma comment(lib, "setupapi.lib")

namespace {

HANDLE g_serial = INVALID_HANDLE_VALUE;
LARGE_INTEGER g_qpf{};

constexpr int kSubsteps = 40;

void WriteCmd(const char* cmd) {
    if (g_serial == INVALID_HANDLE_VALUE) {
        return;
    }
    DWORD written = 0;
    WriteFile(g_serial, cmd, static_cast<DWORD>(strlen(cmd)), &written, nullptr);
}

bool ShouldAbortSpray() {
    return !(GetAsyncKeyState(VK_LBUTTON) & 0x8000) || !(GetAsyncKeyState(VK_RBUTTON) & 0x8000);
}

void WaitUntilQpc(LONGLONG deadline) {
    LARGE_INTEGER now{};
    while (true) {
        QueryPerformanceCounter(&now);
        if (now.QuadPart >= deadline) {
            return;
        }
        if (deadline - now.QuadPart > g_qpf.QuadPart / 3333) {
            Sleep(0);
        }
    }
}

} // namespace

namespace Arduino {

std::vector<std::string> ListComPorts() {
    std::vector<std::string> ports;
    HDEVINFO dev = SetupDiGetClassDevsA(
        &GUID_DEVINTERFACE_COMPORT, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (dev == INVALID_HANDLE_VALUE) {
        return ports;
    }

    SP_DEVICE_INTERFACE_DATA iface{ sizeof(iface) };
    for (DWORD idx = 0; SetupDiEnumDeviceInterfaces(dev, nullptr, &GUID_DEVINTERFACE_COMPORT, idx, &iface); ++idx) {
        DWORD need = 0;
        SetupDiGetDeviceInterfaceDetailA(dev, &iface, nullptr, 0, &need, nullptr);
        auto* detail = static_cast<PSP_DEVICE_INTERFACE_DETAIL_DATA_A>(malloc(need));
        if (!detail) {
            continue;
        }
        detail->cbSize = sizeof(*detail);
        SP_DEVINFO_DATA devInfo{ sizeof(devInfo) };
        if (SetupDiGetDeviceInterfaceDetailA(dev, &iface, detail, need, nullptr, &devInfo)) {
            char friendly[256]{};
            if (SetupDiGetDeviceRegistryPropertyA(
                    dev, &devInfo, SPDRP_FRIENDLYNAME, nullptr,
                    reinterpret_cast<PBYTE>(friendly), sizeof(friendly), nullptr)) {
                const std::string s = friendly;
                const auto p1 = s.find("(COM");
                if (p1 != std::string::npos) {
                    const auto p2 = s.find(')', p1);
                    const std::string com = s.substr(p1 + 1, p2 - p1 - 1);
                    if (_stricmp(com.c_str(), "COM1") != 0) {
                        ports.push_back(com);
                    }
                }
            }
        }
        free(detail);
    }
    SetupDiDestroyDeviceInfoList(dev);

    std::sort(ports.begin(), ports.end());
    ports.erase(std::unique(ports.begin(), ports.end()), ports.end());
    return ports;
}

bool IsConnected() {
    return g_serial != INVALID_HANDLE_VALUE;
}

bool Connect(const std::string& comPort) {
    Disconnect();
    QueryPerformanceFrequency(&g_qpf);

    const std::string path = R"(\\.\)" + comPort;
    g_serial = CreateFileA(
        path.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (g_serial == INVALID_HANDLE_VALUE) {
        return false;
    }

    DCB dcb{ sizeof(dcb) };
    if (!GetCommState(g_serial, &dcb)) {
        Disconnect();
        return false;
    }
    dcb.BaudRate = CBR_115200;
    dcb.ByteSize = 8;
    dcb.Parity = NOPARITY;
    dcb.StopBits = ONESTOPBIT;
    if (!SetCommState(g_serial, &dcb)) {
        Disconnect();
        return false;
    }

    WriteCmd("ENABLE\n");
    return true;
}

void Disconnect() {
    if (g_serial != INVALID_HANDLE_VALUE) {
        WriteCmd("DISABLE\n");
        CloseHandle(g_serial);
        g_serial = INVALID_HANDLE_VALUE;
    }
}

void SendMove(int dx, int dy) {
    if (dx == 0 && dy == 0) {
        return;
    }
    char buf[32];
    const int len = sprintf_s(buf, "M,%d,%d\n", dx, dy);
    if (len > 0) {
        WriteCmd(buf);
    }
}

void ClearBuffer() {
    if (g_serial == INVALID_HANDLE_VALUE) {
        return;
    }
    WriteCmd("C\n");
    PurgeComm(g_serial, PURGE_TXABORT | PURGE_TXCLEAR);
}

bool Smoothing(int durationMs, int totalX, int totalY) {
    if (g_serial == INVALID_HANDLE_VALUE || durationMs <= 0) {
        return false;
    }

    const int steps = (std::min)(kSubsteps, (std::max)(1, durationMs));
    const long double intervalQpc =
        static_cast<long double>(durationMs) * static_cast<long double>(g_qpf.QuadPart)
        / 1000.0L / static_cast<long double>(steps);
    const long double ix = static_cast<long double>(totalX) / steps;
    const long double iy = static_cast<long double>(totalY) / steps;
    long double accX = 0;
    long double accY = 0;

    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);
    long double nextDeadline = static_cast<long double>(now.QuadPart) + intervalQpc;

    for (int i = 0; i < steps; ++i) {
        if (ShouldAbortSpray()) {
            ClearBuffer();
            return false;
        }

        WaitUntilQpc(static_cast<LONGLONG>(nextDeadline));
        nextDeadline += intervalQpc;

        accX += ix;
        accY += iy;
        int mx = static_cast<int>(lround(accX));
        int my = static_cast<int>(lround(accY));
        accX -= mx;
        accY -= my;

        SendMove(mx, my);
    }

    return true;
}

} // namespace Arduino
