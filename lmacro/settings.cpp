#include "settings.h"
#include "config.h"

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <fstream>
#include <string>

namespace {

static float g_sensitivity = SENSITIVITY;
static float g_adsSensitivity = 0.8333f;
static float g_fov = FOV;
static std::string g_comPort;

std::wstring ConfigPath() {
    wchar_t path[MAX_PATH]{};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring dir(path);
    const auto pos = dir.find_last_of(L"\\/");
    if (pos != std::wstring::npos) {
        dir.resize(pos);
    }
    return dir + L"\\lmacro.config";
}

static std::string Trim(std::string s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n' || s.back() == ' ' || s.back() == '\t')) {
        s.pop_back();
    }
    size_t start = 0;
    while (start < s.size() && (s[start] == ' ' || s[start] == '\t')) {
        ++start;
    }
    return s.substr(start);
}

} // namespace

namespace Settings {

float Sensitivity() {
    return g_sensitivity;
}

float AdsSensitivity() {
    return g_adsSensitivity;
}

float Fov() {
    return g_fov;
}

const std::string& ComPort() {
    return g_comPort;
}

void SetComPort(const std::string& com) {
    g_comPort = com;
}

void Set(float sensitivity, float adsSensitivity, float fov) {
    if (sensitivity > 0.0f) {
        g_sensitivity = sensitivity;
    }
    if (adsSensitivity > 0.0f) {
        g_adsSensitivity = adsSensitivity;
    }
    if (fov > 0.0f && fov <= 179.0f) {
        g_fov = fov;
    }
}

bool Load() {
    const std::wstring path = ConfigPath();
    std::ifstream f(path);
    if (!f) {
        return false;
    }
    std::string line;
    while (std::getline(f, line)) {
        const auto eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        const std::string key = Trim(line.substr(0, eq));
        const std::string val = Trim(line.substr(eq + 1));
        try {
            if (key == "com_port") {
                g_comPort = val;
            } else if (key == "sensitivity") {
                const float v = std::stof(val);
                if (v > 0.0f) {
                    g_sensitivity = v;
                }
            } else if (key == "ads_sensitivity") {
                const float v = std::stof(val);
                if (v > 0.0f) {
                    g_adsSensitivity = v;
                }
            } else if (key == "fov") {
                const float v = std::stof(val);
                if (v > 0.0f && v <= 179.0f) {
                    g_fov = v;
                }
            }
        } catch (...) {
        }
    }
    return true;
}

void SaveCurrent() {
    const std::wstring path = ConfigPath();
    std::ofstream f(path, std::ios::trunc);
    if (!f) {
        return;
    }
    f << "com_port=" << g_comPort << "\n";
    f << "sensitivity=" << g_sensitivity << "\n";
    f << "ads_sensitivity=" << g_adsSensitivity << "\n";
    f << "fov=" << static_cast<int>(g_fov) << "\n";
}

void WriteDefaultConfigIfMissing() {
    const std::wstring path = ConfigPath();
    std::ifstream check(path);
    if (check) {
        return;
    }
    g_comPort = "COM3";
    SaveCurrent();
}

} // namespace Settings
