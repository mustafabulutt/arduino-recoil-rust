#pragma once

// logitech.lua ust kisim (38-147) — G HUB yerine buradan duzenle

inline constexpr float SENSITIVITY = 0.4f;
inline constexpr float FOV = 90.0f;
inline constexpr float STAND_MULT = 1.89f;
inline constexpr float STAND_MULT_HMLMG = 2.0f;
inline constexpr float STAND_MULT_M249 = 1.93f;

struct GunCfg {
    int mouseButton = 0;
    bool profile2 = false;
    bool holo = false;
    bool x8 = false;
    bool x16 = false;
    bool handmade = false;
    bool silencer = false;
    bool muzzleBoost = false;
};

inline constexpr GunCfg AK47_1 = { 0, false, false, false, false, false, false, false };
inline constexpr GunCfg AK47_2 = { 0, true, false, false, false, false, false, false };
inline constexpr GunCfg LR300_1 = { 0, false, false, false, false, false, false, false };
inline constexpr GunCfg LR300_2 = { 0, true, false, false, false, false, false, false };
inline constexpr GunCfg MP5A4_1 = { 0, false, false, false, false, false, false, false };
inline constexpr GunCfg MP5A4_2 = { 0, true, false, false, false, false, false, false };
inline constexpr GunCfg THOMPSON_1 = { 0, false, false, false, false, false, false, false };
inline constexpr GunCfg THOMPSON_2 = { 0, true, false, false, false, false, false, false };
inline constexpr GunCfg SMG_1 = { 0, false, false, false, false, false, false, false };
inline constexpr GunCfg SMG_2 = { 0, true, false, false, false, false, false, false };
inline constexpr GunCfg HMLMG_1 = { 0, false, false, false, false, false, false, false };
inline constexpr GunCfg HMLMG_2 = { 0, true, false, false, false, false, false, false };
inline constexpr GunCfg M249_1 = { 0, false, false, false, false, false, false, false };
inline constexpr GunCfg M249_2 = { 0, true, false, false, false, false, false, false };
inline constexpr GunCfg SAR_1 = { 0, false, false, false, false, false, false, false };
inline constexpr GunCfg SAR_2 = { 0, true, false, false, false, false, false, false };
inline constexpr GunCfg M39_1 = { 0, false, false, false, false, false, false, false };
inline constexpr GunCfg M39_2 = { 0, true, false, false, false, false, false, false };
inline constexpr GunCfg SAP_1 = { 0, false, false, false, false, false, false, false };
inline constexpr GunCfg SAP_2 = { 0, true, false, false, false, false, false, false };
inline constexpr GunCfg M92_1 = { 0, false, false, false, false, false, false, false };
inline constexpr GunCfg M92_2 = { 0, true, false, false, false, false, false, false };
inline constexpr GunCfg PYTHON_1 = { 0, false, false, false, false, false, false, false };
inline constexpr GunCfg PYTHON_2 = { 0, true, false, false, false, false, false, false };
inline constexpr GunCfg REVOLVER_1 = { 0, false, false, false, false, false, false, false };
inline constexpr GunCfg REVOLVER_2 = { 0, true, false, false, false, false, false, false };
