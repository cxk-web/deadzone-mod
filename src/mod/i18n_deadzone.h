#pragma once
#include <string>
#include <cstring>
#include <cctype>
#include "../ue5/ue5_core.h"

namespace dz_mod {

// Language: 0=SC, 1=TC, 2=EN
inline int g_uiLangRef = 0;

inline const wchar_t* T(const wchar_t* sc, const wchar_t* tc, const wchar_t* en) {
    if (g_uiLangRef == 1) return tc;
    if (g_uiLangRef == 2) return en;
    return sc;
}

// Weapon ESP & Armory Sub-Category IDs (7 gun categories + armor/ability)
enum GunSubCat : int {
    GCAT_AR      = 0, // Assault Rifle (突击步枪)
    GCAT_DMR     = 1, // DMR / Sniper / Phase / Crossbow (射手/狙击)
    GCAT_LMG     = 2, // LMG / Minigun (机枪/加特林)
    GCAT_SMG     = 3, // SMG / Dual SMG (冲锋枪)
    GCAT_SHOTGUN = 4, // Shotgun (霰弹枪)
    GCAT_PISTOL  = 5, // Pistol / Revolver / HandCannon (手枪)
    GCAT_MELEE   = 6, // Quick Melee (近战武器)
    GCAT_COUNT   = 7
};

inline const wchar_t* GunCatLabel(int cat) {
    switch (cat) {
        case GCAT_AR:      return T(L"突击步枪", L"突擊步槍", L"Assault Rifle");
        case GCAT_DMR:     return T(L"射手/狙击", L"射手/狙擊", L"DMR / Sniper");
        case GCAT_LMG:     return T(L"机枪/加特林", L"機槍/加特林", L"LMG / Minigun");
        case GCAT_SMG:     return T(L"冲锋枪", L"衝鋒槍", L"SMG");
        case GCAT_SHOTGUN: return T(L"霰弹枪", L"霰彈槍", L"Shotgun");
        case GCAT_PISTOL:  return T(L"手枪", L"手槍", L"Pistol");
        case GCAT_MELEE:   return T(L"近战武器", L"近戰武器", L"Melee");
        default:           return T(L"其他", L"其他", L"Other");
    }
}

inline int ClassifyGunSubCat(const std::string& assetName, const std::vector<std::string>& tags) {
    auto hasTag = [&](const char* sub) {
        for (const auto& t : tags) if (t.find(sub) != std::string::npos) return true;
        return false;
    };
    if (hasTag("ID.Weapon.Melee") || assetName.find("QuickMelee") != std::string::npos) return GCAT_MELEE;
    if (hasTag("ID.Weapon.Shotgun") || assetName.find("Shotgun") != std::string::npos) return GCAT_SHOTGUN;
    if (hasTag("ID.Weapon.Sniper") || hasTag("ID.Weapon.Marksman") || hasTag("ID.Weapon.PhaseRifle") ||
        hasTag("ID.Weapon.Crossbow") || hasTag("ID.Weapon.LeverAction") ||
        assetName.find("Sniper") != std::string::npos || assetName.find("DMR") != std::string::npos ||
        assetName.find("PhaseRifle") != std::string::npos || assetName.find("Crossbow") != std::string::npos ||
        assetName.find("LeverAction") != std::string::npos) return GCAT_DMR;
    if (hasTag("ID.Weapon.LMG") || hasTag("ID.Weapon.EnergyLMG") || hasTag("ID.Weapon.Minigun") ||
        hasTag("ID.Weapon.PlasmaCycler") || assetName.find("LMG") != std::string::npos ||
        assetName.find("Minigun") != std::string::npos) return GCAT_LMG;
    if (hasTag("ID.Weapon.SMG") || assetName.find("SMG") != std::string::npos) return GCAT_SMG;
    if (hasTag("ID.Weapon.Pistol") || hasTag("ID.Weapon.Pulse.Pistol") || hasTag("ID.Weapon.Pulse.CyBiter") ||
        assetName.find("Pistol") != std::string::npos || assetName.find("Magnum") != std::string::npos ||
        assetName.find("HandCannon") != std::string::npos || assetName.find("Revolver") != std::string::npos ||
        assetName.find("CyBiter") != std::string::npos) return GCAT_PISTOL;
    return GCAT_AR;
}

inline const wchar_t* RarityName(int rar) {
    switch (rar) {
        case 1: return T(L"普通", L"普通", L"Common");
        case 2: return T(L"精良", L"精良", L"Uncommon");
        case 3: return T(L"稀有", L"稀有", L"Rare");
        case 4: return T(L"史诗", L"史詩", L"Epic");
        case 5: return T(L"传说", L"傳說", L"Legendary");
        case 6: return T(L"神话", L"神話", L"Mythical");
        default: return T(L"默认", L"預設", L"Default");
    }
}

inline int DefaultRarityRgb(int rar) {
    switch (rar) {
        case 1: return 0xC8CDD8; // Common
        case 2: return 0x52E07A; // Uncommon
        case 3: return 0x4BA8FF; // Rare
        case 4: return 0xB56BFF; // Epic
        case 5: return 0xFFB838; // Legendary
        case 6: return 0xFF4D7A; // Mythical
        default: return 0xE2E4F4;
    }
}

// Equipment Major Category in Armory
enum EquipMajorCat : int {
    EMAJ_PRIMARY   = 0, // 主武器 (EquipSlot.WeaponSlot.1)
    EMAJ_SECONDARY = 1, // 副武器 (EquipSlot.WeaponSlot.2)
    EMAJ_MELEE     = 2, // 近战武器 (EquipSlot.QuickMelee)
    EMAJ_ARMOR     = 3, // 护甲四件套 (EquipSlot.Armor.*)
    EMAJ_ABILITY   = 4, // 能力装备 (EquipSlot.Ability.1)
    EMAJ_COUNT     = 5
};

// 9 Elements for Damage & Element Sub-Page
enum ElemType : int {
    ELEM_CRYO = 0, ELEM_FIRE = 1, ELEM_LIGHTNING = 2,
    ELEM_VOID = 3, ELEM_RADIATION = 4, ELEM_PSIONIC = 5,
    ELEM_NANO = 6, ELEM_PLASMA = 7, ELEM_MAGNETIC = 8,
    ELEM_COUNT = 9
};

inline const wchar_t* ElemName(int e) {
    switch (e) {
        case ELEM_CRYO:      return T(L"冰霜 (粉碎/冻结)", L"冰霜 (粉碎/凍結)", L"Cryo");
        case ELEM_FIRE:      return T(L"火焰 (燃烧/点燃)", L"火焰 (燃燒/點燃)", L"Fire");
        case ELEM_LIGHTNING: return T(L"闪电 (电击/落雷)", L"閃電 (電擊/落雷)", L"Lightning");
        case ELEM_VOID:      return T(L"虚空 (腐化)", L"虛空 (腐化)", L"Void");
        case ELEM_RADIATION: return T(L"辐射 (辐照)", L"輻射 (輻照)", L"Radiation");
        case ELEM_PSIONIC:   return T(L"灵能 (碎裂)", L"靈能 (碎裂)", L"Psionic");
        case ELEM_NANO:      return T(L"纳米 (感染)", L"奈米 (感染)", L"Nano");
        case ELEM_PLASMA:    return T(L"等离子 (通量)", L"電漿 (通量)", L"Plasma");
        case ELEM_MAGNETIC:  return T(L"磁力 (磁化)", L"磁力 (磁化)", L"Magnetic");
        default:             return L"Elem";
    }
}

inline const wchar_t* ElemShortName(int e) {
    switch (e) {
        case ELEM_CRYO:      return T(L"冰霜", L"冰霜", L"Cryo");
        case ELEM_FIRE:      return T(L"火焰", L"火焰", L"Fire");
        case ELEM_LIGHTNING: return T(L"闪电", L"閃電", L"Light");
        case ELEM_VOID:      return T(L"虚空", L"虛空", L"Void");
        case ELEM_RADIATION: return T(L"辐射", L"輻射", L"Rad");
        case ELEM_PSIONIC:   return T(L"灵能", L"靈能", L"Psi");
        case ELEM_NANO:      return T(L"纳米", L"奈米", L"Nano");
        case ELEM_PLASMA:    return T(L"等离子", L"電漿", L"Plas");
        case ELEM_MAGNETIC:  return T(L"磁力", L"磁力", L"Mag");
        default:             return L"?";
    }
}

// Readable display name helper for Weapons, Armor, Affixes, Augments, Perks, Items, Echoes
inline std::wstring PrettyAssetName(const std::string& raw) {
    struct Entry { const char* k; const wchar_t* sc; const wchar_t* tc; const wchar_t* en; };
    static const Entry kMap[] = {
        // Primary Weapons
        {"Item_Gun_AssaultRifle_Upgradeable", L"突击步枪", L"突擊步槍", L"Assault Rifle"},
        {"Item_Gun_BurstRifle_Upgradeable",   L"连发步枪", L"連發步槍", L"Burst Rifle"},
        {"Item_Gun_HeavyAR_Upgradeable",      L"重型突击步枪", L"重型突擊步槍", L"Heavy AR"},
        {"Item_Gun_PulseRifle_Upgradeable",   L"脉冲步枪", L"脈衝步槍", L"Pulse Rifle"},
        {"Item_Gun_DMR_Upgradeable",          L"精准射手步枪", L"精準射手步槍", L"Marksman DMR"},
        {"Item_Gun_EnergyDMR_Upgradeable",    L"能量射手步枪", L"能量射手步槍", L"Energy DMR"},
        {"Item_Gun_PhaseRifle_Upgradeable",   L"相位步枪 (离子驱动器)", L"相位步槍", L"Phase Rifle"},
        {"Item_Gun_Sniper_Upgradeable",       L"狙击步枪", L"狙擊步槍", L"Sniper Rifle"},
        {"Item_Gun_Sniper_Headhunter_Upgradeable", L"猎头狙击步枪", L"獵頭狙擊步槍", L"Headhunter Sniper"},
        {"Item_Gun_LeverAction_Upgradeable",  L"杠杆步枪", L"槓桿步槍", L"Lever Action"},
        {"Item_Gun_Crossbow_Upgradeable",     L"战术弩", L"戰術弩", L"Crossbow"},
        {"Item_Gun_LMG_Upgradeable",          L"轻机枪", L"輕機槍", L"LMG"},
        {"Item_Gun_HeavyLMG_Upgradeable",     L"重型轻机枪", L"重型輕機槍", L"Heavy LMG"},
        {"Item_Gun_EnergyLMG_Upgradeable",    L"能量轻机枪", L"能量輕機槍", L"Energy LMG"},
        {"Item_Gun_Minigun_Upgradeable",      L"加特林机枪", L"加特林機槍", L"Minigun"},
        {"Item_Gun_EnergyMinigun_Upgradeable",L"等离子加特林", L"電漿加特林", L"Plasma Cycler"},
        {"Item_Gun_EnergySMG_Upgradeable",    L"能量冲锋枪", L"能量衝鋒槍", L"Energy SMG"},
        {"Item_Gun_PulseShotgun_Upgradeable", L"脉冲霰弹枪", L"脈衝霰彈槍", L"Pulse Shotgun"},
        {"Item_Gun_SlugShotgun_Upgradeable",  L"独头霰弹枪", L"獨頭霰彈槍", L"Slug Shotgun"},
        // Secondary Weapons
        {"Item_Gun_StarterPistol_Upgradeable",L"初始脉冲手枪", L"初始脈衝手槍", L"Starter Pistol"},
        {"Item_Gun_AutoPistol_Upgradeable",   L"全自动手枪", L"全自動手槍", L"Auto Pistol"},
        {"Item_Gun_BurstPistol_Upgradeable",  L"三连发手枪 (TRITEK)", L"三連發手槍", L"Burst Pistol"},
        {"Item_Gun_Magnum_Upgradeable",       L"马格南手枪", L"馬格南手槍", L"Magnum"},
        {"Item_Gun_HandCannon_Upgradeable",   L"手炮", L"手砲", L"Hand Cannon"},
        {"Item_Gun_PulsePistol_Upgradeable",  L"脉冲手枪", L"脈衝手槍", L"Pulse Pistol"},
        {"Item_Gun_Revolver_Upgradeable",     L"左轮手枪", L"左輪手槍", L"Revolver"},
        {"Item_Gun_CyBiter_Upgradeable",      L"赛博噬咬手枪", L"賽博噬咬手槍", L"CyBiter"},
        {"Item_Gun_SMG_Upgradeable",          L"副手冲锋枪", L"副手衝鋒槍", L"SMG"},
        {"Item_Gun_BurstSMG_Upgradeable",     L"战术连发冲锋枪", L"戰術連發衝鋒槍", L"Tactical SMG"},
        {"Item_Gun_DualSMG_Upgradeable",      L"双持冲锋枪", L"雙持衝鋒槍", L"Dual SMG"},
        {"Item_Gun_AutoShotgun_Upgradeable",  L"全自动霰弹枪", L"全自動霰彈槍", L"Auto Shotgun"},
        {"Item_Gun_DBShotgun_Upgradeable",    L"双管霰弹枪", L"雙管霰彈槍", L"Double Barrel"},
        // Melee
        {"Item_QuickMelee_Knife",             L"战术匕首", L"戰術匕首", L"Tactical Knife"},
        {"Item_QuickMelee_Katana",            L"武士刀", L"武士刀", L"Katana"},
        {"Item_QuickMelee_Axe",               L"战斧", L"戰斧", L"Battle Axe"},
        {"Item_QuickMelee_Hammer",            L"重型战锤", L"重型戰錘", L"War Hammer"},
        {"Item_QuickMelee_Polearm",           L"长柄战戟", L"長柄戰戟", L"Polearm"},
        // Armor 4-Piece
        {"Item_Armor_Helmet",                 L"护甲 · 头盔", L"護甲 · 頭盔", L"Armor: Helmet"},
        {"Item_Armor_Chest",                  L"护甲 · 胸甲", L"護甲 · 胸甲", L"Armor: Chest"},
        {"Item_Armor_Gloves",                 L"护甲 · 手套", L"護甲 · 手套", L"Armor: Gloves"},
        {"Item_Armor_Boots",                  L"护甲 · 靴子", L"護甲 · 靴子", L"Armor: Boots"},
        // Ability Slot 1
        {"Item_Ability_Grenade_Impact",       L"瞬爆手雷", L"瞬爆手雷", L"Impact Grenade"},
        {"Item_Ability_Grenade_Taunt",        L"诱饵手雷", L"誘餌手雷", L"Taunt Grenade"},
        {"Item_Ability_Convertible",          L"破片手雷", L"破片手雷", L"Frag Grenade"},
        {"Item_Ability_EnergyWard",           L"能量护盾装置", L"能量護盾裝置", L"Energy Ward"},
        // Key Affixes
        {"Affix_CryoFreeze",                  L"冰霜·冻结 [触发]", L"冰霜·凍結", L"Cryo Freeze"},
        {"Affix_CryoShatter",                 L"冰霜·粉碎 [触发]", L"冰霜·粉碎", L"Cryo Shatter"},
        {"Affix_CryoDamage",                  L"冰霜增伤", L"冰霜增傷", L"Cryo Damage"},
        {"Affix_FireIgnite",                  L"火焰·点燃 [触发]", L"火焰·點燃", L"Fire Ignite"},
        {"Affix_FireCombustion",              L"火焰·爆燃 [触发]", L"火焰·爆燃", L"Fire Combustion"},
        {"Affix_FireDamage",                  L"火焰增伤", L"火焰增傷", L"Fire Damage"},
        {"Affix_LightningChain",              L"闪电·连锁 [触发]", L"閃電·連鎖", L"Lightning Chain"},
        {"Affix_LightningBolt",               L"闪电·落雷 [触发]", L"閃電·落雷", L"Lightning Bolt"},
        {"Affix_LightningDamage",             L"闪电增伤", L"閃電增傷", L"Lightning Damage"},
        {"Affix_VoidTendrils",                L"虚空·触须 [触发]", L"虛空·觸鬚", L"Void Tendrils"},
        {"Affix_VoidSingularity",             L"虚空·奇点 [触发]", L"虛空·奇點", L"Void Singularity"},
        {"Affix_VoidDamage",                  L"虚空增伤", L"虛空增傷", L"Void Damage"},
        {"Affix_RadiationNova",               L"辐射·新星 [触发]", L"輻射·新星", L"Radiation Nova"},
        {"Affix_RadiationRay",                L"辐射·射线 [触发]", L"輻射·射線", L"Radiation Ray"},
        {"Affix_RadiationDamage",             L"辐射增伤", L"輻射增傷", L"Radiation Damage"},
        {"Affix_MagneticRepulsion",           L"磁力·斥力 [触发]", L"磁力·斥力", L"Magnetic Repulsion"},
        {"Affix_MagneticVise",                L"磁力·磁钳 [触发]", L"磁力·磁鉗", L"Magnetic Vise"},
        {"Affix_MagneticDamage",              L"磁力增伤", L"磁力增傷", L"Magnetic Damage"},
        {"Affix_NanoSwarm",                   L"纳米·蜂群 [触发]", L"奈米·蜂群", L"Nano Swarm"},
        {"Affix_NanoAmplifier",               L"纳米·增幅 [触发]", L"奈米·增幅", L"Nano Amplifier"},
        {"Affix_NanoDamage",                  L"纳米增伤", L"奈米增傷", L"Nano Damage"},
        {"Affix_PlasmaBall",                  L"等离子·电浆球 [触发]", L"電漿·球體", L"Plasma Ball"},
        {"Affix_PlasmaSeeker",                L"等离子·追踪弹 [触发]", L"電漿·追蹤", L"Plasma Seeker"},
        {"Affix_PlasmaDamage",                L"等离子增伤", L"電漿增傷", L"Plasma Damage"},
        {"Affix_PsionicDamage",               L"灵能增伤", L"靈能增傷", L"Psionic Damage"},
        {"Affix_CritChance",                  L"暴击率", L"暴擊率", L"Crit Chance"},
        {"Affix_CritDamage",                  L"暴击伤害", L"暴擊傷害", L"Crit Damage"},
        {"Affix_WeakpointDamage",             L"弱点伤害", L"弱點傷害", L"Weakpoint Dmg"},
        {"Affix_FireRate",                    L"射速提升", L"射速提升", L"Fire Rate"},
        {"Affix_ReloadSpeed",                 L"换弹速度", L"換彈速度", L"Reload Speed"},
        {"Affix_MagazineSize",                L"弹夹容量", L"彈夾容量", L"Magazine Size"},
        {"Affix_BulletRefund",                L"命中退弹", L"命中退彈", L"Bullet Refund"},
        {"Affix_MagRefund",                   L"击杀满弹", L"擊殺滿彈", L"Mag Refund"},
        {"Affix_DoubleShot",                  L"双倍射击", L"雙倍射擊", L"Double Shot"},
        {"Affix_Lifesteal",                   L"生命偷取", L"生命偷取", L"Lifesteal"},
        {"Affix_LifeLeech",                   L"生命汲取", L"生命汲取", L"Life Leech"},
        {"Affix_ShieldSiphon",                L"护盾吸取", L"護盾吸取", L"Shield Siphon"},
        {"Affix_ProcChance",                  L"触发几率", L"觸發機率", L"Proc Chance"},
        {"Affix_CloseRangeDamage",            L"近距增伤", L"近距增傷", L"Close Range Dmg"},
        {"Affix_LongRangeDamage",             L"远距增伤", L"遠距增傷", L"Long Range Dmg"},
        {"Affix_AimDamage",                   L"开镜增伤", L"開鏡增傷", L"ADS Damage"},
        {"Affix_HipfireDamage",               L"腰射增伤", L"腰射增傷", L"Hipfire Damage"},
        {"Affix_FirstShot",                   L"首发射击增伤", L"首發射擊增傷", L"First Shot"},
        {"Affix_LastShot",                    L"末发射击增伤", L"末發射擊增傷", L"Last Shot"},
        {"Affix_ConsecutiveShots",            L"连续命中增伤", L"連續命中增傷", L"Consecutive Shots"},
        {"Affix_SpreadReduction",             L"扩散缩减", L"擴散縮減", L"Spread Reduction"},
        {"Affix_AbilityCooldown",             L"技能冷却缩减", L"技能冷卻縮減", L"Ability Cooldown"},
        {"Affix_AbilityAoE",                  L"技能范围扩大", L"技能範圍擴大", L"Ability AoE"},
        {"Affix_MarkEnemies",                 L"标记敌人", L"標記敵人", L"Mark Enemies"},
        {"Affix_MarkerDamage",                L"标记增伤", L"標記增傷", L"Marker Damage"},
        {"Affix_ScrapDamage",                 L"废料增伤", L"廢料增傷", L"Scrap Damage"},
        // Core Augments
        {"Augment_Core_Aiming_I",             L"核心强化·精确瞄准 I", L"核心強化·精確瞄準 I", L"Core: Aiming I"},
        {"Augment_Core_Aiming_II",            L"核心强化·精确瞄准 II", L"核心強化·精確瞄準 II", L"Core: Aiming II"},
        {"Augment_Core_Ammo_I",               L"核心强化·弹药充沛 I", L"核心強化·彈藥充沛 I", L"Core: Ammo I"},
        {"Augment_Core_Ammo_II",              L"核心强化·弹药充沛 II", L"核心強化·彈藥充沛 II", L"Core: Ammo II"},
        {"Augment_Core_Hipfire_I",            L"核心强化·狂野腰射 I", L"核心強化·狂野腰射 I", L"Core: Hipfire I"},
        {"Augment_Core_Hipfire_II",           L"核心强化·狂野腰射 II", L"核心強化·狂野腰射 II", L"Core: Hipfire II"},
        {"Augment_Core_LongRange_I",          L"核心强化·远程狙击 I", L"核心強化·遠程狙擊 I", L"Core: Long Range I"},
        {"Augment_Core_LongRange_II",         L"核心强化·远程狙击 II", L"核心強化·遠程狙擊 II", L"Core: Long Range II"},
        {"Augment_Core_ShortRange_I",         L"核心强化·近战突击 I", L"核心強化·近戰突擊 I", L"Core: Short Range I"},
        {"Augment_Core_ShortRange_II",        L"核心强化·近战突击 II", L"核心強化·近戰突擊 II", L"Core: Short Range II"},
        {"Augment_Exotic_Heresy",             L"异域强化·异端", L"異域強化·異端", L"Exotic: Heresy"},
        {"Augment_Mission_Heresy",            L"任务强化·异端", L"任務強化·異端", L"Mission: Heresy"},
    };
    for (const auto& e : kMap) {
        if (raw == e.k) return T(e.sc, e.tc, e.en);
    }
    // Clean fallback formatting: strip common prefixes & underscores
    std::string s = raw;
    const char* prefixes[] = {"Item_Gun_", "Item_Echo_", "Item_QuickMelee_", "Item_", "Affix_", "WeaponMod_", "Perk_V2_", "Augment_", "BotData_"};
    for (const char* p : prefixes) {
        size_t n = std::strlen(p);
        if (s.rfind(p, 0) == 0) { s = s.substr(n); break; }
    }
    size_t u = s.find("_Upgradeable");
    if (u != std::string::npos) s.erase(u, 12);
    for (char& ch : s) if (ch == '_') ch = ' ';
    return ue5::Utf8ToWide(s);
}

// Equipment EPlayerAttributeType labels (for Armor & Weapon custom attributes)
struct EquipAttrDef {
    uint8_t type;
    const wchar_t* sc;
    const wchar_t* tc;
    const wchar_t* en;
    float defVal;
    bool  isPct;
};

inline const EquipAttrDef kEquipAttrDefs[] = {
    { 8,  L"最大生命 (MXH)", L"最大生命", L"Max Health",    25.f, false },
    { 9,  L"最大护盾 (MXS)", L"最大護盾", L"Max Shield",    20.f, false },
    { 25, L"护甲值 (ARM)",   L"護甲值",   L"Armor Rating",  15.f, false },
    { 12, L"护盾充能 (SRS)", L"護盾充能", L"Shield Regen",   0.25f, true },
    { 13, L"充能延迟 (SRD)", L"充能延遲", L"Shield Delay",  -0.25f, true },
    { 10, L"移动速度 (MMS)", L"移動速度", L"Move Speed",     0.15f, true },
    { 11, L"冷却缩减 (CDR)", L"冷卻縮減", L"Cooldown Red",   0.20f, true },
    { 17, L"暴击率 (CRC)",   L"暴擊率",   L"Crit Chance",    0.15f, true },
    { 18, L"暴击伤害 (CRD)", L"暴擊傷害", L"Crit Damage",    0.35f, true },
    { 15, L"爆头伤害 (HSM)", L"爆頭傷害", L"Headshot Dmg",   0.30f, true },
    { 3,  L"射速 (FRR)",     L"射速",     L"Fire Rate",      0.20f, true },
    { 4,  L"换弹速度 (RLS)", L"換彈速度", L"Reload Speed",   0.25f, true },
    { 5,  L"弹夹容量 (MAG)", L"彈夾容量", L"Magazine Size",  0.30f, true },
    { 22, L"元素伤害 (EDM)", L"元素傷害", L"Elem Damage",    0.25f, true },
    { 23, L"元素触发 (EPC)", L"元素觸發", L"Elem Proc",      0.25f, true },
    { 24, L"技能伤害 (ADM)", L"技能傷害", L"Ability Dmg",    0.30f, true },
};
constexpr int kEquipAttrDefCount = (int)(sizeof(kEquipAttrDefs) / sizeof(kEquipAttrDefs[0]));

} // namespace dz_mod
