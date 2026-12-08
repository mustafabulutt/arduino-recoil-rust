#include "weapons.h"
#include "arduino.h"
#include "core.h"
#include "config.h"
#include "generated/offsets.h"

#include <algorithm>
#include <cstdio>
#include <vector>

namespace {

enum class Kind {
    AK47,
    LR300,
    MP5A4,
    THOMPSON,
    SMG,
    HMLMG,
    M249,
    SAR,
    M39,
    SAP,
    M92,
    PYTHON,
    REVOLVER,
};

enum class FireStyle {
    Ak47,
    Lr300,
    Mp5,
    Thompson,
    Smg,
    Hmlmg,
    M249,
    Semi,
};

struct BulletStep {
    int cx = 0;
    int cy = 0;
    int at = 0;
    int st = 0;
};

struct Profile {
    const char* name = "";
    Kind kind = Kind::AK47;
    GunCfg cfg{};
    FireStyle style = FireStyle::Ak47;
    std::vector<BulletStep> mag;
};

constexpr int kProfileCount = 26;
constexpr int kMenuCount = 16;

// Scroll menusu — SAR_2 yok; SAR_1 eski SAR_2 sirasinda (profil 14)
constexpr int kMenuGunOrder[kMenuCount] = {
    1, 5, 7, 14, 19, 23, 13, 9, 11, 3, 24, 21, 17, 8, 22, 20
};

Profile g_profiles[kProfileCount];
int g_menuIndex = 0;
int g_activeProfile = kMenuGunOrder[0];

struct ScopeBase {
    float holo;
    float x8;
    float x16;
    float handmade;
};

ScopeBase ScopeBaseFor(Kind k) {
    switch (k) {
    case Kind::AK47:
    case Kind::LR300:
    case Kind::MP5A4:
    case Kind::HMLMG:
    case Kind::M249:
    case Kind::SAR:
        return {1.2f, k == Kind::AK47 ? 6.9f : (k == Kind::HMLMG || k == Kind::M249 ? 7.0f : 6.75f),
                13.5f, 0.8f};
    case Kind::THOMPSON:
    case Kind::SMG:
    case Kind::SAP:
    case Kind::PYTHON:
        return {1.5f, 7.75f, 15.5f, 0.8f};
    case Kind::M39:
        return {1.5f, 9.75f, 13.5f, 0.9f};
    case Kind::M92:
        return {1.7f, 9.75f, 13.5f, 0.8f};
    case Kind::REVOLVER:
    default:
        return {1.0f, 1.0f, 1.0f, 1.0f};
    }
}

float ScopeMult(Kind k, const GunCfg& cfg) {
    if (k == Kind::REVOLVER) {
        return 1.0f;
    }
    const ScopeBase b = ScopeBaseFor(k);
    float s = 1.0f;
    if (cfg.holo) {
        s *= b.holo;
    }
    if (cfg.x8) {
        s *= b.x8;
    }
    if (cfg.x16) {
        s *= b.x16;
    }
    if (cfg.handmade) {
        s *= b.handmade;
    }
    return s;
}

float BarrelMult(Kind k, const GunCfg& cfg) {
    if (!cfg.silencer) {
        return 1.0f;
    }
    if (k == Kind::THOMPSON || k == Kind::SMG) {
        return cfg.holo ? 0.9f : 1.0f;
    }
    return 1.0f;
}

float MuzzleBoostFactor(const GunCfg& cfg) {
    return cfg.muzzleBoost ? 0.9f : 1.0f;
}

void BuildTiming(Kind k, const GunCfg& cfg, float rpm, int& at, int& st) {
    switch (k) {
    case Kind::HMLMG:
        at = 125;
        st = static_cast<int>(rpm - at);
        break;
    case Kind::M249:
        at = 120;
        st = static_cast<int>(rpm - at);
        break;
    case Kind::SAR:
        at = 145;
        st = static_cast<int>(rpm - at);
        break;
    case Kind::M39:
        at = 75;
        st = static_cast<int>(rpm - at);
        break;
    case Kind::SAP:
        at = 140;
        st = static_cast<int>(rpm - at);
        break;
    case Kind::M92:
        at = 150;
        st = static_cast<int>(rpm - at);
        break;
    case Kind::PYTHON:
    case Kind::REVOLVER:
        at = 145;
        st = static_cast<int>(rpm - at);
        break;
    default:
        if (cfg.muzzleBoost) {
            at = static_cast<int>(100.0f * MuzzleBoostFactor(cfg));
            st = static_cast<int>(rpm * MuzzleBoostFactor(cfg) - at);
        } else {
            at = 100;
            st = static_cast<int>(rpm - at);
        }
        break;
    }
    if (st < 0) {
        st = 0;
    }
}

const float* OffsetsX(Kind k, int& count) {
    switch (k) {
    case Kind::AK47: count = Offsets::AK47_COUNT; return Offsets::AK47_OX;
    case Kind::LR300: count = Offsets::LR300_COUNT; return Offsets::LR300_OX;
    case Kind::MP5A4: count = Offsets::MP5A4_COUNT; return Offsets::MP5A4_OX;
    case Kind::THOMPSON: count = Offsets::THOMPSON_COUNT; return Offsets::THOMPSON_OX;
    case Kind::SMG: count = Offsets::SMG_COUNT; return Offsets::SMG_OX;
    case Kind::HMLMG: count = Offsets::HMLMG_COUNT; return Offsets::HMLMG_OX;
    case Kind::M249: count = Offsets::M249_COUNT; return Offsets::M249_OX;
    case Kind::SAR: count = Offsets::SAR_COUNT; return Offsets::SAR_OX;
    case Kind::M39: count = Offsets::M39_COUNT; return Offsets::M39_OX;
    case Kind::SAP: count = Offsets::SAP_COUNT; return Offsets::SAP_OX;
    case Kind::M92: count = Offsets::M92_COUNT; return Offsets::M92_OX;
    case Kind::PYTHON: count = Offsets::PYTHON_COUNT; return Offsets::PYTHON_OX;
    case Kind::REVOLVER: count = Offsets::REVOLVER_COUNT; return Offsets::REVOLVER_OX;
    default: count = 0; return nullptr;
    }
}

const float* OffsetsY(Kind k, int& count) {
    switch (k) {
    case Kind::AK47: count = Offsets::AK47_COUNT; return Offsets::AK47_OY;
    case Kind::LR300: count = Offsets::LR300_COUNT; return Offsets::LR300_OY;
    case Kind::MP5A4: count = Offsets::MP5A4_COUNT; return Offsets::MP5A4_OY;
    case Kind::THOMPSON: count = Offsets::THOMPSON_COUNT; return Offsets::THOMPSON_OY;
    case Kind::SMG: count = Offsets::SMG_COUNT; return Offsets::SMG_OY;
    case Kind::HMLMG: count = Offsets::HMLMG_COUNT; return Offsets::HMLMG_OY;
    case Kind::M249: count = Offsets::M249_COUNT; return Offsets::M249_OY;
    case Kind::SAR: count = Offsets::SAR_COUNT; return Offsets::SAR_OY;
    case Kind::M39: count = Offsets::M39_COUNT; return Offsets::M39_OY;
    case Kind::SAP: count = Offsets::SAP_COUNT; return Offsets::SAP_OY;
    case Kind::M92: count = Offsets::M92_COUNT; return Offsets::M92_OY;
    case Kind::PYTHON: count = Offsets::PYTHON_COUNT; return Offsets::PYTHON_OY;
    case Kind::REVOLVER: count = Offsets::REVOLVER_COUNT; return Offsets::REVOLVER_OY;
    default: count = 0; return nullptr;
    }
}

float RpmFor(Kind k) {
    switch (k) {
    case Kind::AK47: return Offsets::AK47_RPM;
    case Kind::LR300: return Offsets::LR300_RPM;
    case Kind::MP5A4: return Offsets::MP5A4_RPM;
    case Kind::THOMPSON: return Offsets::THOMPSON_RPM;
    case Kind::SMG: return Offsets::SMG_RPM;
    case Kind::HMLMG: return Offsets::HMLMG_RPM;
    case Kind::M249: return Offsets::M249_RPM;
    case Kind::SAR: return Offsets::SAR_RPM;
    case Kind::M39: return Offsets::M39_RPM;
    case Kind::SAP: return Offsets::SAP_RPM;
    case Kind::M92: return Offsets::M92_RPM;
    case Kind::PYTHON: return Offsets::PYTHON_RPM;
    case Kind::REVOLVER: return Offsets::REVOLVER_RPM;
    default: return 133.3f;
    }
}

FireStyle StyleFor(Kind k) {
    switch (k) {
    case Kind::AK47: return FireStyle::Ak47;
    case Kind::LR300: return FireStyle::Lr300;
    case Kind::MP5A4: return FireStyle::Mp5;
    case Kind::THOMPSON: return FireStyle::Thompson;
    case Kind::SMG: return FireStyle::Smg;
    case Kind::HMLMG: return FireStyle::Hmlmg;
    case Kind::M249: return FireStyle::M249;
    default: return FireStyle::Semi;
    }
}

GunCfg ConfigForIndex(int idx) {
    switch (idx) {
    case 0: return AK47_1;
    case 1: return AK47_2;
    case 2: return LR300_1;
    case 3: return LR300_2;
    case 4: return MP5A4_1;
    case 5: return MP5A4_2;
    case 6: return THOMPSON_1;
    case 7: return THOMPSON_2;
    case 8: return SMG_1;
    case 9: return SMG_2;
    case 10: return HMLMG_1;
    case 11: return HMLMG_2;
    case 12: return M249_1;
    case 13: return M249_2;
    case 14: return SAR_1;
    case 15: return SAR_2;
    case 16: return M39_1;
    case 17: return M39_2;
    case 18: return SAP_1;
    case 19: return SAP_2;
    case 20: return M92_1;
    case 21: return M92_2;
    case 22: return PYTHON_1;
    case 23: return PYTHON_2;
    case 24: return REVOLVER_1;
    case 25: return REVOLVER_2;
    default: return GunCfg{};
    }
}

const char* NameForIndex(int idx) {
    static const char* kNames[kProfileCount] = {
        "AK47_1", "AK47_2", "LR300_1", "LR300_2", "MP5A4_1", "MP5A4_2",
        "THOMPSON_1", "THOMPSON_2", "SMG_1", "SMG_2", "HMLMG_1", "HMLMG_2",
        "M249_1", "M249_2", "SAR_1", "SAR_2", "M39_1", "M39_2", "SAP_1", "P250",
        "M92_1", "M92_2", "PYTHON_1", "PYTHON_2", "REVOLVER_1", "REVOLVER_2"
    };
    if (idx < 0 || idx >= kProfileCount) {
        return "?";
    }
    return kNames[idx];
}

Kind KindForIndex(int idx) {
    return static_cast<Kind>(idx / 2);
}

void RebuildMag(int profileIdx) {
    Profile& p = g_profiles[profileIdx];
    p.mag.clear();

    int count = 0;
    const float* ox = OffsetsX(p.kind, count);
    const float* oy = OffsetsY(p.kind, count);
    if (!ox || !oy || count <= 0) {
        return;
    }

    const float sm = Core::ScreenMultiplier();
    const float scope = ScopeMult(p.kind, p.cfg);
    const float barrel = BarrelMult(p.kind, p.cfg);
    const float mult = (p.kind == Kind::REVOLVER) ? 1.0f : scope * barrel;

    for (int i = 0; i < count; ++i) {
        BulletStep step;
        step.cx = Core::Round((ox[i] / sm) * mult);
        step.cy = Core::Round((oy[i] / sm) * mult);
        BuildTiming(p.kind, p.cfg, RpmFor(p.kind), step.at, step.st);
        p.mag.push_back(step);
    }
}

bool FireHeld() {
    return Core::IsAdsDown() && Core::IsFireDown();
}

bool SprayStep(int at, int cx, int cy) {
    if (!FireHeld()) {
        return false;
    }
    if (!Core::Smoothing(at, cx, cy)) {
        Arduino::ClearBuffer();
        return false;
    }
    return FireHeld();
}

void WaitSt(int st) {
    if (st > 0) {
        Core::PreciseWaitMs(static_cast<double>(st));
    }
}

void SemiPause() {
    Core::PreciseWaitMs(10.0);
}

void RunAk47Style(const Profile& p, int bulletIndex, int& cx, int& cy) {
    const BulletStep& b = p.mag[static_cast<size_t>(bulletIndex - 1)];
    cx = b.cx;
    cy = b.cy;
    if (Core::IsCrouch()) {
        return;
    }
    if (p.cfg.muzzleBoost) {
        if (bulletIndex > 17) {
            cx = Core::Round(static_cast<float>(b.cx) * -0.1f);
            cy = Core::Round(static_cast<float>(b.cy) * STAND_MULT * 1.05f);
        } else {
            cx = Core::Round(static_cast<float>(b.cx) * STAND_MULT * 1.05f);
            cy = Core::Round(static_cast<float>(b.cy) * STAND_MULT * 1.05f);
        }
    } else {
        cx = Core::Round(static_cast<float>(b.cx) * STAND_MULT * 1.05f);
        cy = Core::Round(static_cast<float>(b.cy) * STAND_MULT * 1.05f);
    }
}

void RunLr300Style(const Profile& p, int bulletIndex, int& cx, int& cy) {
    const BulletStep& b = p.mag[static_cast<size_t>(bulletIndex - 1)];
    cx = b.cx;
    cy = b.cy;
    if (Core::IsCrouch()) {
        return;
    }
    if (p.cfg.muzzleBoost) {
        if (bulletIndex > 17) {
            cy = Core::Round(static_cast<float>(b.cy) * STAND_MULT);
        } else {
            cx = Core::Round(static_cast<float>(b.cx) * STAND_MULT);
            cy = Core::Round(static_cast<float>(b.cy) * STAND_MULT);
        }
    } else {
        cx = Core::Round(static_cast<float>(b.cx) * STAND_MULT);
        cy = Core::Round(static_cast<float>(b.cy) * STAND_MULT);
    }
}

void RunGenericAutoStyle(const Profile& p, int bulletIndex, int& cx, int& cy) {
    const BulletStep& b = p.mag[static_cast<size_t>(bulletIndex - 1)];
    cx = b.cx;
    cy = b.cy;
    if (Core::IsCrouch()) {
        return;
    }
    if (p.cfg.muzzleBoost) {
        if (bulletIndex > 17) {
            cy = Core::Round(static_cast<float>(b.cy) * STAND_MULT);
        } else {
            cx = Core::Round(static_cast<float>(b.cx) * STAND_MULT);
            cy = Core::Round(static_cast<float>(b.cy) * STAND_MULT);
        }
    } else {
        cx = Core::Round(static_cast<float>(b.cx) * STAND_MULT);
        cy = Core::Round(static_cast<float>(b.cy) * STAND_MULT);
    }
}

void RunHmlmgStyle(const Profile& p, int mainCycle, int bulletIndex, int& cx, int& cy) {
    const BulletStep& b = p.mag[static_cast<size_t>(bulletIndex - 1)];
    cx = b.cx;
    cy = b.cy;
    if (Core::IsCrouch()) {
        if (p.cfg.x8) {
            if (mainCycle > 31) {
                cx = 0;
            }
        } else if (mainCycle > 45) {
            cx = 0;
        }
        return;
    }
    if (p.cfg.x8) {
        if (mainCycle > 16) {
            cx = 0;
            cy = Core::Round(static_cast<float>(b.cy) * STAND_MULT_HMLMG);
        } else {
            cx = Core::Round(static_cast<float>(b.cx) * STAND_MULT_HMLMG);
            cy = Core::Round(static_cast<float>(b.cy) * STAND_MULT_HMLMG);
        }
    } else if (mainCycle > 23) {
        cx = 0;
        cy = Core::Round(static_cast<float>(b.cy) * STAND_MULT_HMLMG);
    } else {
        cx = Core::Round(static_cast<float>(b.cx) * STAND_MULT_HMLMG);
        cy = Core::Round(static_cast<float>(b.cy) * STAND_MULT_HMLMG);
    }
}

void RunM249Style(const Profile& p, int mainCycle, int bulletIndex, int& cx, int& cy) {
    const BulletStep& b = p.mag[static_cast<size_t>(bulletIndex - 1)];
    cx = b.cx;
    cy = b.cy;
    if (Core::IsCrouch()) {
        return;
    }
    if (mainCycle > 25) {
        cx = 0;
        cy = Core::Round(static_cast<float>(b.cy) * STAND_MULT_HMLMG);
    } else {
        cx = Core::Round(static_cast<float>(b.cx) * STAND_MULT_HMLMG);
        cy = Core::Round(static_cast<float>(b.cy) * STAND_MULT_HMLMG);
    }
}

void RunRepeatTail(const Profile& p) {
    if (p.mag.empty()) {
        return;
    }
    const BulletStep& last = p.mag.back();
    int cx = last.cx;
    int cy = last.cy;

    while (FireHeld()) {
        if (p.style == FireStyle::Ak47) {
            if (Core::IsCrouch()) {
                cx = last.cx;
                cy = last.cy;
            } else if (p.cfg.muzzleBoost) {
                if (Core::IsCrouch()) {
                    cx = Core::Round(static_cast<float>(last.cx) * 0.1f);
                    cy = last.cy;
                } else {
                    cx = Core::Round(static_cast<float>(last.cx) * STAND_MULT * 0.1f);
                    cy = Core::Round(static_cast<float>(last.cy) * STAND_MULT);
                }
            } else if (Core::IsCrouch()) {
                cx = last.cx;
                cy = last.cy;
            } else {
                cx = Core::Round(static_cast<float>(last.cx) * STAND_MULT);
                cy = Core::Round(static_cast<float>(last.cy) * STAND_MULT);
            }
        } else if (p.style == FireStyle::Lr300 || p.style == FireStyle::Mp5 ||
                   p.style == FireStyle::Thompson || p.style == FireStyle::Smg) {
            if (Core::IsCrouch()) {
                cx = last.cx;
                cy = last.cy;
            } else if (p.cfg.muzzleBoost) {
                cx = Core::Round(static_cast<float>(last.cx) * STAND_MULT * 0.1f);
                cy = Core::Round(static_cast<float>(last.cy) * STAND_MULT);
            } else {
                cx = Core::Round(static_cast<float>(last.cx) * STAND_MULT);
                cy = Core::Round(static_cast<float>(last.cy) * STAND_MULT);
            }
        } else if (p.style == FireStyle::Semi) {
            if (Core::IsCrouch()) {
                cx = last.cx;
                cy = last.cy;
            } else {
                cx = Core::Round(static_cast<float>(last.cx) * STAND_MULT);
                cy = Core::Round(static_cast<float>(last.cy) * STAND_MULT);
            }
        } else {
            break;
        }

        if (!SprayStep(last.at, cx, cy)) {
            break;
        }
        WaitSt(last.st);
    }
}

void RunAutoSpray(const Profile& p) {
    if (p.mag.empty()) {
        return;
    }

    Core::PreciseWaitMs(5.0);

    int bullet = 1;
    for (size_t i = 0; i < p.mag.size(); ++i, ++bullet) {
        if (!FireHeld()) {
            return;
        }

        const BulletStep& step = p.mag[i];
        int cx = step.cx;
        int cy = step.cy;

        switch (p.style) {
        case FireStyle::Ak47:
            RunAk47Style(p, bullet, cx, cy);
            break;
        case FireStyle::Lr300:
            RunLr300Style(p, bullet, cx, cy);
            break;
        case FireStyle::Mp5:
        case FireStyle::Thompson:
        case FireStyle::Smg:
            RunGenericAutoStyle(p, bullet, cx, cy);
            break;
        case FireStyle::Hmlmg:
            RunHmlmgStyle(p, bullet, bullet, cx, cy);
            break;
        case FireStyle::M249:
            RunM249Style(p, bullet, bullet, cx, cy);
            break;
        default:
            break;
        }

        if (!SprayStep(step.at, cx, cy)) {
            return;
        }
        WaitSt(step.st);
    }

    if (p.style != FireStyle::Hmlmg && p.style != FireStyle::M249) {
        RunRepeatTail(p);
    }
}

void RunSemiSpray(const Profile& p) {
    if (p.mag.empty()) {
        return;
    }

    Core::PreciseWaitMs(5.0);

    int bullet = 1;
    for (size_t i = 0; i < p.mag.size(); ++i, ++bullet) {
        if (!FireHeld()) {
            return;
        }

        const BulletStep& step = p.mag[i];
        SemiPause();

        int cx = step.cx;
        int cy = step.cy;
        if (!Core::IsCrouch()) {
            cx = Core::Round(static_cast<float>(step.cx) * STAND_MULT);
            cy = Core::Round(static_cast<float>(step.cy) * STAND_MULT);
        }

        if (!SprayStep(step.at, cx, cy)) {
            return;
        }
        WaitSt(step.st);
    }

    RunRepeatTail(p);
}

Profile& ActiveProfile() {
    return g_profiles[g_activeProfile];
}

} // namespace

namespace Weapons {

static int ScopeIndex(const GunCfg& cfg) {
    if (cfg.holo) {
        return 1;
    }
    if (cfg.x8) {
        return 2;
    }
    if (cfg.x16) {
        return 3;
    }
    if (cfg.handmade) {
        return 4;
    }
    return 0;
}

static void ApplyScopeIndex(GunCfg& cfg, int idx) {
    cfg.holo = cfg.x8 = cfg.x16 = cfg.handmade = false;
    switch (idx) {
    case 1:
        cfg.holo = true;
        break;
    case 2:
        cfg.x8 = true;
        break;
    case 3:
        cfg.x16 = true;
        break;
    case 4:
        cfg.handmade = true;
        break;
    default:
        break;
    }
}

void InitAll() {
    for (int i = 0; i < kProfileCount; ++i) {
        g_profiles[i].name = NameForIndex(i);
        g_profiles[i].kind = KindForIndex(i);
        g_profiles[i].cfg = ConfigForIndex(i);
        g_profiles[i].style = StyleFor(g_profiles[i].kind);
        RebuildMag(i);
    }
    g_menuIndex = 0;
    g_activeProfile = kMenuGunOrder[g_menuIndex];
}

void CycleWeaponMenu(int wheelDelta) {
    const int scopeIdx = ScopeIndex(ActiveProfile().cfg);
    if (wheelDelta > 0) {
        g_menuIndex = (g_menuIndex + kMenuCount - 1) % kMenuCount;
    } else {
        g_menuIndex = (g_menuIndex + 1) % kMenuCount;
    }
    g_activeProfile = kMenuGunOrder[g_menuIndex];
    Profile& p = g_profiles[g_activeProfile];
    ApplyScopeIndex(p.cfg, scopeIdx);
    RebuildMag(g_activeProfile);
}

void CycleScopeMenu(int wheelDelta) {
    Profile& p = ActiveProfile();
    constexpr int kScopeCount = 5;
    int idx = ScopeIndex(p.cfg);
    if (wheelDelta > 0) {
        idx = (idx + kScopeCount - 1) % kScopeCount;
    } else {
        idx = (idx + 1) % kScopeCount;
    }
    ApplyScopeIndex(p.cfg, idx);
    RebuildMag(g_activeProfile);
}

void ToggleHoloIron() {
    Profile& p = ActiveProfile();
    if (p.cfg.holo) {
        ApplyScopeIndex(p.cfg, 0);
    } else {
        ApplyScopeIndex(p.cfg, 1);
    }
    RebuildMag(g_activeProfile);
}

void RunSpray() {
    const Profile& p = ActiveProfile();
    if (p.style == FireStyle::Semi) {
        RunSemiSpray(p);
    } else {
        RunAutoSpray(p);
    }
    Arduino::ClearBuffer();
}

const char* ActiveWeaponName() {
    const Profile& p = ActiveProfile();
    static char buf[64];
    const char* scope =
        p.cfg.holo ? "Holo" :
        p.cfg.x8 ? "8x" :
        p.cfg.x16 ? "16x" :
        p.cfg.handmade ? "Handmade" : "Iron";
    sprintf_s(buf, "%s (%s)", p.name, scope);
    return buf;
}

} // namespace Weapons
