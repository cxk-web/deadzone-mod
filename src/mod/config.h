#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <algorithm>
#include "i18n_deadzone.h"

namespace dz_mod {

struct ModConfig {
    int uiLang = 0; // 0=SC, 1=TC, 2=EN

    // ---- 1A. Enemy ESP (Strictly Independent!) ----
    bool  espEnemy        = false;
    bool  espBox2D        = true;
    bool  espBox3D        = false;
    bool  espVisCheck     = true;
    bool  espName         = true;
    bool  espDist         = true;
    bool  espHpText       = true;
    bool  espHpBar        = true;
    bool  espShieldBar    = true;
    bool  espHeadDot      = true;
    bool  espRays         = false;
    bool  espIsland       = true;
    float espEnemyMaxDist = 180.f;

    // ---- 1B. Weapon ESP (Strictly Independent Sub-Page!) ----
    bool  espWeapon        = false;
    bool  espWepBox        = true;
    bool  espWepName       = true;
    bool  espWepDist       = true;
    bool  espWepStats      = true; // Rarity + Lv + Affix tags
    bool  espWepRays       = false;
    bool  espWepShowDrops  = true; // Ground OakPickup_Item weapons
    bool  espWepShowBundle = true; // Equipment bundles
    bool  espWepShowFab    = true; // Fabricator stations
    bool  espWepShowCrate  = true; // Unopened crates
    int   espWepMinRarity  = 1;    // 1=Common..6=Mythical
    float espWepMaxDist    = 150.f;
    bool  espWepCat[GCAT_COUNT] = { true, true, true, true, true, true, true };

    // ---- 1C. Aimbot ----
    bool  aimEnabled  = false;
    bool  aimVisOnly  = false;
    bool  aimAutoFire = false;
    bool  aimDrawFov  = true;
    bool  aimDrawLine = true;
    float aimFov      = 180.f;
    float aimStrength = 6.0f;
    int   aimPriority = 0; // 0=Crosshair, 1=Distance
    int   aimBone     = 0; // 0=Head/Weakpoint, 1=Chest, 2=Legs
    int   aimTrigMode = 0; // 0=Fire, 1=ADS, 2=Fire|ADS, 3=Always, 4=CustomKey
    int   aimKey      = VK_RBUTTON;

    // ---- 1D. Silent Bullet Tracking ----
    bool  btEnabled   = false;
    bool  btVisOnly   = false;
    bool  btDrawFov   = true;
    bool  btDrawLine  = true;
    float btFov       = 220.f;
    float btChance    = 100.f;
    int   btPriority  = 0;
    int   btBone      = 0;
    int   btTrigMode  = 0;
    int   btKey       = VK_XBUTTON1;

    // ---- 2A. Weapon Tuning & Cooldowns ----
    bool  infMag          = false;
    bool  noRecoil        = false;
    bool  noSpread        = false;
    bool  skillNoCD       = false; // 技能/手雷无冷却
    float wepDmgMult      = 1.0f;
    float wepFireRateMult = 1.0f;
    float wepReloadMult   = 1.0f;
    int   refillKey       = 0;

    // ---- 2B. Custom Damage & 9-Element Attributes (Fig. 2) ----
    bool  customDmgStats   = false; // Master apply gate for custom dmg/element block
    float critChancePct    = 0.0f;  // +0..200% bonus crit chance (0 = untouched)
    float critDmgMult      = 1.0f;  // 1.0..20.0x
    float weakpointDmgMult = 1.0f;  // 1.0..20.0x
    float headshotDmgMult  = 1.0f;  // 1.0..20.0x
    float globalDmgMult    = 1.0f;  // 1.0..50.0x
    float primaryDmgMult   = 1.0f;
    float secondaryDmgMult = 1.0f;
    float meleeDmgMult     = 1.0f;
    float adsDmgMult       = 1.0f;
    float hipfireDmgMult   = 1.0f;
    float aoeDmgMult       = 1.0f;
    float aoeRadiusMult    = 1.0f;
    float abilityDmgMult   = 1.0f;
    float grenadeDmgMult   = 1.0f;

    // Global Element controls
    float allElemDmgMult       = 1.0f; // AllElementDamageModifier
    float allElemProcChance    = 1.0f; // ElementProcChanceMultiplier & UniversalProcChanceMultiplier
    float allElemProcDmgMult   = 1.0f; // ProcDamageMultiplier
    float allElemDurationMult  = 1.0f; // ElementDebuffDurationMultiplier
    float allElemPotencyMult   = 1.0f; // ElementDebuffPotencyMultiplier

    // Per-Element (9 elements: Cryo, Fire, Lightning, Void, Radiation, Psionic, Nano, Plasma, Magnetic)
    float elemDmgMult[ELEM_COUNT]    = {1,1,1,1,1,1,1,1,1};
    float elemProcChance[ELEM_COUNT] = {1,1,1,1,1,1,1,1,1};
    float elemProcDmg[ELEM_COUNT]    = {1,1,1,1,1,1,1,1,1};

    // ---- 3. Enemies & Waves ----
    float enemyHpMult     = 1.0f;
    float enemySpeedMult  = 1.0f;
    float enemyDmgMult    = 1.0f;
    bool  oneHitKill      = false;
    bool  freezeEnemies   = false;
    bool  disableBotShoot = false;
    bool  autoClearRoom   = false;
    float lootDropMult    = 1.0f;
    float lootQualityMult = 1.0f;
    float hpRegenAmt      = 0.0f;
    float shRegenAmt      = 0.0f;

    // ---- 4A. Player Survival & Custom Shield ----
    bool  godMode          = false;
    bool  customMaxHpOn    = false;
    float customMaxHp      = 200.f;
    // Custom Shield Block
    bool  customShieldOn   = false;
    float customMaxShield  = 200.f;
    bool  infShield        = false; // Lock Shield == ShieldMax
    float customTempShield = 0.f;
    float shieldDelaySec   = 3.0f;  // 0.0 = instant recharge
    float shieldRateMult   = 1.0f;
    float armorRatingMult  = 1.0f;
    // Economy
    float scrapPickupMult  = 1.0f;
    float techPickupMult   = 1.0f;
    bool  freeFabricator   = false;

    // ---- 4B. Movement & Camera ----
    float playerSpeedMult = 1.0f;
    float jumpHeightMult  = 1.0f;
    float dashSpeedMult   = 1.0f;
    bool  flyMode         = false;
    float flySpeed        = 14.0f;
    bool  noclipMode      = false;
    bool  thirdPerson     = false;
    int   tpKey           = 0;

    // ---- 5. Co-op & Fun ----
    bool  antiAim         = false;
    float antiAimSpeed    = 720.f;
    float antiAimPitch    = -89.f;
    bool  hostAntiFly     = false;
    bool  hostAntiCrash   = false;

    // ---- 6. ESP & Combat Colors (0xRRGGBB) ----
    int colEnemyBox   = 0xFF5577;
    int colEnemyVis   = 0x4BFF8B;
    int colEnemyOcc   = 0xFF4B5C;
    int colEnemyHead  = 0xFFE65B;
    int colEnemyName  = 0xFFFFFF;
    int colEnemyHpBar = 0x52FF8F;
    int colEnemyShBar = 0x4BC8FF;
    int colEnemyRays  = 0x8B6CFF;
    int colWepBox     = 0x5CE1FF;
    int colWepText    = 0xFFFFFF;
    int colWepRays    = 0x76EBFF;
    int colWepFab     = 0xFFB84D;
    int colAimFov     = 0x8B6CFF;
    int colAimLine    = 0x76EBFF;
    int colBtFov      = 0xFF6BC9;
    int colBtLine     = 0xFFE65B;
};

inline ModConfig C{};

inline void ResetConfigDefaults() {
    int lang = C.uiLang;
    C = ModConfig{};
    C.uiLang = lang;
    g_uiLangRef = C.uiLang;
}

inline std::wstring GetConfigPath() {
    wchar_t buf[MAX_PATH]{};
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", buf, MAX_PATH);
    std::wstring dir = (n > 0 && n < MAX_PATH) ? std::wstring(buf) : L".";
    dir += L"\\DeadZoneMod";
    CreateDirectoryW(dir.c_str(), nullptr);
    return dir + L"\\config.ini";
}

enum CfgType { CFG_BOOL = 0, CFG_INT = 1, CFG_FLOAT = 2, CFG_HEX = 3 };
struct CfgField { const char* key; CfgType type; void* ptr; float lo, hi; };

inline const CfgField kCfgFields[] = {
    {"uiLang", CFG_INT, &C.uiLang, 0, 2},
    {"espEnemy", CFG_BOOL, &C.espEnemy, 0, 1},
    {"espBox2D", CFG_BOOL, &C.espBox2D, 0, 1},
    {"espBox3D", CFG_BOOL, &C.espBox3D, 0, 1},
    {"espVisCheck", CFG_BOOL, &C.espVisCheck, 0, 1},
    {"espName", CFG_BOOL, &C.espName, 0, 1},
    {"espDist", CFG_BOOL, &C.espDist, 0, 1},
    {"espHpText", CFG_BOOL, &C.espHpText, 0, 1},
    {"espHpBar", CFG_BOOL, &C.espHpBar, 0, 1},
    {"espShieldBar", CFG_BOOL, &C.espShieldBar, 0, 1},
    {"espHeadDot", CFG_BOOL, &C.espHeadDot, 0, 1},
    {"espRays", CFG_BOOL, &C.espRays, 0, 1},
    {"espIsland", CFG_BOOL, &C.espIsland, 0, 1},
    {"espEnemyMaxDist", CFG_FLOAT, &C.espEnemyMaxDist, 10, 500},
    {"espWeapon", CFG_BOOL, &C.espWeapon, 0, 1},
    {"espWepBox", CFG_BOOL, &C.espWepBox, 0, 1},
    {"espWepName", CFG_BOOL, &C.espWepName, 0, 1},
    {"espWepDist", CFG_BOOL, &C.espWepDist, 0, 1},
    {"espWepStats", CFG_BOOL, &C.espWepStats, 0, 1},
    {"espWepRays", CFG_BOOL, &C.espWepRays, 0, 1},
    {"espWepShowDrops", CFG_BOOL, &C.espWepShowDrops, 0, 1},
    {"espWepShowBundle", CFG_BOOL, &C.espWepShowBundle, 0, 1},
    {"espWepShowFab", CFG_BOOL, &C.espWepShowFab, 0, 1},
    {"espWepShowCrate", CFG_BOOL, &C.espWepShowCrate, 0, 1},
    {"espWepMinRarity", CFG_INT, &C.espWepMinRarity, 1, 6},
    {"espWepMaxDist", CFG_FLOAT, &C.espWepMaxDist, 10, 500},
    {"espWepCat0", CFG_BOOL, &C.espWepCat[0], 0, 1},
    {"espWepCat1", CFG_BOOL, &C.espWepCat[1], 0, 1},
    {"espWepCat2", CFG_BOOL, &C.espWepCat[2], 0, 1},
    {"espWepCat3", CFG_BOOL, &C.espWepCat[3], 0, 1},
    {"espWepCat4", CFG_BOOL, &C.espWepCat[4], 0, 1},
    {"espWepCat5", CFG_BOOL, &C.espWepCat[5], 0, 1},
    {"espWepCat6", CFG_BOOL, &C.espWepCat[6], 0, 1},
    {"aimEnabled", CFG_BOOL, &C.aimEnabled, 0, 1},
    {"aimVisOnly", CFG_BOOL, &C.aimVisOnly, 0, 1},
    {"aimAutoFire", CFG_BOOL, &C.aimAutoFire, 0, 1},
    {"aimDrawFov", CFG_BOOL, &C.aimDrawFov, 0, 1},
    {"aimDrawLine", CFG_BOOL, &C.aimDrawLine, 0, 1},
    {"aimFov", CFG_FLOAT, &C.aimFov, 20, 800},
    {"aimStrength", CFG_FLOAT, &C.aimStrength, 0, 10},
    {"aimPriority", CFG_INT, &C.aimPriority, 0, 1},
    {"aimBone", CFG_INT, &C.aimBone, 0, 2},
    {"aimTrigMode", CFG_INT, &C.aimTrigMode, 0, 4},
    {"aimKey", CFG_INT, &C.aimKey, 0, 255},
    {"btEnabled", CFG_BOOL, &C.btEnabled, 0, 1},
    {"btVisOnly", CFG_BOOL, &C.btVisOnly, 0, 1},
    {"btDrawFov", CFG_BOOL, &C.btDrawFov, 0, 1},
    {"btDrawLine", CFG_BOOL, &C.btDrawLine, 0, 1},
    {"btFov", CFG_FLOAT, &C.btFov, 20, 800},
    {"btChance", CFG_FLOAT, &C.btChance, 0, 100},
    {"btPriority", CFG_INT, &C.btPriority, 0, 1},
    {"btBone", CFG_INT, &C.btBone, 0, 2},
    {"btTrigMode", CFG_INT, &C.btTrigMode, 0, 4},
    {"btKey", CFG_INT, &C.btKey, 0, 255},
    {"infMag", CFG_BOOL, &C.infMag, 0, 1},
    {"noRecoil", CFG_BOOL, &C.noRecoil, 0, 1},
    {"noSpread", CFG_BOOL, &C.noSpread, 0, 1},
    {"skillNoCD", CFG_BOOL, &C.skillNoCD, 0, 1},
    {"wepDmgMult", CFG_FLOAT, &C.wepDmgMult, 0.1f, 50.f},
    {"wepFireRateMult", CFG_FLOAT, &C.wepFireRateMult, 0.2f, 10.f},
    {"wepReloadMult", CFG_FLOAT, &C.wepReloadMult, 0.2f, 10.f},
    {"refillKey", CFG_INT, &C.refillKey, 0, 255},
    {"customDmgStats", CFG_BOOL, &C.customDmgStats, 0, 1},
    {"critChancePct", CFG_FLOAT, &C.critChancePct, 0.f, 500.f},
    {"critDmgMult", CFG_FLOAT, &C.critDmgMult, 0.1f, 50.f},
    {"weakpointDmgMult", CFG_FLOAT, &C.weakpointDmgMult, 0.1f, 50.f},
    {"headshotDmgMult", CFG_FLOAT, &C.headshotDmgMult, 0.1f, 50.f},
    {"globalDmgMult", CFG_FLOAT, &C.globalDmgMult, 0.1f, 50.f},
    {"allElemDmgMult", CFG_FLOAT, &C.allElemDmgMult, 0.1f, 50.f},
    {"allElemProcChance", CFG_FLOAT, &C.allElemProcChance, 0.1f, 50.f},
    {"allElemProcDmgMult", CFG_FLOAT, &C.allElemProcDmgMult, 0.1f, 50.f},
    {"allElemDurationMult", CFG_FLOAT, &C.allElemDurationMult, 0.1f, 20.f},
    {"allElemPotencyMult", CFG_FLOAT, &C.allElemPotencyMult, 0.1f, 20.f},
    {"godMode", CFG_BOOL, &C.godMode, 0, 1},
    {"customMaxHpOn", CFG_BOOL, &C.customMaxHpOn, 0, 1},
    {"customMaxHp", CFG_FLOAT, &C.customMaxHp, 10.f, 999999.f},
    {"customShieldOn", CFG_BOOL, &C.customShieldOn, 0, 1},
    {"customMaxShield", CFG_FLOAT, &C.customMaxShield, 0.f, 999999.f},
    {"infShield", CFG_BOOL, &C.infShield, 0, 1},
    {"customTempShield", CFG_FLOAT, &C.customTempShield, 0.f, 999999.f},
    {"shieldDelaySec", CFG_FLOAT, &C.shieldDelaySec, 0.f, 10.f},
    {"shieldRateMult", CFG_FLOAT, &C.shieldRateMult, 0.1f, 20.f},
    {"armorRatingMult", CFG_FLOAT, &C.armorRatingMult, 0.1f, 20.f},
    {"playerSpeedMult", CFG_FLOAT, &C.playerSpeedMult, 0.5f, 10.f},
    {"jumpHeightMult", CFG_FLOAT, &C.jumpHeightMult, 0.5f, 10.f},
    {"dashSpeedMult", CFG_FLOAT, &C.dashSpeedMult, 0.5f, 10.f},
    {"flyMode", CFG_BOOL, &C.flyMode, 0, 1},
    {"flySpeed", CFG_FLOAT, &C.flySpeed, 2.f, 40.f},
    {"noclipMode", CFG_BOOL, &C.noclipMode, 0, 1},
    {"thirdPerson", CFG_BOOL, &C.thirdPerson, 0, 1},
    {"tpKey", CFG_INT, &C.tpKey, 0, 255},
    {"colEnemyBox", CFG_HEX, &C.colEnemyBox, 0, 0xFFFFFF},
    {"colEnemyVis", CFG_HEX, &C.colEnemyVis, 0, 0xFFFFFF},
    {"colEnemyOcc", CFG_HEX, &C.colEnemyOcc, 0, 0xFFFFFF},
    {"colEnemyHead", CFG_HEX, &C.colEnemyHead, 0, 0xFFFFFF},
    {"colEnemyName", CFG_HEX, &C.colEnemyName, 0, 0xFFFFFF},
    {"colEnemyHpBar", CFG_HEX, &C.colEnemyHpBar, 0, 0xFFFFFF},
    {"colEnemyShBar", CFG_HEX, &C.colEnemyShBar, 0, 0xFFFFFF},
    {"colEnemyRays", CFG_HEX, &C.colEnemyRays, 0, 0xFFFFFF},
    {"colWepBox", CFG_HEX, &C.colWepBox, 0, 0xFFFFFF},
    {"colWepText", CFG_HEX, &C.colWepText, 0, 0xFFFFFF},
    {"colWepRays", CFG_HEX, &C.colWepRays, 0, 0xFFFFFF},
    {"colWepFab", CFG_HEX, &C.colWepFab, 0, 0xFFFFFF},
    {"colAimFov", CFG_HEX, &C.colAimFov, 0, 0xFFFFFF},
    {"colAimLine", CFG_HEX, &C.colAimLine, 0, 0xFFFFFF},
    {"colBtFov", CFG_HEX, &C.colBtFov, 0, 0xFFFFFF},
    {"colBtLine", CFG_HEX, &C.colBtLine, 0, 0xFFFFFF},
};

inline bool SaveConfig() {
    FILE* f = _wfopen(GetConfigPath().c_str(), L"w");
    if (!f) return false;
    fprintf(f, "[DeadZoneMod]\n");
    for (const auto& cf : kCfgFields) {
        if (cf.type == CFG_BOOL) fprintf(f, "%s=%d\n", cf.key, *(bool*)cf.ptr ? 1 : 0);
        else if (cf.type == CFG_INT) fprintf(f, "%s=%d\n", cf.key, *(int*)cf.ptr);
        else if (cf.type == CFG_FLOAT) fprintf(f, "%s=%.4f\n", cf.key, *(float*)cf.ptr);
        else if (cf.type == CFG_HEX) fprintf(f, "%s=%06X\n", cf.key, *(int*)cf.ptr & 0xFFFFFF);
    }
    fclose(f);
    return true;
}

inline bool LoadConfig() {
    FILE* f = _wfopen(GetConfigPath().c_str(), L"r");
    if (!f) return false;
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        char* eq = std::strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        std::string k(line), v(eq + 1);
        while (!v.empty() && (v.back() == '\r' || v.back() == '\n' || v.back() == ' ')) v.pop_back();
        for (const auto& cf : kCfgFields) {
            if (k == cf.key) {
                if (cf.type == CFG_BOOL) *(bool*)cf.ptr = (std::atoi(v.c_str()) != 0);
                else if (cf.type == CFG_INT) {
                    int iv = std::atoi(v.c_str());
                    *(int*)cf.ptr = std::max((int)cf.lo, std::min((int)cf.hi, iv));
                } else if (cf.type == CFG_FLOAT) {
                    float fv = (float)std::atof(v.c_str());
                    if (std::isfinite(fv)) *(float*)cf.ptr = std::max(cf.lo, std::min(cf.hi, fv));
                } else if (cf.type == CFG_HEX) {
                    int hv = (int)strtol(v.c_str(), nullptr, 16);
                    *(int*)cf.ptr = hv & 0xFFFFFF;
                }
                break;
            }
        }
    }
    fclose(f);
    g_uiLangRef = C.uiLang;
    return true;
}

inline bool DeleteConfig() {
    return DeleteFileW(GetConfigPath().c_str()) != 0;
}

} // namespace dz_mod
