#include "app_state.h"
#include "core.h"
#include "arduino.h"
#include "input.h"
#include "console_panel.h"
#include "overlay.h"
#include "settings.h"
#include "weapons.h"

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <atomic>
#include <cstdio>
#include <string>
#include <thread>

namespace {

static std::atomic<bool> g_appRunning{ true };

static void SprayWorkerThread() {
    while (g_appRunning.load(std::memory_order_relaxed)) {
        if (App::IsMacroEnabled() && Core::IsAdsDown() && Core::IsFireDown()) {
            Weapons::RunSpray();
            while (g_appRunning.load(std::memory_order_relaxed)
                && App::IsMacroEnabled()
                && Core::IsAdsDown() && Core::IsFireDown()) {
                Sleep(0);
            }
        } else {
            Sleep(1);
        }
    }
}

static void PrintConfigHint() {
    wchar_t path[MAX_PATH]{};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring dir(path);
    const auto pos = dir.find_last_of(L"\\/");
    if (pos != std::wstring::npos) {
        dir.resize(pos);
    }
    printf("Ayarlar: %ls\\lmacro.config\n", dir.c_str());
    printf("  com_port=COM3\n");
    printf("  sensitivity=0.4\n");
    printf("  ads_sensitivity=0.8333\n");
    printf("  fov=90\n");
}

static void ToggleMacroWithEndKey() {
    const bool enabling = !App::IsMacroEnabled();
    App::SetMacroEnabled(enabling);
    if (!enabling) {
        Arduino::ClearBuffer();
        ConsolePanel::RefreshPaused();
    } else {
        Input::PrintActiveStatus();
        Overlay::FlashStatus(Weapons::ActiveWeaponName());
    }
}

} // namespace

int main() {
    SetConsoleOutputCP(CP_UTF8);
    Core::Init();

    Settings::WriteDefaultConfigIfMissing();
    Settings::Load();

    const std::string& com = Settings::ComPort();
    if (com.empty()) {
        printf("HATA: lmacro.config icinde com_port bos.\n");
        PrintConfigHint();
        Core::Shutdown();
        return 1;
    }

    printf("lmacro baslatiliyor...\n");
    printf("Config: sens=%.4f ads=%.4f fov=%d com=%s\n",
        Settings::Sensitivity(), Settings::AdsSensitivity(),
        static_cast<int>(Settings::Fov()), com.c_str());

    Weapons::InitAll();

    if (!Overlay::Init()) {
        printf("UYARI: ekran bildirimi acilamadi.\n");
    }

    if (!Input::StartMouseHook()) {
        printf("HATA: scroll secimi (mouse hook) kurulamadi.\n");
        Overlay::Shutdown();
        Core::Shutdown();
        return 1;
    }

    if (!Arduino::Connect(com)) {
        Input::StopMouseHook();
        printf("Baglanti basarisiz: %s\n", com.c_str());
        PrintConfigHint();
        Core::Shutdown();
        return 1;
    }

    printf("Arduino baglandi: %s\n", com.c_str());
    printf("Mouse4: tek bas Holo/Iron | Mouse4 basili + scroll: durbun\n");
    printf("Mouse5 basili + scroll: silah\n");
    printf("Sag+Sol: spray | END: durdur/baslat\n\n");
    Input::PrintActiveStatus();
    Overlay::FlashStatus(Weapons::ActiveWeaponName());

    App::SetMacroEnabled(true);
    g_appRunning.store(true, std::memory_order_relaxed);
    std::thread sprayWorker(SprayWorkerThread);

    bool endWasDown = (GetAsyncKeyState(VK_END) & 0x8000) != 0;

    while (g_appRunning.load(std::memory_order_relaxed)) {
        Input::PumpMessages();
        Input::ProcessPending();

        const bool endDown = (GetAsyncKeyState(VK_END) & 0x8000) != 0;
        if (endDown && !endWasDown) {
            ToggleMacroWithEndKey();
        }
        endWasDown = endDown;

        Sleep(0);
    }

    if (sprayWorker.joinable()) {
        sprayWorker.join();
    }

    Input::StopMouseHook();
    Overlay::Shutdown();
    Arduino::Disconnect();
    Core::Shutdown();
    return 0;
}
