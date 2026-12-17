#pragma once
#include <set>
#include <vector>
#include <string>
#include <algorithm>
#include "ui_widgets.h"

namespace dz_mod {

enum PageId : int {
    PAGE_ESP_ENEMY     = 0,
    PAGE_ESP_WEAPON    = 1,
    PAGE_AIM           = 2,
    PAGE_BT            = 3,
    PAGE_WEAPON        = 4,
    PAGE_DMG_ELEM      = 5,
    PAGE_REWARDS       = 6,
    PAGE_ARMORY        = 7,
    PAGE_ENEMY_ATTR    = 8,
    PAGE_WAVE_CTRL     = 9,
    PAGE_ENEMY_SUMM    = 10,
    PAGE_PLAYER_SHIELD = 11,
    PAGE_MOVEMENT      = 12,
    PAGE_COOP_PLAYERS  = 13,
    PAGE_COOP_FUN      = 14,
    PAGE_CONFIG        = 15,
    PAGE_COLORS        = 16
};

// ---- Persistent UI Sub-Page State ----
inline int   g_dmgSubTab     = 0;  // 0=Core/Crit, 1=Weapon Categories
inline int   g_elemSel       = 0;  // 0..8 selected element

inline int   g_rewTab        = 0;  // 0=Augment, 1=Item, 2=Perk, 3=SuperItem
inline int   g_rewFilter     = 0;  // Sub-filter for Items (rarity) or Perks (parent/child)
inline int   g_rewPage       = 0;
inline int   g_rewSelIdx     = 0;

inline int   g_armMajor      = 0;  // 0=Primary, 1=Secondary, 2=Melee, 3=Armor, 4=Ability
inline int   g_armSubFilter  = -1; // -1=All, 0..6 GunSubCat
inline int   g_armPage       = 0;
inline int   g_armSelIdx     = 0;
inline int   g_armCustomTab  = 0;  // 0=Base/Stars, 1=Affixes/Mods, 2=EquipAttrs
inline int   g_armRarity     = 5;  // 1..6 (default Legendary)
inline int   g_armUpgradeLv  = 10; // 1..20
inline int   g_armSanctityLv = 0;  // 0..5
inline float g_armArmorVal   = 80.f;
inline float g_armPowerVal   = 5.f;
inline float g_armAffixChance = 100.f; // %
inline bool  g_armSwapNow    = true;
inline int   g_armAffixFilter = 0; // 0=All, 1=Elem, 2=Affix, 3=WeaponMod
inline int   g_armAffixPage  = 0;
inline std::set<int> g_armSelectedAffixes;
inline int   g_armAttrPage   = 0;
inline float g_armAttrScale  = 2.0f;
inline std::set<int> g_armSelectedAttrs;

inline int   g_botTierFilter = 0;  // 0=All, 1=Regular, 2=Elite, 3=Boss
inline int   g_botPage       = 0;
inline int   g_botSelIdx     = 0;
inline int   g_botSpawnCnt   = 1;
inline int   g_coopSelIdx    = 0;

inline void DrawPaginationBar(Graphics& g, float x, float y, float w, int* page, int totalPages) {
    if (totalPages < 1) totalPages = 1;
    if (*page >= totalPages) *page = totalPages - 1;
    if (*page < 0) *page = 0;
    float bw = 82.f;
    if (Button(g, x, y, bw, T(L"< 上一页", L"< 上一頁", L"< Prev"), 30.f)) {
        if (*page > 0) --(*page);
    }
    wchar_t pb[32]; swprintf(pb, 32, L"%d / %d", *page + 1, totalPages);
    Text(g, pb, RectF(x + bw, y, w - bw * 2.f, 30.f), DimC(), g_fontSB, true);
    if (Button(g, x + w - bw, y, bw, T(L"下一页 >", L"下一頁 >", L"Next >"), 30.f)) {
        if (*page + 1 < totalPages) ++(*page);
    }
}

// =========================================================================
// PAGE 0: ENEMY ESP (Strictly Independent)
// =========================================================================
inline void PageEspEnemy(Graphics& g, float x, float y, float w, float /*h*/) {
    float colW = (w - 16.f) * 0.5f, rx = x + colW + 16.f;
    float ly = y, ry = y;

    SectionTitle(g, x, ly, colW, T(L"敌人 ESP 总控（完全独立）", L"敵人 ESP 總控（完全獨立）", L"Enemy ESP Master (Independent)"));
    ly += 30.f;
    Toggle(g, x, ly, colW, T(L"开启敌人 ESP", L"開啟敵人 ESP", L"Enable Enemy ESP"), &C.espEnemy); ly += 42.f;
    Toggle(g, x, ly, colW, T(L"2D 方框", L"2D 方框", L"2D Box"), &C.espBox2D); ly += 42.f;
    Toggle(g, x, ly, colW, T(L"3D 立体方框 (OBB)", L"3D 立體方框 (OBB)", L"3D OBB Box"), &C.espBox3D); ly += 42.f;
    Toggle(g, x, ly, colW, T(L"可见性变色 (绿/红)", L"可見性變色 (綠/紅)", L"Visibility Color"), &C.espVisCheck); ly += 42.f;
    Toggle(g, x, ly, colW, T(L"头部/弱点红点", L"頭部/弱點紅點", L"Head / Weakpoint Dot"), &C.espHeadDot); ly += 42.f;
    Toggle(g, x, ly, colW, T(L"顶部灵动岛计数", L"頂部靈動島計數", L"Dynamic Island Counter"), &C.espIsland); ly += 42.f;
    Toggle(g, x, ly, colW, T(L"敌人射线 (Rays)", L"敵人射線 (Rays)", L"Enemy Snaplines"), &C.espRays);

    SectionTitle(g, rx, ry, colW, T(L"信息与血盾条", L"資訊與血盾條", L"Info & Health/Shield Bars"));
    ry += 30.f;
    Toggle(g, rx, ry, colW, T(L"敌人名称 (Boss 高亮)", L"敵人名稱 (Boss 高亮)", L"Enemy Name (Boss Highlight)"), &C.espName); ry += 42.f;
    Toggle(g, rx, ry, colW, T(L"显示距离 (m)", L"顯示距離 (m)", L"Show Distance (m)"), &C.espDist); ry += 42.f;
    Toggle(g, rx, ry, colW, T(L"血量/护盾数值", L"血量/護盾數值", L"HP & Shield Text"), &C.espHpText); ry += 42.f;
    Toggle(g, rx, ry, colW, T(L"自适应血条", L"自適應血條", L"Adaptive HP Bar"), &C.espHpBar); ry += 42.f;
    Toggle(g, rx, ry, colW, T(L"敌方护盾条", L"敵方護盾條", L"Enemy Shield Bar"), &C.espShieldBar); ry += 46.f;
    SliderReset(g, rx, ry, colW, T(L"最大绘制距离", L"最大繪製距離", L"Max Distance"), &C.espEnemyMaxDist, 20.f, 400.f, L"%.0f m", 180.f);
}

// =========================================================================
// PAGE 1: WEAPON ESP (Strictly Independent Secondary Sub-Page!)
// =========================================================================
inline void PageEspWeapon(Graphics& g, float x, float y, float w, float /*h*/) {
    float colW = (w - 16.f) * 0.5f, rx = x + colW + 16.f;
    float ly = y, ry = y;

    SectionTitle(g, x, ly, colW, T(L"枪械 ESP 总控（与敌人 ESP 独立）", L"槍械 ESP 總控（與敵人 ESP 獨立）", L"Weapon ESP Master (Independent)"));
    ly += 30.f;
    Toggle(g, x, ly, colW, T(L"开启枪械 ESP", L"開啟槍械 ESP", L"Enable Weapon ESP"), &C.espWeapon); ly += 42.f;
    Toggle(g, x, ly, colW, T(L"枪械标记框", L"槍械標記框", L"Weapon Box Marker"), &C.espWepBox); ly += 42.f;
    Toggle(g, x, ly, colW, T(L"武器名称", L"武器名稱", L"Weapon Name"), &C.espWepName); ly += 42.f;
    Toggle(g, x, ly, colW, T(L"品类/等级/品质标签", L"品類/等級/品質標籤", L"Category / Lv / Rarity"), &C.espWepStats); ly += 42.f;
    Toggle(g, x, ly, colW, T(L"显示距离 (m)", L"顯示距離 (m)", L"Show Distance"), &C.espWepDist); ly += 42.f;
    Toggle(g, x, ly, colW, T(L"枪械引导射线", L"槍械引導射線", L"Weapon Snaplines"), &C.espWepRays); ly += 48.f;

    SectionTitle(g, x, ly, colW, T(L"场景来源筛选", L"場景來源篩選", L"World Source Filter"));
    ly += 28.f;
    float hw = (colW - 8.f) * 0.5f;
    Toggle(g, x,          ly, hw, T(L"地面掉落枪", L"地面掉落槍", L"Ground Drops"),  &C.espWepShowDrops,  34.f);
    Toggle(g, x + hw + 8, ly, hw, T(L"武器奖励球", L"武器獎勵球", L"Wep Bundles"),   &C.espWepShowBundle, 34.f); ly += 40.f;
    Toggle(g, x,          ly, hw, T(L"武器制造台", L"武器製造台", L"Fabricators"),   &C.espWepShowFab,    34.f);
    Toggle(g, x + hw + 8, ly, hw, T(L"未开补给箱", L"未開補給箱", L"Loot Crates"),   &C.espWepShowCrate,  34.f);

    // Right Column: 7 Weapon Category Checkboxes + Rarity + Distance
    SectionTitle(g, rx, ry, colW, T(L"枪械种类筛选（可按类独立开关）", L"槍械種類篩選（可按類獨立開關）", L"Weapon Category Filter"));
    ry += 30.f;
    for (int i = 0; i < GCAT_COUNT; ++i) {
        Toggle(g, rx, ry, colW, GunCatLabel(i), &C.espWepCat[i], 34.f);
        ry += 39.f;
    }
    if (Button(g, rx,          ry, hw, T(L"全选种类", L"全選種類", L"Select All"), 32.f)) {
        for (int i = 0; i < GCAT_COUNT; ++i) C.espWepCat[i] = true;
    }
    if (Button(g, rx + hw + 8, ry, hw, T(L"清空种类", L"清空種類", L"Clear All"), 32.f)) {
        for (int i = 0; i < GCAT_COUNT; ++i) C.espWepCat[i] = false;
    }
    ry += 40.f;

    Text(g, T(L"最低显示品质", L"最低顯示品質", L"Min Rarity"), RectF(rx + 2.f, ry, colW, 20.f), SecC(), g_fontS);
    ry += 24.f;
    static const wchar_t* kRarS[6] = { L"普", L"精", L"稀", L"史", L"传", L"神" };
    int rSel = std::max(0, std::min(5, C.espWepMinRarity - 1));
    SegmentedRow(g, rx, ry, colW, kRarS, 6, &rSel, 30.f);
    C.espWepMinRarity = rSel + 1;
    ry += 38.f;
    SliderReset(g, rx, ry, colW, T(L"枪械最大距离", L"槍械最大距離", L"Weapon Max Dist"), &C.espWepMaxDist, 20.f, 400.f, L"%.0f m", 150.f);
}

// =========================================================================
// PAGE 2: AIMBOT
// =========================================================================
inline void PageAim(Graphics& g, float x, float y, float w, float /*h*/) {
    float colW = (w - 16.f) * 0.5f, rx = x + colW + 16.f;
    float ly = y, ry = y;

    SectionTitle(g, x, ly, colW, T(L"自瞄核心开关", L"自瞄核心開關", L"Aimbot Core"));
    ly += 30.f;
    Toggle(g, x, ly, colW, T(L"开启自瞄 (125Hz 预判)", L"開啟自瞄 (125Hz 預判)", L"Enable Aimbot"), &C.aimEnabled); ly += 42.f;
    Toggle(g, x, ly, colW, T(L"仅瞄准可见目标", L"僅瞄準可見目標", L"Visible Only"), &C.aimVisOnly); ly += 42.f;
    Toggle(g, x, ly, colW, T(L"锁头自动开火", L"鎖頭自動開火", L"Auto Fire on Lock"), &C.aimAutoFire); ly += 42.f;
    Toggle(g, x, ly, colW, T(L"绘制自瞄范围圆", L"繪製自瞄範圍圓", L"Draw FOV Circle"), &C.aimDrawFov); ly += 42.f;
    Toggle(g, x, ly, colW, T(L"绘制锁定引导线", L"繪製鎖定引導線", L"Draw Lock Line"), &C.aimDrawLine); ly += 46.f;
    SliderReset(g, x, ly, colW, T(L"自瞄 FOV 半径", L"自瞄 FOV 半徑", L"Aim FOV Radius"), &C.aimFov, 20.f, 600.f, L"%.0f px", 180.f); ly += 52.f;
    SliderReset(g, x, ly, colW, T(L"平滑追踪强度", L"平滑追蹤強度", L"Aim Strength"), &C.aimStrength, 0.5f, 10.f, L"%.1f", 6.0f);

    SectionTitle(g, rx, ry, colW, T(L"部位、优先级与触发键", L"部位、優先級與觸發鍵", L"Target & Trigger"));
    ry += 30.f;
    Text(g, T(L"目标筛选优先级", L"目標篩選優先級", L"Target Priority"), RectF(rx + 2, ry, colW, 20), DimC(), g_fontS); ry += 24.f;
    const wchar_t* kPrio[2] = { T(L"准星最近", L"準星最近", L"Crosshair"), T(L"距离最近", L"距離最近", L"Distance") };
    SegmentedRow(g, rx, ry, colW, kPrio, 2, &C.aimPriority); ry += 44.f;

    Text(g, T(L"锁定骨骼部位", L"鎖定骨骼部位", L"Aim Bone"), RectF(rx + 2, ry, colW, 20), DimC(), g_fontS); ry += 24.f;
    const wchar_t* kBone[3] = { T(L"头部/弱点", L"頭部/弱點", L"Head"), T(L"胸部", L"胸部", L"Chest"), T(L"下肢", L"下肢", L"Legs") };
    SegmentedRow(g, rx, ry, colW, kBone, 3, &C.aimBone); ry += 44.f;

    Text(g, T(L"触发方式", L"觸發方式", L"Trigger Mode"), RectF(rx + 2, ry, colW, 20), DimC(), g_fontS); ry += 24.f;
    const wchar_t* kTrig[5] = { T(L"开火", L"開火", L"Fire"), T(L"开镜", L"開鏡", L"ADS"), T(L"开火+开镜", L"開火+開鏡", L"Fire&ADS"), T(L"常驻", L"常駐", L"Always"), T(L"自定义", L"自訂", L"Key") };
    SegmentedRow(g, rx, ry, colW, kTrig, 5, &C.aimTrigMode); ry += 46.f;

    HotkeyBar(g, rx, ry, colW, T(L"自定义自瞄热键", L"自訂自瞄熱鍵", L"Custom Aim Key"), C.aimKey, &g_bindAimKey);
}

// =========================================================================
// PAGE 3: SILENT BULLET TRACKING
// =========================================================================
inline void PageBulletTrack(Graphics& g, float x, float y, float w, float /*h*/) {
    float colW = (w - 16.f) * 0.5f, rx = x + colW + 16.f;
    float ly = y, ry = y;

    SectionTitle(g, x, ly, colW, T(L"静默子弹追踪（不晃动视角）", L"靜默子彈追蹤（不晃動視角）", L"Silent Bullet Tracking"));
    ly += 30.f;
    Toggle(g, x, ly, colW, T(L"开启静默子弹追踪", L"開啟靜默子彈追蹤", L"Enable Bullet Tracking"), &C.btEnabled); ly += 42.f;
    Toggle(g, x, ly, colW, T(L"仅追踪可见目标", L"僅追蹤可見目標", L"Visible Only"), &C.btVisOnly); ly += 42.f;
    Toggle(g, x, ly, colW, T(L"绘制追踪范围圆", L"繪製追蹤範圍圓", L"Draw Track FOV"), &C.btDrawFov); ly += 42.f;
    Toggle(g, x, ly, colW, T(L"绘制追踪目标线", L"繪製追蹤目標線", L"Draw Track Line"), &C.btDrawLine); ly += 46.f;
    SliderReset(g, x, ly, colW, T(L"追踪 FOV 半径", L"追蹤 FOV 半徑", L"Track FOV Radius"), &C.btFov, 20.f, 700.f, L"%.0f px", 220.f); ly += 52.f;
    SliderReset(g, x, ly, colW, T(L"追踪命中概率", L"追蹤命中機率", L"Hit Chance"), &C.btChance, 0.f, 100.f, L"%.0f%%", 100.f);

    SectionTitle(g, rx, ry, colW, T(L"追踪部位与触发方式", L"追蹤部位與觸發方式", L"Track Target & Trigger"));
    ry += 30.f;
    Text(g, T(L"目标优先级", L"目標優先級", L"Priority"), RectF(rx + 2, ry, colW, 20), DimC(), g_fontS); ry += 24.f;
    const wchar_t* kPrio[2] = { T(L"准星最近", L"準星最近", L"Crosshair"), T(L"距离最近", L"距離最近", L"Distance") };
    SegmentedRow(g, rx, ry, colW, kPrio, 2, &C.btPriority); ry += 44.f;

    Text(g, T(L"命中部位", L"命中部位", L"Hit Bone"), RectF(rx + 2, ry, colW, 20), DimC(), g_fontS); ry += 24.f;
    const wchar_t* kBone[3] = { T(L"头部/弱点", L"頭部/弱點", L"Head"), T(L"胸部", L"胸部", L"Chest"), T(L"下肢", L"下肢", L"Legs") };
    SegmentedRow(g, rx, ry, colW, kBone, 3, &C.btBone); ry += 44.f;

    Text(g, T(L"触发方式", L"觸發方式", L"Trigger Mode"), RectF(rx + 2, ry, colW, 20), DimC(), g_fontS); ry += 24.f;
    const wchar_t* kTrig[5] = { T(L"开火", L"開火", L"Fire"), T(L"开镜", L"開鏡", L"ADS"), T(L"开火+开镜", L"開火+開鏡", L"Fire&ADS"), T(L"常驻", L"常駐", L"Always"), T(L"自定义", L"自訂", L"Key") };
    SegmentedRow(g, rx, ry, colW, kTrig, 5, &C.btTrigMode); ry += 46.f;

    HotkeyBar(g, rx, ry, colW, T(L"自定义追踪热键", L"自訂追蹤熱鍵", L"Custom Track Key"), C.btKey, &g_bindBtKey);
}

// =========================================================================
// PAGE 4: WEAPON TUNING & COOLDOWNS (Includes Dash No-CD!)
// =========================================================================
inline void PageWeapon(Graphics& g, float x, float y, float w, float /*h*/) {
    float colW = (w - 16.f) * 0.5f, rx = x + colW + 16.f;
    float ly = y, ry = y;

    SectionTitle(g, x, ly, colW, T(L"弹药、手感与无冷却", L"彈藥、手感與無冷卻", L"Ammo, Handling & Cooldowns"));
    ly += 30.f;
    Toggle(g, x, ly, colW, T(L"无限弹夹 (不消耗弹药)", L"無限彈夾 (不消耗彈藥)", L"Infinite Magazine"), &C.infMag); ly += 46.f;
    Toggle(g, x, ly, colW, T(L"无后坐力 (零枪口上跳)", L"無後座力 (零槍口上跳)", L"No Recoil"), &C.noRecoil); ly += 46.f;
    Toggle(g, x, ly, colW, T(L"无子弹扩散 (激光准度)", L"無子彈擴散 (雷射準度)", L"No Spread"), &C.noSpread); ly += 46.f;
    Toggle(g, x, ly, colW, T(L"技能与手雷无冷却", L"技能與手雷無冷卻", L"Ability & Grenade No-CD"), &C.skillNoCD);

    SectionTitle(g, rx, ry, colW, T(L"武器倍率调校", L"武器倍率調校", L"Weapon Multipliers"));
    ry += 30.f;
    SliderReset(g, rx, ry, colW, T(L"全武器伤害倍率", L"全武器傷害倍率", L"All Weapons Dmg"), &C.wepDmgMult, 0.5f, 30.f, L"x%.1f", 1.f); ry += 52.f;
    SliderReset(g, rx, ry, colW, T(L"武器射速倍率", L"武器射速倍率", L"Fire Rate Mult"), &C.wepFireRateMult, 0.5f, 8.f, L"x%.2f", 1.f); ry += 52.f;
    SliderReset(g, rx, ry, colW, T(L"换弹速度倍率", L"換彈速度倍率", L"Reload Speed Mult"), &C.wepReloadMult, 0.5f, 8.f, L"x%.2f", 1.f); ry += 56.f;

    if (Button(g, rx, ry, colW, T(L"立即补满弹药", L"立即補滿彈藥", L"Refill Ammo Now"), 38.f, true)) {
        QueueSimpleJob(JOB_REFILL_AMMO);
        ShowToast(T(L"已请求补满弹药", L"已請求補滿彈藥", L"Ammo refilled"));
    }
    ry += 46.f;
    HotkeyBar(g, rx, ry, colW, T(L"一键补弹全局热键", L"一鍵補彈全域熱鍵", L"Refill Ammo Hotkey"), C.refillKey, &g_bindRefillKey);
}

// =========================================================================
// PAGE 5: DAMAGE & 9-ELEMENT STATS (User Fig. 2)
// =========================================================================
inline void PageDmgElement(Graphics& g, float x, float y, float w, float /*h*/) {
    float colW = (w - 16.f) * 0.5f, rx = x + colW + 16.f;

    // Top Master Bar
    Toggle(g, x, y, colW, T(L"启用自定义伤害与元素属性", L"啟用自訂傷害與元素屬性", L"Enable Custom Damage & Element Stats"), &C.customDmgStats, 38.f);
    if (Button(g, rx, y, colW, T(L"一键重置全部伤害与元素倍率", L"一鍵重置全部傷害與元素倍率", L"Reset All Damage & Element Stats"), 38.f)) {
        C.critChancePct = 0.f; C.critDmgMult = C.weakpointDmgMult = C.headshotDmgMult = C.globalDmgMult = 1.f;
        C.primaryDmgMult = C.secondaryDmgMult = C.meleeDmgMult = C.adsDmgMult = C.hipfireDmgMult = 1.f;
        C.aoeDmgMult = C.aoeRadiusMult = C.abilityDmgMult = C.grenadeDmgMult = 1.f;
        C.allElemDmgMult = C.allElemProcChance = C.allElemProcDmgMult = C.allElemDurationMult = C.allElemPotencyMult = 1.f;
        for (int i = 0; i < ELEM_COUNT; ++i) { C.elemDmgMult[i] = C.elemProcChance[i] = C.elemProcDmg[i] = 1.f; }
        ShowToast(T(L"已恢复全部伤害属性默认值", L"已恢復全部傷害屬性預設值", L"All damage stats reset"));
    }

    float ly = y + 48.f, ry = y + 48.f;

    // Left Column: Core Crit / Weakpoint / Weapon Category Damage (2 sub-tabs for zero overflow)
    SectionTitle(g, x, ly, colW, T(L"暴击、弱点与分类伤害", L"暴擊、弱點與分類傷害", L"Crit, Weakpoint & Category Damage"));
    ly += 28.f;
    const wchar_t* kDmgSub[2] = { T(L"暴击 / 弱点 / 全局", L"暴擊 / 弱點 / 全域", L"Crit / Weakpoint"), T(L"武器 / 技能 / 姿态", L"武器 / 技能 / 姿態", L"Weapon / Skill") };
    SegmentedRow(g, x, ly, colW, kDmgSub, 2, &g_dmgSubTab, 30.f);
    ly += 38.f;

    if (g_dmgSubTab == 0) {
        SliderReset(g, x, ly, colW, T(L"额外暴击率 (%)", L"額外暴擊率 (%)", L"Bonus Crit Chance"), &C.critChancePct, 0.f, 200.f, L"+%.0f%%", 0.f, 42.f); ly += 48.f;
        SliderReset(g, x, ly, colW, T(L"暴击伤害倍率", L"暴擊傷害倍率", L"Crit Damage"), &C.critDmgMult, 1.f, 20.f, L"x%.1f", 1.f, 42.f); ly += 48.f;
        SliderReset(g, x, ly, colW, T(L"弱点伤害倍率", L"弱點傷害倍率", L"Weakpoint Damage"), &C.weakpointDmgMult, 1.f, 20.f, L"x%.1f", 1.f, 42.f); ly += 48.f;
        SliderReset(g, x, ly, colW, T(L"爆头伤害倍率", L"爆頭傷害倍率", L"Headshot Damage"), &C.headshotDmgMult, 1.f, 20.f, L"x%.1f", 1.f, 42.f); ly += 48.f;
        SliderReset(g, x, ly, colW, T(L"全局总伤害倍率", L"全域總傷害倍率", L"Global Damage"), &C.globalDmgMult, 1.f, 50.f, L"x%.1f", 1.f, 42.f); ly += 48.f;
        SliderReset(g, x, ly, colW, T(L"范围 (AOE) 伤害", L"範圍 (AOE) 傷害", L"AOE Damage"), &C.aoeDmgMult, 1.f, 20.f, L"x%.1f", 1.f, 42.f); ly += 48.f;
        SliderReset(g, x, ly, colW, T(L"范围 (AOE) 半径", L"範圍 (AOE) 半徑", L"AOE Radius"), &C.aoeRadiusMult, 1.f, 5.f, L"x%.2f", 1.f, 42.f);
    } else {
        SliderReset(g, x, ly, colW, T(L"主武器伤害倍率", L"主武器傷害倍率", L"Primary Weapon Dmg"), &C.primaryDmgMult, 1.f, 20.f, L"x%.1f", 1.f, 42.f); ly += 48.f;
        SliderReset(g, x, ly, colW, T(L"副武器伤害倍率", L"副武器傷害倍率", L"Secondary Weapon Dmg"), &C.secondaryDmgMult, 1.f, 20.f, L"x%.1f", 1.f, 42.f); ly += 48.f;
        SliderReset(g, x, ly, colW, T(L"近战武器伤害倍率", L"近戰武器傷害倍率", L"Melee Damage"), &C.meleeDmgMult, 1.f, 20.f, L"x%.1f", 1.f, 42.f); ly += 48.f;
        SliderReset(g, x, ly, colW, T(L"开镜瞄准 (ADS) 伤害", L"開鏡瞄準 (ADS) 傷害", L"ADS Damage"), &C.adsDmgMult, 1.f, 20.f, L"x%.1f", 1.f, 42.f); ly += 48.f;
        SliderReset(g, x, ly, colW, T(L"腰射 (Hipfire) 伤害", L"腰射 (Hipfire) 傷害", L"Hipfire Damage"), &C.hipfireDmgMult, 1.f, 20.f, L"x%.1f", 1.f, 42.f); ly += 48.f;
        SliderReset(g, x, ly, colW, T(L"技能伤害倍率", L"技能傷害倍率", L"Ability Damage"), &C.abilityDmgMult, 1.f, 20.f, L"x%.1f", 1.f, 42.f); ly += 48.f;
        SliderReset(g, x, ly, colW, T(L"手雷伤害倍率", L"手雷傷害倍率", L"Grenade Damage"), &C.grenadeDmgMult, 1.f, 20.f, L"x%.1f", 1.f, 42.f);
    }

    // Right Column: Global Element Stats + 9-Element Independent Selector
    SectionTitle(g, rx, ry, colW, T(L"全局元素与 9 大单元素独立调校", L"全域元素與 9 大單元素獨立調校", L"Global & 9-Element Tuning"));
    ry += 28.f;
    SliderReset(g, rx, ry, colW, T(L"全元素伤害倍率", L"全元素傷害倍率", L"All Element Dmg"), &C.allElemDmgMult, 1.f, 25.f, L"x%.1f", 1.f, 40.f); ry += 45.f;
    SliderReset(g, rx, ry, colW, T(L"全局元素触发几率", L"全域元素觸發機率", L"All Elem Proc Chance"), &C.allElemProcChance, 1.f, 20.f, L"x%.1f", 1.f, 40.f); ry += 45.f;
    SliderReset(g, rx, ry, colW, T(L"全局元素触发伤害", L"全域元素觸發傷害", L"All Elem Proc Dmg"), &C.allElemProcDmgMult, 1.f, 25.f, L"x%.1f", 1.f, 40.f); ry += 45.f;
    SliderReset(g, rx, ry, colW, T(L"异常持续时间倍率", L"異常持續時間倍率", L"Debuff Duration"), &C.allElemDurationMult, 1.f, 10.f, L"x%.1f", 1.f, 40.f); ry += 45.f;
    SliderReset(g, rx, ry, colW, T(L"异常效果强度倍率", L"異常效果強度倍率", L"Debuff Potency"), &C.allElemPotencyMult, 1.f, 10.f, L"x%.1f", 1.f, 40.f); ry += 50.f;

    // 3x3 grid of 9 Element Chips
    float cw3 = (colW - 10.f) / 3.f;
    for (int i = 0; i < ELEM_COUNT; ++i) {
        int r = i / 3, c = i % 3;
        if (ChipButton(g, rx + c * (cw3 + 5.f), ry + r * 30.f, cw3, ElemShortName(i), g_elemSel == i, 26.f)) {
            g_elemSel = i;
        }
    }
    ry += 96.f;
    Text(g, ElemName(g_elemSel), RectF(rx + 2, ry, colW, 20), ValueC(), g_fontS); ry += 24.f;
    SliderReset(g, rx, ry, colW, T(L"单元素伤害倍率", L"單元素傷害倍率", L"Element Damage"), &C.elemDmgMult[g_elemSel], 1.f, 25.f, L"x%.1f", 1.f, 40.f); ry += 44.f;
    SliderReset(g, rx, ry, colW, T(L"单元素触发几率", L"單元素觸發機率", L"Element Proc Chance"), &C.elemProcChance[g_elemSel], 1.f, 20.f, L"x%.1f", 1.f, 40.f); ry += 44.f;
    SliderReset(g, rx, ry, colW, T(L"单元素触发伤害", L"單元素觸發傷害", L"Element Proc Dmg"), &C.elemProcDmg[g_elemSel], 1.f, 25.f, L"x%.1f", 1.f, 40.f);
}

// =========================================================================
// PAGE 6: 4 REWARD SYSTEMS (Augments, Items, Perks, Super Items)
// =========================================================================
inline void PageRewards(Graphics& g, float x, float y, float w, float /*h*/) {
    float colW = (w - 16.f) * 0.5f, rx = x + colW + 16.f;

    // Top 4-Tab Selector
    const wchar_t* kRewTabs[4] = {
        T(L"强化奖励 (Augment)", L"強化獎勵 (Augment)", L"Augments"),
        T(L"物品奖励 (Item)",    L"物品獎勵 (Item)",    L"Items"),
        T(L"专长奖励 (Perk)",    L"專長獎勵 (Perk)",    L"Perks"),
        T(L"超强物品 (Mythical)",L"超強物品 (Mythical)",L"Super Items")
    };
    int prevTab = g_rewTab;
    SegmentedRow(g, x, y, w, kRewTabs, 4, &g_rewTab, 36.f);
    if (g_rewTab != prevTab) { g_rewFilter = 0; g_rewPage = 0; g_rewSelIdx = 0; }

    float topY = y + 44.f;

    // Gather filtered list safely
    std::vector<AssetEntry> list;
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        const auto& src = (g_rewTab == 0) ? g_catAugments :
                          (g_rewTab == 1) ? g_catItems :
                          (g_rewTab == 2) ? g_catPerks : g_catSuperItems;
        for (const auto& a : src) {
            if (g_rewTab == 1 && g_rewFilter > 0) {
                int wantRar = g_rewFilter + 2; // 1->3 Rare, 2->4 Epic, 3->5 Legendary
                if (a.rarity != wantRar) continue;
            }
            if (g_rewTab == 2 && g_rewFilter > 0) {
                if (g_rewFilter == 1 && a.rarity < 5) continue; // Parent only
                if (g_rewFilter == 2 && a.rarity >= 5) continue; // Child only
            }
            list.push_back(a);
        }
    }

    // Secondary filter bar if Item or Perk
    float ly = topY;
    if (g_rewTab == 1) {
        const wchar_t* kIf[4] = { T(L"全部品质", L"全部品質", L"All"), T(L"稀有", L"稀有", L"Rare"), T(L"史诗", L"史詩", L"Epic"), T(L"传说", L"傳說", L"Legendary") };
        int pf = g_rewFilter;
        SegmentedRow(g, x, ly, colW, kIf, 4, &g_rewFilter, 28.f);
        if (g_rewFilter != pf) { g_rewPage = 0; g_rewSelIdx = 0; }
        ly += 36.f;
    } else if (g_rewTab == 2) {
        const wchar_t* kPf[3] = { T(L"全部专长", L"全部專長", L"All Perks"), T(L"核心主专长", L"核心主專長", L"Parent Only"), T(L"子专长 (自动补主)", L"子專長 (自動補主)", L"Child") };
        int pf = g_rewFilter;
        SegmentedRow(g, x, ly, colW, kPf, 3, &g_rewFilter, 28.f);
        if (g_rewFilter != pf) { g_rewPage = 0; g_rewSelIdx = 0; }
        ly += 36.f;
    }

    // Left Column: Paginated List
    const int kPerPage = (g_rewTab == 1 || g_rewTab == 2) ? 10 : 11;
    int totalPages = std::max(1, ((int)list.size() + kPerPage - 1) / kPerPage);
    if (g_rewPage >= totalPages) g_rewPage = totalPages - 1;
    if (g_rewSelIdx >= (int)list.size()) g_rewSelIdx = std::max(0, (int)list.size() - 1);

    if (list.empty()) {
        FillRound(g, RectF(x, ly, colW, 120.f), 8, CardBg());
        TextWrap(g, T(L"正在等待进入游戏世界以自动扫描奖励目录...", L"正在等待進入遊戲世界以自動掃描獎勵目錄...", L"Waiting for game world to scan reward catalog..."),
                 RectF(x + 14, ly + 14, colW - 28, 92), DimC(), g_fontS);
    } else {
        int start = g_rewPage * kPerPage;
        int end = std::min((int)list.size(), start + kPerPage);
        for (int i = start; i < end; ++i) {
            Color rc = RgbColor(DefaultRarityRgb(list[i].rarity), 255);
            std::wstring lbl = list[i].label;
            if (g_rewTab == 2 && !list[i].groupTag.empty()) {
                lbl = L"[" + ue5::Utf8ToWide(list[i].groupTag) + L"] " + lbl;
            }
            if (SelectButton(g, x, ly, colW, lbl.c_str(), g_rewSelIdx == i, 33.f, &rc)) {
                g_rewSelIdx = i;
            }
            ly += 37.f;
        }
        DrawPaginationBar(g, x, topY + 420.f, colW, &g_rewPage, totalPages);
    }

    // Right Column: Selected Reward Details & Grant Actions
    float ry = topY;
    SectionTitle(g, rx, ry, colW, T(L"选中奖励详情与发放", L"選中獎勵詳情與發放", L"Selected Reward & Actions"));
    ry += 30.f;

    FillRound(g, RectF(rx, ry, colW, 148.f), 10.f, CardBg());
    StrokeRound(g, RectF(rx + 0.5f, ry + 0.5f, colW - 1.f, 147.f), 10.f, Color(110, 155, 140, 255), 1.f);
    if (!list.empty() && g_rewSelIdx >= 0 && g_rewSelIdx < (int)list.size()) {
        const auto& sel = list[g_rewSelIdx];
        Text(g, sel.label.c_str(), RectF(rx + 14, ry + 10, colW - 28, 28), ValueC(), g_font);
        std::wstring rawW = L"ID: " + ue5::Utf8ToWide(sel.rawName);
        Text(g, rawW.c_str(), RectF(rx + 14, ry + 42, colW - 28, 22), DimC(), g_fontXS);
        wchar_t meta[128];
        swprintf(meta, 128, T(L"品质: %ls  |  目录总数: %d", L"品質: %ls  |  目錄總數: %d", L"Rarity: %ls  |  Total: %d"),
                 RarityName(sel.rarity), (int)list.size());
        Text(g, meta, RectF(rx + 14, ry + 68, colW - 28, 22), TextC(), g_fontS);
        const wchar_t* note = (g_rewTab == 0) ? T(L"通过原生 PlayerState::GiveAugment 注入强化效果", L"透過原生 GiveAugment 注入強化效果", L"Grants via native GiveAugment") :
                              (g_rewTab == 1) ? T(L"通过原生 PlayerState::GivePerk 发放物品奖励", L"透過原生 GivePerk 發放物品獎勵", L"Grants via native GivePerk") :
                              (g_rewTab == 2) ? T(L"若选中子专长，将自动先补齐对应父专长", L"若選中子專長，將自動先補齊對應父專長", L"Auto-grants Parent Perk before Child") :
                                                T(L"神话级超强物品 (Mythical Echo) 即刻生效", L"神話級超強物品 (Mythical Echo) 即刻生效", L"Mythical Echo Super Item");
        TextWrap(g, note, RectF(rx + 14, ry + 96, colW - 28, 44), SecC(), g_fontXS);
    } else {
        Text(g, T(L"未选中奖励项", L"未選中獎勵項", L"No reward selected"), RectF(rx + 14, ry + 54, colW - 28, 30), DimC(), g_font, true);
    }
    ry += 162.f;

    if (Button(g, rx, ry, colW, T(L"立即授予选中奖励", L"立即授予選中獎勵", L"Grant Selected Reward"), 42.f, true)) {
        if (!list.empty() && g_rewSelIdx >= 0 && g_rewSelIdx < (int)list.size()) {
            const auto& sel = list[g_rewSelIdx];
            MtJob j{};
            j.type = (g_rewTab == 0 || g_rewTab == 2) ? JOB_GRANT_AUGMENT : JOB_GRANT_ITEM;
            j.primaryId = sel.primaryId;
            j.strArg = sel.rawName;
            QueueJob(std::move(j));
            ShowToast(T(L"已发放选中奖励!", L"已發放選中獎勵!", L"Reward granted!"));
        }
    }
    ry += 52.f;

    if (Button(g, rx, ry, colW, T(L"在脚下生成官方强化/专长奖励球", L"在腳下生成官方強化/專長獎勵球", L"Spawn Official Augment Bundle"), 38.f)) {
        QueueSimpleJob(JOB_SPAWN_BUNDLE, g_rewTab);
        ShowToast(T(L"已生成官方奖励球", L"已生成官方獎勵球", L"Bundle spawned"));
    }
    ry += 48.f;

    const wchar_t* batchLbl = (g_rewTab == 0) ? T(L"一键授予全部强化奖励 (限流安全)", L"一鍵授予全部強化獎勵", L"Grant All Augments") :
                              (g_rewTab == 1) ? T(L"一键授予全部传说级物品 (限流安全)", L"一鍵授予全部傳說級物品", L"Grant All Legendary Items") :
                              (g_rewTab == 2) ? T(L"一键授予全部专长奖励 (限流安全)", L"一鍵授予全部專長獎勵", L"Grant All Perks") :
                                                T(L"一键授予全部 18 件超强物品", L"一鍵授予全部 18 件超強物品", L"Grant All Super Items");
    if (Button(g, rx, ry, colW, batchLbl, 38.f)) {
        QueueSimpleJob(JOB_GRANT_ALL_CATEGORY, g_rewTab);
        ShowToast(T(L"已加入安全限流发放队列 (每帧2项)", L"已加入安全限流發放佇列", L"Queued paced batch grant"));
    }
}

// =========================================================================
// PAGE 7: ARMORY & ARMOR UNIFIED CUSTOMIZER (Weapons + 4-Piece Armor + Abilities)
// =========================================================================
inline void PageArmory(Graphics& g, float x, float y, float w, float /*h*/) {
    float colW = (w - 16.f) * 0.5f, rx = x + colW + 16.f;

    // Top 5 Major Categories
    const wchar_t* kMaj[5] = {
        T(L"主武器",     L"主武器",     L"Primary"),
        T(L"副武器",     L"副武器",     L"Secondary"),
        T(L"近战武器",   L"近戰武器",   L"Melee"),
        T(L"护甲四件套", L"護甲四件套", L"Armor (4pc)"),
        T(L"能力装备",   L"能力裝備",   L"Ability")
    };
    int prevMaj = g_armMajor;
    SegmentedRow(g, x, y, w, kMaj, 5, &g_armMajor, 34.f);
    if (g_armMajor != prevMaj) { g_armSubFilter = -1; g_armPage = 0; g_armSelIdx = 0; }

    float topY = y + 42.f;
    float ly = topY;

    // Weapon Sub-category chips when on Primary or Secondary
    if (g_armMajor == EMAJ_PRIMARY || g_armMajor == EMAJ_SECONDARY) {
        const wchar_t* kSub[7] = {
            T(L"全部", L"全部", L"All"), T(L"突击", L"突擊", L"AR"), T(L"射手", L"射手", L"DMR"),
            T(L"机枪", L"機槍", L"LMG"), T(L"冲锋", L"衝鋒", L"SMG"), T(L"霰弹", L"霰彈", L"SG"), T(L"手枪", L"手槍", L"Pist")
        };
        float cw = (colW - 6.f * 4.f) / 7.f;
        for (int i = 0; i < 7; ++i) {
            int val = (i == 0) ? -1 : (i - 1);
            if (ChipButton(g, x + i * (cw + 4.f), ly, cw, kSub[i], g_armSubFilter == val, 26.f)) {
                g_armSubFilter = val; g_armPage = 0; g_armSelIdx = 0;
            }
        }
        ly += 34.f;
    }

    // Filter equipment catalog
    std::vector<AssetEntry> list;
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        for (const auto& e : g_catEquip) {
            if (e.majorCat != g_armMajor) continue;
            if ((g_armMajor == EMAJ_PRIMARY || g_armMajor == EMAJ_SECONDARY) && g_armSubFilter >= 0 && e.subCat != g_armSubFilter) continue;
            list.push_back(e);
        }
    }

    const int kPerPage = (g_armMajor == EMAJ_PRIMARY || g_armMajor == EMAJ_SECONDARY) ? 10 : 11;
    int totalPages = std::max(1, ((int)list.size() + kPerPage - 1) / kPerPage);
    if (g_armPage >= totalPages) g_armPage = totalPages - 1;
    if (g_armSelIdx >= (int)list.size()) g_armSelIdx = std::max(0, (int)list.size() - 1);

    if (list.empty()) {
        FillRound(g, RectF(x, ly, colW, 120.f), 8, CardBg());
        TextWrap(g, T(L"等待进入局内以加载装备目录...", L"等待進入局內以載入裝備目錄...", L"Waiting for world to load equipment..."),
                 RectF(x + 14, ly + 14, colW - 28, 90), DimC(), g_fontS);
    } else {
        int start = g_armPage * kPerPage;
        int end = std::min((int)list.size(), start + kPerPage);
        for (int i = start; i < end; ++i) {
            std::wstring lbl = list[i].label;
            if (g_armMajor <= EMAJ_MELEE) {
                lbl = L"[" + std::wstring(GunCatLabel(list[i].subCat)) + L"] " + lbl;
            }
            if (SelectButton(g, x, ly, colW, lbl.c_str(), g_armSelIdx == i, 33.f)) {
                g_armSelIdx = i;
            }
            ly += 37.f;
        }
        DrawPaginationBar(g, x, topY + 420.f, colW, &g_armPage, totalPages);
    }

    // ---- Right Column: Unified Weapon & Armor Customizer ----
    float ry = topY;
    wchar_t tAff[32], tAtr[32];
    swprintf(tAff, 32, T(L"词条模组 (%d)", L"詞條模組 (%d)", L"Affixes (%d)"), (int)g_armSelectedAffixes.size());
    swprintf(tAtr, 32, T(L"附加属性 (%d)", L"附加屬性 (%d)", L"Attrs (%d)"),   (int)g_armSelectedAttrs.size());
    const wchar_t* kCTabs[3] = { T(L"星级与品质", L"星級與品質", L"Stars/Rarity"), tAff, tAtr };
    SegmentedRow(g, rx, ry, colW, kCTabs, 3, &g_armCustomTab, 30.f);
    ry += 38.f;

    if (g_armCustomTab == 0) {
        Text(g, T(L"自定义品质 (ERarity 1-6)", L"自訂品質 (ERarity 1-6)", L"Rarity (1-6)"), RectF(rx + 2, ry, colW, 20), SecC(), g_fontS);
        ry += 22.f;
        static const wchar_t* kRar[6] = { L"普通", L"精良", L"稀有", L"史诗", L"传说", L"神话" };
        int r0 = std::max(0, std::min(5, g_armRarity - 1));
        SegmentedRow(g, rx, ry, colW, kRar, 6, &r0, 30.f);
        g_armRarity = r0 + 1;
        ry += 38.f;

        StepperInt(g, rx, ry, colW, T(L"强化星级 / 等级 (UpgradeLv)", L"強化星級 / 等級", L"Star / Upgrade Lv"), &g_armUpgradeLv, 1, 20, L"Lv.%d"); ry += 40.f;
        StepperInt(g, rx, ry, colW, T(L"圣化等级 (SanctityLv)", L"聖化等級", L"Sanctity Level"), &g_armSanctityLv, 0, 5, L"+%d"); ry += 42.f;

        if (g_armMajor == EMAJ_ARMOR) {
            NumericInputReset(g, rx, ry, colW, T(L"护甲防御值 (Armor)", L"護甲防禦值", L"Armor Value"), &g_armArmorVal, 0.f, 99999.f, 80.f, L"", 42.f); ry += 48.f;
        } else {
            NumericInputReset(g, rx, ry, colW, T(L"装备威力值 (Power)", L"裝備威力值", L"Power Value"), &g_armPowerVal, 0.f, 9999.f, 5.f, L"", 42.f); ry += 48.f;
        }
        SliderReset(g, rx, ry, colW, T(L"词条触发概率", L"詞條觸發機率", L"Affix Trigger Chance"), &g_armAffixChance, 0.f, 100.f, L"%.0f%%", 100.f, 42.f); ry += 48.f;
        Toggle(g, rx, ry, colW, T(L"拿取后立即切换至该武器", L"拿取後立即切換至該武器", L"Auto-Swap After Equip"), &g_armSwapNow, 34.f);
    } else if (g_armCustomTab == 1) {
        // Multi-select Affixes & WeaponMods
        const wchar_t* kAf[4] = { T(L"全部", L"全部", L"All"), T(L"元素触发", L"元素觸發", L"Elem"), T(L"通用词条", L"通用詞條", L"Affix"), T(L"武器模组", L"武器模組", L"Mod") };
        int pf = g_armAffixFilter;
        SegmentedRow(g, rx, ry, colW - 76.f, kAf, 4, &g_armAffixFilter, 26.f);
        if (g_armAffixFilter != pf) g_armAffixPage = 0;
        if (Button(g, rx + colW - 70.f, ry, 70.f, T(L"清空", L"清空", L"Clear"), 26.f)) g_armSelectedAffixes.clear();
        ry += 32.f;

        std::vector<std::pair<int, AssetEntry>> afList;
        {
            std::lock_guard<std::mutex> lk(g_snapMtx);
            for (int i = 0; i < (int)g_catAffixes.size(); ++i) {
                const auto& a = g_catAffixes[i];
                if (g_armAffixFilter == 1 && a.groupTag != "Elem") continue;
                if (g_armAffixFilter == 2 && a.groupTag != "Affix") continue;
                if (g_armAffixFilter == 3 && a.groupTag != "Mod") continue;
                afList.push_back({i, a});
            }
        }
        const int kAP = 7;
        int tp = std::max(1, ((int)afList.size() + kAP - 1) / kAP);
        if (g_armAffixPage >= tp) g_armAffixPage = tp - 1;
        int st = g_armAffixPage * kAP, ed = std::min((int)afList.size(), st + kAP);
        for (int i = st; i < ed; ++i) {
            int origIdx = afList[i].first;
            bool chosen = g_armSelectedAffixes.count(origIdx) != 0;
            std::wstring lb = (chosen ? L"[✓] " : L"     ") + afList[i].second.label;
            if (SelectButton(g, rx, ry, colW, lb.c_str(), chosen, 30.f)) {
                if (chosen) g_armSelectedAffixes.erase(origIdx);
                else g_armSelectedAffixes.insert(origIdx);
            }
            ry += 33.f;
        }
        DrawPaginationBar(g, rx, topY + 302.f, colW, &g_armAffixPage, tp);
    } else {
        // Custom Equipment Attributes (EPlayerAttributeType — shared by Armor & Weapons!)
        SliderReset(g, rx, ry, colW - 76.f, T(L"属性数值倍率", L"屬性數值倍率", L"Attr Value Scale"), &g_armAttrScale, 0.5f, 10.f, L"x%.1f", 2.0f, 40.f);
        if (Button(g, rx + colW - 70.f, ry, 70.f, T(L"清空", L"清空", L"Clear"), 40.f)) g_armSelectedAttrs.clear();
        ry += 46.f;

        const int kPer = 6;
        int tp = (kEquipAttrDefCount + kPer - 1) / kPer;
        if (g_armAttrPage >= tp) g_armAttrPage = tp - 1;
        int st = g_armAttrPage * kPer, ed = std::min(kEquipAttrDefCount, st + kPer);
        for (int i = st; i < ed; ++i) {
            bool chosen = g_armSelectedAttrs.count(i) != 0;
            const auto& ad = kEquipAttrDefs[i];
            float effVal = ad.defVal * g_armAttrScale;
            wchar_t lb[96];
            if (ad.isPct) swprintf(lb, 96, L"%ls %ls (%+.0f%%)", chosen ? L"[✓]" : L"   ", T(ad.sc, ad.tc, ad.en), effVal * 100.f);
            else          swprintf(lb, 96, L"%ls %ls (%+.0f)",   chosen ? L"[✓]" : L"   ", T(ad.sc, ad.tc, ad.en), effVal);
            if (SelectButton(g, rx, ry, colW, lb, chosen, 31.f)) {
                if (chosen) g_armSelectedAttrs.erase(i);
                else g_armSelectedAttrs.insert(i);
            }
            ry += 35.f;
        }
        DrawPaginationBar(g, rx, topY + 302.f, colW, &g_armAttrPage, tp);
    }

    // ---- Persistent Bottom Action Buttons (Always Visible!) ----
    auto buildSpec = [&](const AssetEntry* sel) {
        CraftItemSpec sp{};
        if (sel) {
            sp.equipSlot = sel->equipSlot;
            sp.assetName = sel->rawName;
            sp.primaryId = sel->primaryId;
        }
        sp.rarity = g_armRarity;
        sp.upgradeLevel = g_armUpgradeLv;
        sp.sanctityLevel = g_armSanctityLv;
        sp.armorVal = (g_armMajor == EMAJ_ARMOR) ? g_armArmorVal : 0.f;
        sp.powerVal = g_armPowerVal;
        sp.affixChance = g_armAffixChance * 0.01f;
        sp.swapNow = g_armSwapNow;
        for (int idx : g_armSelectedAffixes) sp.affixIndices.push_back(idx);
        for (int ai : g_armSelectedAttrs) {
            if (ai >= 0 && ai < kEquipAttrDefCount) {
                FPlayerAttrData d{};
                d.type = kEquipAttrDefs[ai].type;
                d.value = kEquipAttrDefs[ai].defVal * g_armAttrScale;
                sp.customAttrs.push_back(d);
            }
        }
        return sp;
    };

    float actY = topY + 344.f;
    if (Button(g, rx, actY, colW, T(L"立即打造并装备选中项", L"立即打造並裝備選中項", L"Craft & Equip Selected"), 38.f, true)) {
        if (!list.empty() && g_armSelIdx >= 0 && g_armSelIdx < (int)list.size()) {
            MtJob j{}; j.type = JOB_CRAFT_EQUIP; j.craft = buildSpec(&list[g_armSelIdx]);
            QueueJob(std::move(j));
            ShowToast(T(L"已打造并装备到对应槽位!", L"已打造並裝備到對應槽位!", L"Crafted & equipped!"));
        }
    }
    actY += 44.f;

    if (g_armMajor == EMAJ_ARMOR) {
        if (Button(g, rx, actY, colW, T(L"一键穿戴全套自定义护甲四件套", L"一鍵穿戴全套自訂護甲四件套", L"Equip Full 4-Piece Custom Armor"), 36.f)) {
            MtJob j{}; j.type = JOB_CRAFT_EQUIP;
            j.craft = buildSpec(list.empty() ? nullptr : &list[0]);
            j.craft.equipAllArmor = true;
            QueueJob(std::move(j));
            ShowToast(T(L"已穿戴全套自定义护甲四件套!", L"已穿戴全套自訂護甲四件套!", L"Full 4-piece armor equipped!"));
        }
    } else {
        if (Button(g, rx, actY, colW, T(L"原地升级当前已装备槽位 (保留原武器)", L"原地升級目前裝備槽位", L"Upgrade Currently Equipped Slot"), 36.f)) {
            if (!list.empty()) {
                MtJob j{}; j.type = JOB_UPGRADE_EQUIPPED;
                j.craft = buildSpec(&list[g_armSelIdx]);
                QueueJob(std::move(j));
                ShowToast(T(L"已升级当前槽位星级/品质/词条!", L"已升級目前槽位!", L"Current slot upgraded!"));
            }
        }
    }
}

// =========================================================================
// PAGE 8: ENEMY ATTRIBUTES
// =========================================================================
inline void PageEnemyAttr(Graphics& g, float x, float y, float w, float /*h*/) {
    float colW = (w - 16.f) * 0.5f, rx = x + colW + 16.f;
    float ly = y, ry = y;

    SectionTitle(g, x, ly, colW, T(L"敌人战斗属性控制", L"敵人戰鬥屬性控制", L"Enemy Combat Controls"));
    ly += 30.f;
    NumericInputReset(g, x, ly, colW, T(L"敌人血量倍率", L"敵人血量倍率", L"Enemy HP Mult"), &C.enemyHpMult, 0.01f, 9999999.f, 1.f, L"x"); ly += 52.f;
    SliderReset(g, x, ly, colW, T(L"敌人移动/动作速度", L"敵人移動/動作速度", L"Enemy Speed Mult"), &C.enemySpeedMult, 0.05f, 3.f, L"x%.2f", 1.f); ly += 52.f;
    SliderReset(g, x, ly, colW, T(L"敌人伤害倍率", L"敵人傷害倍率", L"Enemy Damage Mult"), &C.enemyDmgMult, 0.0f, 5.f, L"x%.2f", 1.f); ly += 54.f;
    Toggle(g, x, ly, colW, T(L"一击必杀 (敌人锁 1 HP / 0 盾)", L"一擊必殺 (敵人鎖 1 HP)", L"One-Hit Kill"), &C.oneHitKill); ly += 42.f;
    Toggle(g, x, ly, colW, T(L"冻结全场敌人", L"凍結全場敵人", L"Freeze All Enemies"), &C.freezeEnemies); ly += 42.f;
    Toggle(g, x, ly, colW, T(L"每 3 秒自动清场", L"每 3 秒自動清場", L"Auto-Clear Room (3s)"), &C.autoClearRoom);

    SectionTitle(g, rx, ry, colW, T(L"清场与战利品掉落", L"清場與戰利品掉落", L"Clear & Loot Drops"));
    ry += 30.f;
    if (Button(g, rx, ry, colW, T(L"立即击杀全场所有敌人", L"立即擊殺全場所有敵人", L"Kill All Enemies Now"), 42.f, true)) {
        QueueSimpleJob(JOB_KILL_ALL_ENEMIES);
        ShowToast(T(L"已执行全场秒杀", L"已執行全場秒殺", L"Kill All executed"));
    }
    ry += 54.f;
    SliderReset(g, rx, ry, colW, T(L"战利品掉率倍率", L"戰利品掉率倍率", L"Loot Drop Chance"), &C.lootDropMult, 1.f, 20.f, L"x%.1f", 1.f); ry += 54.f;
    SliderReset(g, rx, ry, colW, T(L"战利品品质倍率", L"戰利品品質倍率", L"Loot Quality Mult"), &C.lootQualityMult, 1.f, 10.f, L"x%.1f", 1.f);
}

// =========================================================================
// PAGE 9: WAVE & ENCOUNTER CONTROL
// =========================================================================
inline void PageWaveCtrl(Graphics& g, float x, float y, float w, float /*h*/, const WorldSnap& ws) {
    float colW = (w - 16.f) * 0.5f, rx = x + colW + 16.f;
    float ly = y, ry = y;

    SectionTitle(g, x, ly, colW, T(L"当前战局与波次状态", L"目前戰局與波次狀態", L"Live Encounter Status"));
    ly += 30.f;
    FillRound(g, RectF(x, ly, colW, 130.f), 10.f, CardBg());
    StrokeRound(g, RectF(x + 0.5f, ly + 0.5f, colW - 1.f, 129.f), 10.f, Color(100, 155, 140, 255), 1.f);
    wchar_t b1[96], b2[96], b3[96];
    swprintf(b1, 96, T(L"场上存活敌人: %d   |   当前波次: %d", L"場上存活敵人: %d   |   目前波次: %d", L"Live Enemies: %d  |  Wave: %d"), ws.enemiesLive, ws.waveNum);
    swprintf(b2, 96, T(L"遭遇进度: %d / %d   |   难度等级: %d", L"遭遇進度: %d / %d   |   難度等級: %d", L"Encounters: %d/%d  |  Diff: %d"), ws.encCleared, ws.encTotal, ws.difficulty);
    swprintf(b3, 96, T(L"当前权限: %ls", L"目前權限: %ls", L"Authority: %ls"), ws.isHost ? T(L"房主/本地权威", L"房主/本地權威", L"Host / Authority") : T(L"客户端", L"用戶端", L"Client"));
    Text(g, b1, RectF(x + 14, ly + 14, colW - 28, 28), ValueC(), g_font);
    Text(g, b2, RectF(x + 14, ly + 50, colW - 28, 26), TextC(), g_fontS);
    Text(g, b3, RectF(x + 14, ly + 86, colW - 28, 26), SecC(), g_fontS);
    ly += 144.f;

    if (Button(g, x, ly, colW, T(L"推进至下一波 (AdvanceWave)", L"推進至下一波", L"Advance Wave"), 40.f, true)) {
        QueueSimpleJob(JOB_ADVANCE_WAVE);
        ShowToast(T(L"已请求推进波次", L"已請求推進波次", L"AdvanceWave queued"));
    }
    ly += 48.f;
    if (Button(g, x, ly, colW, T(L"强制结束当前遭遇战 (ForceEndEncounter)", L"強制結束目前遭遇戰", L"Force End Encounter"), 40.f)) {
        QueueSimpleJob(JOB_END_ENCOUNTER);
        ShowToast(T(L"已请求结束当前遭遇战", L"已請求結束目前遭遇戰", L"ForceEndEncounter queued"));
    }

    SectionTitle(g, rx, ry, colW, T(L"持续回复增益", L"持續回復增益", L"Continuous Regeneration"));
    ry += 30.f;
    SliderReset(g, rx, ry, colW, T(L"每秒生命回复加成", L"每秒生命回復加成", L"HP Regen Bonus"), &C.hpRegenAmt, 0.f, 200.f, L"+%.1f/s", 0.f); ry += 54.f;
    SliderReset(g, rx, ry, colW, T(L"每秒护盾回复加成", L"每秒護盾回復加成", L"Shield Regen Bonus"), &C.shRegenAmt, 0.f, 200.f, L"+%.1f/s", 0.f);
}

// =========================================================================
// PAGE 10: BOT DIRECTORY / ENEMY OVERVIEW
// =========================================================================
inline void PageEnemyDirectory(Graphics& g, float x, float y, float w, float /*h*/) {
    float colW = (w - 16.f) * 0.5f, rx = x + colW + 16.f;
    float ly = y, ry = y;

    const wchar_t* kTiers[4] = { T(L"全部", L"全部", L"All"), T(L"常规", L"常規", L"Regular"), T(L"精英", L"精英", L"Elite"), L"Boss" };
    int pt = g_botTierFilter;
    SegmentedRow(g, x, ly, colW, kTiers, 4, &g_botTierFilter, 30.f);
    if (g_botTierFilter != pt) { g_botPage = 0; g_botSelIdx = 0; }
    ly += 38.f;

    std::vector<BotEntry> list;
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        for (const auto& b : g_catBots) {
            if (g_botTierFilter > 0 && b.tier != (g_botTierFilter - 1)) continue;
            list.push_back(b);
        }
    }
    const int kPer = 10;
    int tp = std::max(1, ((int)list.size() + kPer - 1) / kPer);
    if (g_botPage >= tp) g_botPage = tp - 1;
    if (g_botSelIdx >= (int)list.size()) g_botSelIdx = std::max(0, (int)list.size() - 1);

    int st = g_botPage * kPer, ed = std::min((int)list.size(), st + kPer);
    for (int i = st; i < ed; ++i) {
        Color bc = (list[i].tier == 2) ? Color(255, 255, 190, 72) : ((list[i].tier == 1) ? Color(255, 181, 107, 255) : ValueC());
        if (SelectButton(g, x, ly, colW, list[i].label.c_str(), g_botSelIdx == i, 33.f, &bc)) g_botSelIdx = i;
        ly += 37.f;
    }
    DrawPaginationBar(g, x, y + 414.f, colW, &g_botPage, tp);

    SectionTitle(g, rx, ry, colW, T(L"敌方单位召唤与图鉴", L"敵方單位召喚與圖鑑", L"Enemy Spawner & Directory"));
    ry += 30.f;
    FillRound(g, RectF(rx, ry, colW, 118.f), 10.f, CardBg());
    StrokeRound(g, RectF(rx + 0.5f, ry + 0.5f, colW - 1.f, 117.f), 10.f, Color(100, 155, 140, 255), 1.f);
    if (!list.empty() && g_botSelIdx < (int)list.size()) {
        const auto& b = list[g_botSelIdx];
        Text(g, b.label.c_str(), RectF(rx + 14, ry + 12, colW - 28, 28), ValueC(), g_font);
        std::wstring rn = L"Asset: " + ue5::Utf8ToWide(b.rawName);
        Text(g, rn.c_str(), RectF(rx + 14, ry + 44, colW - 28, 22), DimC(), g_fontXS);
        wchar_t info[96];
        swprintf(info, 96, T(L"已加载 %d 种敌方单位 (进入局内自动补全)", L"已載入 %d 種敵方單位", L"Loaded %d bot assets"), (int)list.size());
        Text(g, info, RectF(rx + 14, ry + 74, colW - 28, 24), SecC(), g_fontS);
    } else {
        TextWrap(g, T(L"当前目录为空（大厅未加载敌人资产），进入对局后会自动刷新，或点击下方手动刷新。", L"目前目錄為空，進入對局後自動刷新。", L"Catalog empty in lobby — enters match to auto-load or click Refresh."),
                 RectF(rx + 14, ry + 18, colW - 28, 84), DimC(), g_fontS);
    }
    ry += 130.f;
    StepperInt(g, rx, ry, colW, T(L"召唤数量", L"召喚數量", L"Spawn Count"), &g_botSpawnCnt, 1, 10, L"%d"); ry += 42.f;
    if (Button(g, rx, ry, colW, T(L"立即在前方召唤选中敌人", L"立即在前方召喚選中敵人", L"Spawn Selected Enemy Ahead"), 40.f, true)) {
        if (!list.empty() && g_botSelIdx < (int)list.size()) {
            QueueSimpleJob(JOB_SPAWN_BOT, g_botSpawnCnt, 0, list[g_botSelIdx].rawName);
            ShowToast(T(L"已提交召唤请求!", L"已提交召喚請求!", L"Bot spawn requested!"));
        } else {
            ShowToast(T(L"请先进入局内并刷新目录", L"請先進入局內並刷新目錄", L"Enter match & refresh first"));
        }
    }
    ry += 48.f;
    if (Button(g, rx, ry, colW, T(L"立即刷新全部资产目录 (图鉴/奖励/枪械)", L"立即刷新全部資產目錄", L"Refresh All Asset Catalogs"), 36.f)) {
        BuildCatalogsOnce(true);
        ShowToast(T(L"已重新扫描 GObjects 资产目录", L"已重新掃描資產目錄", L"Catalogs refreshed"));
    }
    ry += 44.f;
    if (Button(g, rx, ry, colW, T(L"清空当前全场敌人", L"清空目前全場敵人", L"Kill All Live Enemies"), 36.f)) {
        QueueSimpleJob(JOB_KILL_ALL_ENEMIES);
        ShowToast(T(L"已清空当前敌人", L"已清空目前敵人", L"Enemies cleared"));
    }
    ry += 44.f;
    Toggle(g, rx, ry, colW, T(L"冻结所有敌人", L"凍結所有敵人", L"Freeze All Enemies"), &C.freezeEnemies);
}

// =========================================================================
// PAGE 11: PLAYER SURVIVAL, ECONOMY & CUSTOM SHIELD
// =========================================================================
inline void PagePlayerShield(Graphics& g, float x, float y, float w, float /*h*/, const WorldSnap& ws) {
    float colW = (w - 16.f) * 0.5f, rx = x + colW + 16.f;
    float ly = y, ry = y;

    // Left Column: Survival & Economy
    SectionTitle(g, x, ly, colW, T(L"玩家生存与资源经济", L"玩家生存與資源經濟", L"Survival & Economy"));
    ly += 28.f;
    wchar_t curStat[96];
    swprintf(curStat, 96, T(L"当前生命: %.0f / %.0f   |   当前护盾: %.0f / %.0f", L"目前生命: %.0f/%.0f | 護盾: %.0f/%.0f", L"HP: %.0f/%.0f  |  Shield: %.0f/%.0f"),
             ws.playerHp, ws.playerMaxHp, ws.playerShield, ws.playerMaxShield);
    FillRound(g, RectF(x, ly, colW, 30.f), 7, CardBg());
    Text(g, curStat, RectF(x + 10, ly, colW - 20, 30.f), ValueC(), g_fontS);
    ly += 36.f;

    Toggle(g, x, ly, colW, T(L"无敌模式 (God Mode)", L"無敵模式 (God Mode)", L"God Mode"), &C.godMode, 34.f); ly += 40.f;
    Toggle(g, x, ly, colW, T(L"启用自定义最大生命", L"啟用自訂最大生命", L"Enable Custom Max HP"), &C.customMaxHpOn, 34.f); ly += 40.f;
    NumericInputReset(g, x, ly, colW, T(L"自定义最大生命", L"自訂最大生命", L"Custom Max HP"), &C.customMaxHp, 10.f, 999999.f, 200.f, L"", 42.f); ly += 48.f;

    float hw = (colW - 8.f) * 0.5f;
    if (Button(g, x,          ly, hw, T(L"满血复活/清CD", L"滿血復活/清CD", L"Full Heal & Revive"), 34.f, true)) {
        QueueSimpleJob(JOB_REVIVE_HEAL);
        ShowToast(T(L"已恢复满血满盾并重置冷却", L"已恢復滿血滿盾", L"Full heal & CD reset"));
    }
    if (Button(g, x + hw + 8, ly, hw, T(L"全图吸取掉落物", L"全圖吸取掉落物", L"Vacuum Pickups"), 34.f)) {
        QueueSimpleJob(JOB_VACUUM_PICKUPS);
        ShowToast(T(L"已吸取全图掉落物", L"已吸取全圖掉落物", L"Pickups vacuumed"));
    }
    ly += 42.f;

    // Currency buttons
    if (Button(g, x,          ly, hw, T(L"+10000 废料", L"+10000 廢料", L"+10k Scrap"), 32.f)) {
        QueueSimpleJob(JOB_ADD_CURRENCY, 10000, 0, "Item_Currency_Scrap");
        ShowToast(L"+10000 Scrap");
    }
    if (Button(g, x + hw + 8, ly, hw, T(L"+10000 科技", L"+10000 科技", L"+10k Tech"), 32.f)) {
        QueueSimpleJob(JOB_ADD_CURRENCY, 10000, 0, "Item_Currency_Tech");
        ShowToast(L"+10000 Tech");
    }
    ly += 38.f;
    if (Button(g, x,          ly, hw, T(L"+50 升级点", L"+50 升級點", L"+50 Upgrade Pts"), 32.f)) {
        QueueSimpleJob(JOB_ADD_CURRENCY, 50, 0, "Item_Currency_UpgradePoints");
        ShowToast(L"+50 Upgrade Points");
    }
    if (Button(g, x + hw + 8, ly, hw, T(L"+50 圣化/重掷币", L"+50 聖化/重擲幣", L"+50 Sanctity/Reroll"), 32.f)) {
        QueueSimpleJob(JOB_ADD_CURRENCY, 50, 0, "Item_Currency_Sanctity");
        QueueSimpleJob(JOB_ADD_CURRENCY, 50, 0, "Item_Currency_Reroll");
        ShowToast(L"+50 Sanctity & Reroll");
    }
    ly += 40.f;
    Toggle(g, x, ly, colW, T(L"制造台免费购买 (0 费用)", L"製造台免費購買", L"Free Fabricator"), &C.freeFabricator, 34.f); ly += 40.f;
    SliderReset(g, x, ly, colW, T(L"废料获取倍率", L"廢料獲取倍率", L"Scrap Pickup Mult"), &C.scrapPickupMult, 1.f, 20.f, L"x%.1f", 1.f, 40.f); ly += 46.f;
    SliderReset(g, x, ly, colW, T(L"科技获取倍率", L"科技獲取倍率", L"Tech Pickup Mult"), &C.techPickupMult, 1.f, 20.f, L"x%.1f", 1.f, 40.f);

    // ---- Right Column: Dedicated Custom Shield Card ----
    SectionTitle(g, rx, ry, colW, T(L"自定义护盾系统 (Custom Shield)", L"自訂護盾系統 (Custom Shield)", L"Custom Shield System"));
    ry += 28.f;
    Toggle(g, rx, ry, colW, T(L"启用自定义护盾参数", L"啟用自訂護盾參數", L"Enable Custom Shield"), &C.customShieldOn, 36.f); ry += 42.f;
    NumericInputReset(g, rx, ry, colW, T(L"自定义护盾上限", L"自訂護盾上限", L"Max Shield"), &C.customMaxShield, 0.f, 999999.f, 200.f, L"", 42.f); ry += 48.f;
    Toggle(g, rx, ry, colW, T(L"无限护盾 (锁定满盾)", L"無限護盾 (鎖定滿盾)", L"Infinite / Lock Shield"), &C.infShield, 36.f); ry += 42.f;
    if (Button(g, rx, ry, colW, T(L"立即回满护盾", L"立即回滿護盾", L"Instant Refill Shield"), 36.f, true)) {
        QueueSimpleJob(JOB_REFILL_SHIELD);
        ShowToast(T(L"护盾已回满", L"護盾已回滿", L"Shield refilled"));
    }
    ry += 44.f;
    NumericInputReset(g, rx, ry, colW, T(L"临时护盾值 (Temp)", L"臨時護盾值", L"Temp Shield"), &C.customTempShield, 0.f, 999999.f, 0.f, L"", 42.f); ry += 48.f;
    SliderReset(g, rx, ry, colW, T(L"护盾充能延迟 (0=秒充)", L"護盾充能延遲 (0=秒充)", L"Recharge Delay"), &C.shieldDelaySec, 0.f, 10.f, L"%.1f s", 3.f, 42.f); ry += 48.f;
    SliderReset(g, rx, ry, colW, T(L"护盾充能速度倍率", L"護盾充能速度倍率", L"Recharge Rate Mult"), &C.shieldRateMult, 0.5f, 20.f, L"x%.1f", 1.f, 42.f); ry += 48.f;
    SliderReset(g, rx, ry, colW, T(L"护甲减伤倍率", L"護甲減傷倍率", L"Armor Rating Mult"), &C.armorRatingMult, 0.5f, 20.f, L"x%.1f", 1.f, 42.f);
}

// =========================================================================
// PAGE 12: MOVEMENT & CAMERA
// =========================================================================
inline void PageMovement(Graphics& g, float x, float y, float w, float /*h*/) {
    float colW = (w - 16.f) * 0.5f, rx = x + colW + 16.f;
    float ly = y, ry = y;

    SectionTitle(g, x, ly, colW, T(L"基础移动与跳跃强化", L"基礎移動與跳躍強化", L"Movement & Jump"));
    ly += 30.f;
    SliderReset(g, x, ly, colW, T(L"移速 / 冲刺跑速倍率", L"移速倍率", L"Move Speed Mult"), &C.playerSpeedMult, 0.5f, 6.f, L"x%.2f", 1.f); ly += 54.f;
    SliderReset(g, x, ly, colW, T(L"跳跃 / 二段跳高度", L"跳躍高度", L"Jump Height Mult"), &C.jumpHeightMult, 0.5f, 6.f, L"x%.2f", 1.f); ly += 54.f;
    SliderReset(g, x, ly, colW, T(L"冲刺速度倍率", L"衝刺速度倍率", L"Dash Speed Mult"), &C.dashSpeedMult, 0.5f, 5.f, L"x%.2f", 1.f);

    SectionTitle(g, rx, ry, colW, T(L"飞行、穿墙与第三人称", L"飛行、穿牆與第三人稱", L"Fly, NoClip & 3rd Person"));
    ry += 30.f;
    Toggle(g, rx, ry, colW, T(L"自由飞行 (WASD + 空格/Ctrl)", L"自由飛行 (WASD + 空白/Ctrl)", L"Fly Mode (WASD+Space/Ctrl)"), &C.flyMode); ry += 44.f;
    SliderReset(g, rx, ry, colW, T(L"飞行速度", L"飛行速度", L"Fly Speed"), &C.flySpeed, 2.f, 40.f, L"%.1f m/s", 14.f); ry += 52.f;
    Toggle(g, rx, ry, colW, T(L"穿墙模式 (NoClip)", L"穿牆模式 (NoClip)", L"NoClip Mode"), &C.noclipMode); ry += 42.f;
    Toggle(g, rx, ry, colW, T(L"第三人称视角", L"第三人稱視角", L"Third Person View"), &C.thirdPerson); ry += 44.f;
    HotkeyBar(g, rx, ry, colW, T(L"第三人称切换热键", L"第三人稱切換熱鍵", L"3rd Person Hotkey"), C.tpKey, &g_bindTpKey);
}

// =========================================================================
// PAGE 13: CO-OP PLAYERS (Selectable Roster + Single & Batch Host Controls)
// =========================================================================
inline void PageCoopPlayers(Graphics& g, float x, float y, float w, float /*h*/, const WorldSnap& ws) {
    float colW = (w - 16.f) * 0.5f, rx = x + colW + 16.f;
    float ly = y, ry = y;

    SectionTitle(g, x, ly, colW, T(L"房间玩家列表（点击选中目标）", L"房間玩家列表（點擊選中目標）", L"Room Players (Click to Select)"));
    ly += 30.f;
    std::vector<CoopPlayerSnap> cps;
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        cps = g_coopSnap;
    }
    if (g_coopSelIdx >= (int)cps.size()) g_coopSelIdx = std::max(0, (int)cps.size() - 1);

    if (cps.empty()) {
        FillRound(g, RectF(x, ly, colW, 80.f), 8, CardBg());
        Text(g, T(L"当前未进入对局或房间玩家为空", L"目前未進入對局或玩家為空", L"Not in match or no players found"),
             RectF(x + 12, ly + 22, colW - 24, 34), DimC(), g_fontS, true);
    } else {
        for (int i = 0; i < (int)cps.size() && i < 8; ++i) {
            const auto& cp = cps[i];
            bool sel = (g_coopSelIdx == i), hov = MouseIn(x, ly, colW, 56.f);
            FillRound(g, RectF(x, ly, colW, 56.f), 8, sel ? Color(255, 56, 46, 108) : (hov ? Color(255, 40, 44, 66) : CardBg()));
            StrokeRound(g, RectF(x + 0.5f, ly + 0.5f, colW - 1, 55.f), 8, sel ? ValueC() : (cp.isLocal ? Accent(200) : Color(80, 150, 145, 210)), sel ? 1.6f : 1.f);
            std::wstring title = cp.name;
            if (cp.isHost)  title += T(L"  [房主]", L"  [房主]", L"  [Host]");
            if (cp.isLocal) title += T(L"  (我)", L"  (我)", L"  (Me)");
            Text(g, title.c_str(), RectF(x + 12, ly + 6, colW - 24, 22), TextC(), g_fontSB);
            wchar_t sb[96];
            swprintf(sb, 96, L"HP %.0f/%.0f  |  SH %.0f/%.0f  %ls", cp.hp, cp.maxHp, cp.shield, cp.maxShield,
                     cp.isDead ? T(L"[倒地]", L"[倒地]", L"[DOWN]") : L"");
            Text(g, sb, RectF(x + 12, ly + 30, colW - 24, 20), ValueC(), g_fontXS);
            if (Clicked(x, ly, colW, 56.f)) g_coopSelIdx = i;
            ly += 62.f;
        }
    }

    const wchar_t* hostTip = T(L"仅房主 (Authority) 生效；当前为非房主客户端，已安全锁定。", L"僅房主生效；目前為用戶端，已安全鎖定。", L"Host (Authority) only.");
    bool hasPeerSel = (!cps.empty() && g_coopSelIdx < (int)cps.size() && !cps[g_coopSelIdx].isLocal);
    float hw = (colW - 8.f) * 0.5f;

    SectionTitle(g, rx, ry, colW, T(L"选中玩家单独操作", L"選中玩家單獨操作", L"Selected Player Actions"));
    ry += 28.f;
    if (Button(g, rx, ry, hw, T(L"传送我到其身边", L"傳送我到其身邊", L"TP Me to Player"), 34.f)) {
        if (hasPeerSel) { QueueSimpleJob(JOB_COOP_TP_ME_TO_ONE, g_coopSelIdx); ShowToast(T(L"已传送至该玩家身边", L"已傳送至該玩家身邊", L"Teleported to player")); }
        else ShowToast(T(L"请先在左侧选中一名其他玩家", L"請先選中其他玩家", L"Select a remote player first"));
    }
    if (ws.isHost) {
        if (Button(g, rx + hw + 8, ry, hw, T(L"拉其到我身边", L"拉其到我身邊", L"Pull to Me"), 34.f)) {
            if (hasPeerSel) { QueueSimpleJob(JOB_COOP_TP_ONE_TO_ME, g_coopSelIdx); ShowToast(T(L"已将该玩家拉至身边", L"已拉至身邊", L"Pulled player")); }
            else ShowToast(T(L"请先选中一名队友", L"請先選中隊友", L"Select a teammate first"));
        }
        ry += 40.f;
        if (Button(g, rx, ry, hw, T(L"为其满血满盾", L"為其滿血滿盾", L"Heal & Shield"), 34.f)) {
            if (!cps.empty()) { QueueSimpleJob(JOB_COOP_HEAL_ONE, g_coopSelIdx); ShowToast(T(L"已为其补满血盾", L"已補滿血盾", L"Healed player")); }
        }
        if (Button(g, rx + hw + 8, ry, hw, T(L"冻结 / 解冻此人", L"凍結 / 解凍此人", L"Freeze / Unfreeze"), 34.f)) {
            static bool s_oneFrz = false;
            if (hasPeerSel) { s_oneFrz = !s_oneFrz; QueueSimpleJob(s_oneFrz ? JOB_COOP_FREEZE_ONE : JOB_COOP_UNFREEZE_ONE, g_coopSelIdx); ShowToast(s_oneFrz ? T(L"已冻结选中玩家", L"已凍結", L"Frozen") : T(L"已解冻选中玩家", L"已解凍", L"Unfrozen")); }
            else ShowToast(T(L"请先选中一名队友", L"請先選中隊友", L"Select a teammate first"));
        }
        ry += 40.f;
        if (Button(g, rx, ry, colW, T(L"击杀选中队友 (整活)", L"擊殺選中隊友", L"Kill Selected Player"), 34.f)) {
            if (hasPeerSel) { QueueSimpleJob(JOB_COOP_KILL_ONE, g_coopSelIdx); ShowToast(T(L"已执行", L"已執行", L"Done")); }
            else ShowToast(T(L"请先选中一名队友", L"請先選中隊友", L"Select a teammate first"));
        }
    } else {
        DisabledButton(g, rx + hw + 8, ry, hw, T(L"拉其到我身边", L"拉其到我身邊", L"Pull to Me"), hostTip, 34.f); ry += 40.f;
        DisabledButton(g, rx, ry, hw, T(L"为其满血满盾", L"為其滿血滿盾", L"Heal & Shield"), hostTip, 34.f);
        DisabledButton(g, rx + hw + 8, ry, hw, T(L"冻结/解冻此人", L"凍結/解凍此人", L"Freeze"), hostTip, 34.f); ry += 40.f;
        DisabledButton(g, rx, ry, colW, T(L"击杀选中队友 (整活)", L"擊殺選中隊友", L"Kill Selected"), hostTip, 34.f);
    }

    ry += 44.f;
    SectionTitle(g, rx, ry, colW, T(L"房主批量队友管理", L"房主批次隊友管理", L"Host Batch Actions"));
    ry += 28.f;
    if (ws.isHost) {
        if (Button(g, rx, ry, colW, T(L"传送所有队友到身边", L"傳送所有隊友到身邊", L"Teleport All to Me"), 34.f)) {
            QueueSimpleJob(JOB_COOP_TP_ALL); ShowToast(T(L"已传送队友至身边", L"已傳送隊友", L"Teleported all"));
        }
        ry += 40.f;
        if (Button(g, rx, ry, colW, T(L"复活全部倒地队友", L"復活全部倒地隊友", L"Revive All Teammates"), 34.f, true)) {
            QueueSimpleJob(JOB_COOP_REVIVE_ALL); ShowToast(T(L"已请求复活全队", L"已請求復活全隊", L"Revived team"));
        }
        ry += 40.f;
        if (Button(g, rx, ry, hw, T(L"冻结全队", L"凍結全隊", L"Freeze All"), 34.f)) {
            QueueSimpleJob(JOB_COOP_FREEZE_ALL); ShowToast(T(L"已冻结队友", L"已凍結隊友", L"Frozen"));
        }
        if (Button(g, rx + hw + 8, ry, hw, T(L"解冻全队", L"解凍全隊", L"Unfreeze All"), 34.f)) {
            QueueSimpleJob(JOB_COOP_UNFREEZE_ALL); ShowToast(T(L"已解除冻结", L"已解除凍結", L"Unfrozen"));
        }
        ry += 40.f;
        if (Button(g, rx, ry, colW, T(L"击杀所有队友 (整活)", L"擊殺所有隊友", L"Kill All Teammates"), 34.f)) {
            QueueSimpleJob(JOB_COOP_KILL_ALL); ShowToast(T(L"已执行", L"已執行", L"Done"));
        }
    } else {
        DisabledButton(g, rx, ry, colW, T(L"传送所有队友到身边", L"傳送所有隊友到身邊", L"Teleport All to Me"), hostTip, 34.f); ry += 40.f;
        DisabledButton(g, rx, ry, colW, T(L"复活全部倒地队友", L"復活全部倒地隊友", L"Revive All Teammates"), hostTip, 34.f); ry += 40.f;
        DisabledButton(g, rx, ry, hw, T(L"冻结全队", L"凍結全隊", L"Freeze All"), hostTip, 34.f);
        DisabledButton(g, rx + hw + 8, ry, hw, T(L"解冻全队", L"解凍全隊", L"Unfreeze All"), hostTip, 34.f); ry += 40.f;
        DisabledButton(g, rx, ry, colW, T(L"击杀所有队友", L"擊殺所有隊友", L"Kill All Teammates"), hostTip, 34.f);
    }
}

// =========================================================================
// PAGE 14: CO-OP FUN & PROTECTIONS
// =========================================================================
inline void PageCoopFun(Graphics& g, float x, float y, float w, float /*h*/, const WorldSnap& ws) {
    float colW = (w - 16.f) * 0.5f, rx = x + colW + 16.f;
    float ly = y, ry = y;

    SectionTitle(g, x, ly, colW, T(L"大陀螺 (Anti-Aim，不晃动本地第一人称)", L"大陀螺 (不晃動本地視角)", L"Anti-Aim (Local Camera Safe)"));
    ly += 30.f;
    Toggle(g, x, ly, colW, T(L"开启大陀螺同步旋转", L"開啟大陀螺同步旋轉", L"Enable Anti-Aim"), &C.antiAim); ly += 46.f;
    SliderReset(g, x, ly, colW, T(L"旋转角速度 (°/s)", L"旋轉角速度 (°/s)", L"Spin Speed"), &C.antiAimSpeed, 90.f, 1800.f, L"%.0f °/s", 720.f); ly += 52.f;
    SliderReset(g, x, ly, colW, T(L"外部同步俯仰角", L"外部同步俯仰角", L"Sync Pitch"), &C.antiAimPitch, -89.f, 89.f, L"%.0f°", -89.f);

    SectionTitle(g, rx, ry, colW, T(L"房主联机防护", L"房主連線防護", L"Host Protections"));
    ry += 30.f;
    const wchar_t* hostTip = T(L"仅房主有效", L"僅房主有效", L"Host only");
    if (ws.isHost) {
        Toggle(g, rx, ry, colW, T(L"房主防飞天拦截", L"房主防飛天攔截", L"Host Anti-Fly"), &C.hostAntiFly); ry += 42.f;
        Toggle(g, rx, ry, colW, T(L"房主防异常崩溃保护", L"房主防異常崩潰保護", L"Host Anti-Crash"), &C.hostAntiCrash);
    } else {
        DisabledButton(g, rx, ry, colW, T(L"房主防飞天拦截", L"房主防飛天攔截", L"Host Anti-Fly"), hostTip); ry += 44.f;
        DisabledButton(g, rx, ry, colW, T(L"房主防异常崩溃保护", L"房主防異常崩潰保護", L"Host Anti-Crash"), hostTip);
    }
}

// =========================================================================
// PAGE 15: CONFIG MANAGEMENT
// =========================================================================
inline void PageConfig(Graphics& g, float x, float y, float w, float /*h*/) {
    float colW = (w - 16.f) * 0.5f, rx = x + colW + 16.f;
    float ly = y, ry = y;

    SectionTitle(g, x, ly, colW, T(L"配置文件操作 (config.ini)", L"設定檔操作 (config.ini)", L"Config Operations"));
    ly += 30.f;
    if (Button(g, x, ly, colW, T(L"保存当前配置 (Save)", L"儲存目前設定 (Save)", L"Save Config"), 40.f, true)) {
        ShowToast(SaveConfig() ? T(L"配置已保存到 config.ini", L"設定已儲存", L"Config saved") : T(L"保存失败", L"儲存失敗", L"Save failed"));
    }
    ly += 48.f;
    if (Button(g, x, ly, colW, T(L"读取已保存配置 (Load)", L"讀取已儲存設定 (Load)", L"Load Config"), 40.f)) {
        ShowToast(LoadConfig() ? T(L"已加载 config.ini", L"已載入設定", L"Config loaded") : T(L"未找到配置文件", L"未找到設定檔", L"No config file"));
    }
    ly += 48.f;
    if (Button(g, x, ly, colW, T(L"初始化 / 恢复默认配置", L"初始化 / 恢復預設設定", L"Reset All Defaults"), 40.f)) {
        ResetConfigDefaults();
        ShowToast(T(L"已恢复全部默认参数", L"已恢復全部預設參數", L"Defaults restored"));
    }
    ly += 48.f;
    if (Button(g, x, ly, colW, T(L"删除本地配置文件 (Delete)", L"刪除本地設定檔", L"Delete Config File"), 40.f)) {
        ShowToast(DeleteConfig() ? T(L"已删除 config.ini", L"已刪除設定檔", L"Config deleted") : T(L"配置文件不存在", L"設定檔不存在", L"File not found"));
    }

    SectionTitle(g, rx, ry, colW, T(L"运行状态与自动扫描统计", L"執行狀態與自動掃描統計", L"Runtime & Catalog Status"));
    ry += 30.f;
    int nEq = 0, nAf = 0, nAu = 0, nIt = 0, nPk = 0, nSp = 0, nBt = 0;
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        nEq = (int)g_catEquip.size(); nAf = (int)g_catAffixes.size();
        nAu = (int)g_catAugments.size(); nIt = (int)g_catItems.size();
        nPk = (int)g_catPerks.size(); nSp = (int)g_catSuperItems.size(); nBt = (int)g_catBots.size();
    }
    FillRound(g, RectF(rx, ry, colW, 210.f), 10.f, CardBg());
    StrokeRound(g, RectF(rx + 0.5f, ry + 0.5f, colW - 1, 209.f), 10.f, Color(100, 155, 140, 255), 1.f);
    wchar_t st[256];
    swprintf(st, 256,
             T(L"主线程心跳 (GT Ticks): %llu\n装备/护甲/能力: %d 项  |  词条/模组: %d 项\n强化奖励: %d  |  物品奖励: %d\n专长奖励: %d  |  超强物品: %d\n敌方图鉴: %d 种\n路径: %%LOCALAPPDATA%%\\DeadZoneMod\\config.ini",
               L"主執行緒心跳: %llu\n裝備/護甲: %d  |  詞條/模組: %d\n強化: %d  |  物品: %d\n專長: %d  |  超強物品: %d\n敵方圖鑑: %d\n路徑: %%LOCALAPPDATA%%\\DeadZoneMod\\config.ini",
               L"Game Thread Ticks: %llu\nEquip/Armor: %d  |  Affixes/Mods: %d\nAugments: %d  |  Items: %d\nPerks: %d  |  Super Items: %d\nBots: %d\nPath: %%LOCALAPPDATA%%\\DeadZoneMod\\config.ini"),
             (unsigned long long)g_mtTickCount.load(), nEq, nAf, nAu, nIt, nPk, nSp, nBt);
    TextWrap(g, st, RectF(rx + 14, ry + 14, colW - 28, 182), DimC(), g_fontS);
}

// =========================================================================
// PAGE 16: ESP & COMBAT COLORS (Built-in HSV Picker)
// =========================================================================
inline void PageColors(Graphics& g, float x, float y, float w, float /*h*/) {
    struct ColEntry { const wchar_t* sc; const wchar_t* tc; const wchar_t* en; int* ptr; int defRgb; };
    static ColEntry kCols[] = {
        { L"敌人方框",   L"敵人方框",   L"Enemy Box",    &C.colEnemyBox,   0xFF5577 },
        { L"敌人可见",   L"敵人可見",   L"Enemy Vis",    &C.colEnemyVis,   0x4BFF8B },
        { L"敌人遮挡",   L"敵人遮擋",   L"Enemy Occ",    &C.colEnemyOcc,   0xFF4B5C },
        { L"敌人头点",   L"敵人頭點",   L"Enemy Head",   &C.colEnemyHead,  0xFFE65B },
        { L"敌人文字",   L"敵人文字",   L"Enemy Text",   &C.colEnemyName,  0xFFFFFF },
        { L"敌人血条",   L"敵人血條",   L"Enemy HP Bar", &C.colEnemyHpBar, 0x52FF8F },
        { L"敌人盾条",   L"敵人盾條",   L"Enemy Shield", &C.colEnemyShBar, 0x4BC8FF },
        { L"敌人射线",   L"敵人射線",   L"Enemy Rays",   &C.colEnemyRays,  0x8B6CFF },
        { L"枪械标记",   L"槍械標記",   L"Weapon Box",   &C.colWepBox,     0x5CE1FF },
        { L"枪械文字",   L"槍械文字",   L"Weapon Text",  &C.colWepText,    0xFFFFFF },
        { L"枪械射线",   L"槍械射線",   L"Weapon Rays",  &C.colWepRays,    0x76EBFF },
        { L"制造台色",   L"製造台色",   L"Fabricator",   &C.colWepFab,     0xFFB84D },
        { L"自瞄圆环",   L"自瞄圓環",   L"Aimbot FOV",   &C.colAimFov,     0x8B6CFF },
        { L"自瞄锁线",   L"自瞄鎖線",   L"Aimbot Line",  &C.colAimLine,    0x76EBFF },
        { L"子追圆环",   L"子追圓環",   L"BT FOV",       &C.colBtFov,      0xFF6BC9 },
        { L"子追锁线",   L"子追鎖線",   L"BT Line",      &C.colBtLine,     0xFFE65B },
    };
    constexpr int kCnt = (int)(sizeof(kCols) / sizeof(kCols[0]));
    if (g_colorSelIdx < 0 || g_colorSelIdx >= kCnt) g_colorSelIdx = 0;

    float colW = (w - 16.f) * 0.5f, rx = x + colW + 16.f;
    SectionTitle(g, x, y, colW, T(L"选择配色项 (共 16 项)", L"選擇配色項 (共 16 項)", L"Color Targets (16)"));
    float ly = y + 30.f;
    float sw2 = (colW - 8.f) * 0.5f;
    for (int i = 0; i < kCnt; ++i) {
        int r = i / 2, c = i % 2;
        float bx = x + c * (sw2 + 8.f), by = ly + r * 42.f;
        bool sel = (g_colorSelIdx == i), hov = MouseIn(bx, by, sw2, 36.f);
        FillRound(g, RectF(bx, by, sw2, 36.f), 7, sel ? Color(255, 62, 50, 118) : (hov ? Color(255, 44, 48, 70) : Color(255, 30, 33, 46)));
        StrokeRound(g, RectF(bx + 0.5f, by + 0.5f, sw2 - 1, 35.f), 7, sel ? ValueC() : Color(80, 160, 165, 200), sel ? 1.6f : 1.f);
        FillRound(g, RectF(bx + 8.f, by + 8.f, 20.f, 20.f), 5.f, RgbColor(*kCols[i].ptr, 255));
        Text(g, T(kCols[i].sc, kCols[i].tc, kCols[i].en), RectF(bx + 34.f, by, sw2 - 38.f, 36.f), TextC(), g_fontS);
        if (Clicked(bx, by, sw2, 36.f)) g_colorSelIdx = i;
    }

    // Right Column: Built-in HSV Picker
    float ry = y;
    SectionTitle(g, rx, ry, colW, T(L"内置 HSV 调色盘", L"內建 HSV 調色盤", L"Built-in HSV Color Picker"));
    ry += 30.f;
    int& curRgb = *kCols[g_colorSelIdx].ptr;
    float hv = 0, sv = 1, vv = 1;
    RgbToHsv(curRgb, hv, sv, vv);
    EnsureColorPickerBitmaps(hv);

    float svX = rx, svY = ry, svW = colW, svH = 190.f;
    if (g_colorSvBmp) g.DrawImage(g_colorSvBmp, RectF(svX, svY, svW, svH));
    StrokeRound(g, RectF(svX, svY, svW, svH), 4.f, Color(180, 255, 255, 255), 1.2f);
    if (Clicked(svX, svY, svW, svH) || (MouseIn(svX, svY, svW, svH) && g_mdown && g_colorDragMode == 0)) g_colorDragMode = 1;
    if (g_colorDragMode == 1 && g_mdown) {
        sv = std::max(0.f, std::min(1.f, (g_mx - svX) / svW));
        vv = std::max(0.f, std::min(1.f, 1.f - (g_my - svY) / svH));
        curRgb = HsvToRgb(hv, sv, vv);
    }
    Pen pCur(Color(255, 255, 255, 255), 2.f);
    g.DrawEllipse(&pCur, svX + sv * svW - 6.f, svY + (1.f - vv) * svH - 6.f, 12.f, 12.f);

    float hueY = svY + svH + 14.f, hueH = 24.f;
    if (g_colorHueBmp) g.DrawImage(g_colorHueBmp, RectF(svX, hueY, svW, hueH));
    StrokeRound(g, RectF(svX, hueY, svW, hueH), 4.f, Color(160, 255, 255, 255), 1.f);
    if (Clicked(svX, hueY, svW, hueH) || (MouseIn(svX, hueY, svW, hueH) && g_mdown && g_colorDragMode == 0)) g_colorDragMode = 2;
    if (g_colorDragMode == 2 && g_mdown) {
        hv = std::max(0.f, std::min(359.9f, ((g_mx - svX) / svW) * 360.f));
        curRgb = HsvToRgb(hv, sv, vv);
    }
    float hx = svX + (hv / 360.f) * svW;
    FillRound(g, RectF(hx - 3.f, hueY - 2.f, 6.f, hueH + 4.f), 2.f, TextC());

    // Hex Preview + Quick Presets
    float py = hueY + hueH + 16.f;
    FillRound(g, RectF(rx, py, 44.f, 34.f), 7.f, RgbColor(curRgb, 255));
    wchar_t hex[32]; swprintf(hex, 32, L"#%06X", curRgb & 0xFFFFFF);
    Text(g, hex, RectF(rx + 54.f, py, 120.f, 34.f), ValueC(), g_font);

    static const int kPre[8] = { 0xFF4B5C, 0xFFB84D, 0xFFE65B, 0x4BFF8B, 0x5CE1FF, 0x8B6CFF, 0xFF6BC9, 0xFFFFFF };
    float px = rx + 164.f, ps = (colW - 164.f - 7.f * 4.f) / 8.f;
    for (int i = 0; i < 8; ++i) {
        float sx = px + i * (ps + 4.f);
        FillRound(g, RectF(sx, py + 4.f, ps, 26.f), 5.f, RgbColor(kPre[i], 255));
        if (Clicked(sx, py + 4.f, ps, 26.f)) curRgb = kPre[i];
    }

    py += 46.f;
    float bw2 = (colW - 8.f) * 0.5f;
    if (Button(g, rx,          py, bw2, T(L"重置当前项", L"重置目前項", L"Reset This"), 36.f)) curRgb = kCols[g_colorSelIdx].defRgb;
    if (Button(g, rx + bw2 + 8, py, bw2, T(L"全部恢复默认", L"全部恢復預設", L"Reset All"), 36.f)) {
        for (auto& c : kCols) *c.ptr = c.defRgb;
        ShowToast(T(L"已恢复全部默认配色", L"已恢復全部預設配色", L"Colors reset"));
    }
}

// ---- Master Page Router ----
inline void DrawPageContent(Graphics& g, int pageId, float x, float y, float w, float h, const WorldSnap& ws) {
    switch (pageId) {
        case PAGE_ESP_ENEMY:     PageEspEnemy(g, x, y, w, h); break;
        case PAGE_ESP_WEAPON:    PageEspWeapon(g, x, y, w, h); break;
        case PAGE_AIM:           PageAim(g, x, y, w, h); break;
        case PAGE_BT:            PageBulletTrack(g, x, y, w, h); break;
        case PAGE_WEAPON:        PageWeapon(g, x, y, w, h); break;
        case PAGE_DMG_ELEM:      PageDmgElement(g, x, y, w, h); break;
        case PAGE_REWARDS:       PageRewards(g, x, y, w, h); break;
        case PAGE_ARMORY:        PageArmory(g, x, y, w, h); break;
        case PAGE_ENEMY_ATTR:    PageEnemyAttr(g, x, y, w, h); break;
        case PAGE_WAVE_CTRL:     PageWaveCtrl(g, x, y, w, h, ws); break;
        case PAGE_ENEMY_SUMM:    PageEnemyDirectory(g, x, y, w, h); break;
        case PAGE_PLAYER_SHIELD: PagePlayerShield(g, x, y, w, h, ws); break;
        case PAGE_MOVEMENT:      PageMovement(g, x, y, w, h); break;
        case PAGE_COOP_PLAYERS:  PageCoopPlayers(g, x, y, w, h, ws); break;
        case PAGE_COOP_FUN:      PageCoopFun(g, x, y, w, h, ws); break;
        case PAGE_CONFIG:        PageConfig(g, x, y, w, h); break;
        case PAGE_COLORS:        PageColors(g, x, y, w, h); break;
        default: break;
    }
}

} // namespace dz_mod
