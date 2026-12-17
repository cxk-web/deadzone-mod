#pragma once
#include <mutex>
#include <vector>
#include <string>
#include <unordered_map>
#include <algorithm>
#include "config.h"

namespace dz_mod {

// ---- Runtime Catalog Entries (Auto-discovered from GObjects!) ----
struct AssetEntry {
    uintptr_t    uobj = 0;
    std::string  rawName;
    std::wstring label;
    std::string  equipSlot;
    int          majorCat = EMAJ_PRIMARY;
    int          subCat   = GCAT_AR;
    int          rarity   = 1;
    std::string  groupTag; // e.g., Perk family ("Cryo", "Berserker") or Element tag
    std::string  pkgPath;  // Full package path for SoftObjectPtr (e.g. /Game/Items/Affixes/Weapons/Affix_CryoFreeze)
    ue5::FPrimaryAssetId primaryId{};
};

struct BotEntry {
    uintptr_t    uobj = 0;
    std::string  rawName;
    std::wstring label;
    int          tier = 0; // 0=Regular, 1=Elite/Heavy, 2=Boss
};

// ---- Live World Snapshots ----
struct WorldSnap {
    uintptr_t world = 0;
    uintptr_t gm = 0;
    uintptr_t gs = 0;
    uintptr_t localPC = 0;
    uintptr_t localPawn = 0;
    uintptr_t localPS = 0;
    uintptr_t invMgr = 0;
    bool      isAuthority = false;
    bool      isHost = false;
    float     playerHp = 0, playerMaxHp = 100;
    float     playerShield = 0, playerMaxShield = 0;
    int       difficulty = 0;
    int       waveNum = 0;
    int       encCleared = 0;
    int       encTotal = 0;
    int       enemiesLive = 0;
    ue5::Vec3 playerLoc{};
};

struct EnemySnap {
    uintptr_t    actor = 0;
    std::wstring label;
    float        hp = 0, maxHp = 100;
    float        shield = 0, maxShield = 0;
    float        distM = 0;
    bool         visible = true;
    bool         isAlive = true;
    bool         isBoss = false;
    ue5::Vec3    origin{};
    ue5::Vec3    headPos{};
    ue5::Vec3    chestPos{};
    ue5::Vec3    legsPos{};
    ue5::Vec3    boxCenter{};
    ue5::Vec3    boxExtent{38, 38, 92};
    ue5::Quat    boxRot{0, 0, 0, 1};
    ue5::Vec3    vel{};
};

enum WepSpotKind : int {
    WSK_DROP = 0,
    WSK_BUNDLE = 1,
    WSK_FABRICATOR = 2,
    WSK_CRATE = 3
};

struct WeaponSpotSnap {
    uintptr_t    actor = 0;
    int          kind = WSK_DROP;
    int          gunCat = GCAT_AR;
    int          rarity = 1;
    int          level = 1;
    float        distM = 0;
    std::wstring label;
    std::wstring detail;
    ue5::Vec3    pos{};
};

struct CoopPlayerSnap {
    uintptr_t    ps = 0;
    uintptr_t    pawn = 0;
    std::wstring name;
    bool         isHost = false;
    bool         isLocal = false;
    bool         isDead = false;
    float        hp = 0, maxHp = 100;
    float        shield = 0, maxShield = 0;
    ue5::Vec3    loc{};
};

// ---- Global Shared State ----
inline std::mutex g_snapMtx;
inline ue5::SeqCam g_cam{};
inline std::atomic<uintptr_t> g_localPCAtom{0};
inline std::atomic<uint64_t>  g_mtTickCount{0};

inline WorldSnap                   g_worldSnap{};
inline std::vector<EnemySnap>      g_enemySnap;
inline std::vector<WeaponSpotSnap> g_weaponSpotSnap;
inline std::vector<CoopPlayerSnap> g_coopSnap;

// Auto-discovered Catalogs (re-scanned automatically on Lobby -> Match world transitions!)
inline std::atomic<bool>        g_catalogReady{false};
inline uintptr_t                g_catalogWorld = 0;
inline ULONGLONG                g_lastCatalogScanMs = 0;
inline std::vector<AssetEntry>  g_catEquip;       // Weapons (Primary/Secondary/Melee) + Armor (4) + Abilities (4)
inline std::vector<AssetEntry>  g_catAffixes;     // 57 Affix_* + 19 WeaponMod_*
inline std::vector<AssetEntry>  g_catAugments;    // Reward 1: 强化奖励 (Augments)
inline std::vector<AssetEntry>  g_catItems;       // Reward 2: 物品奖励 (Items Rare/Epic/Legendary)
inline std::vector<AssetEntry>  g_catPerks;       // Reward 3: 专长奖励 (V2 Perk Parents & Children)
inline std::vector<AssetEntry>  g_catSuperItems;  // Reward 4: 超强物品奖励 (Mythical Echoes)
inline std::vector<BotEntry>    g_catBots;        // 56 OakBotData

// Cached Game-Thread bone & visibility data per enemy actor (stored as local offsets to eliminate fast-movement lag!)
struct EnemyGtCache {
    ue5::Vec3 headLocalOffset{0, 0, 68};
    ue5::Vec3 boxLocalOffset{0, 0, 0};
    ue5::Vec3 boxExtent{38, 38, 88};
    ue5::Vec3 prevPos{};
    ue5::Vec3 vel{};
    ULONGLONG lastVelMs = 0;
    bool      hasHead = false;
    bool      hasBounds = false;
    bool      visible = true;
    bool      isAlive = true;
    ULONGLONG lastVisMs = 0;
};
inline std::mutex g_gtCacheMtx;
inline std::unordered_map<uintptr_t, EnemyGtCache> g_enemyGtCache;

// ---- Live Camera Reader (Lock-Free, Zero-Drift) ----
inline ue5::CamView ReadCameraLive(uintptr_t pc, int sw, int sh) {
    if (!pc || sw <= 0 || sh <= 0) return {};
    uintptr_t camMgr = ue5::SafeRead<uintptr_t>(pc + dz::kPCCameraManager);
    if (!ue5::CanRead(camMgr + dz::kCamCachePOV, 0x38)) return {};
    ue5::Vec3    loc = ue5::SafeRead<ue5::Vec3>(camMgr + dz::kCamCachePOV + 0x00);
    ue5::Rotator rot = ue5::SafeRead<ue5::Rotator>(camMgr + dz::kCamCachePOV + 0x18);
    float        fov = ue5::SafeRead<float>(camMgr + dz::kCamCachePOV + 0x30);
    if (!std::isfinite(loc.x) || !std::isfinite(rot.yaw)) return {};
    ue5::CamView v = ue5::BuildCamView(loc, rot, fov, sw, sh);
    g_cam.Publish(v);
    return v;
}

// ---- Dynamic Catalog Discovery (Re-scans on World transition or incomplete lobby catalog!) ----
inline void BuildCatalogsOnce(bool forceRescan = false) {
    if (!ue5::g_base) return;
    ULONGLONG now = GetTickCount64();
    if (!forceRescan) {
        if (g_catalogReady.load()) return;
        if (g_lastCatalogScanMs > 0 && now - g_lastCatalogScanMs < 4000) return;
    }
    g_lastCatalogScanMs = now;
    uintptr_t chunks = ue5::SafeRead<uintptr_t>(ue5::g_base + dz::kRvaGObjects);
    int32_t numEl = ue5::SafeRead<int32_t>(ue5::g_base + dz::kRvaGObjects + dz::kGObjectsNumElemsOff);
    int32_t numCh = ue5::SafeRead<int32_t>(ue5::g_base + dz::kRvaGObjects + dz::kGObjectsNumChunksOff);
    if (!chunks || numEl <= 0 || numCh <= 0 || numCh > 128) return;

    std::vector<AssetEntry> equip, affixes, augs, items, perks, supers;
    std::vector<BotEntry> bots;

    for (int ci = 0; ci < numCh; ++ci) {
        uintptr_t ch = ue5::SafeRead<uintptr_t>(chunks + (uintptr_t)ci * 8);
        if (!ue5::CanRead(ch, 24)) continue;
        int cnt = std::min(65536, numEl - ci * 65536);
        for (int i = 0; i < cnt; ++i) {
            uintptr_t u = ue5::SafeRead<uintptr_t>(ch + (uintptr_t)i * dz::kFUObjectItemStride + dz::kFUObjectItemObjOff);
            if (!u || !ue5::CanRead(u, 0x28)) continue;
            std::string cn = ue5::GetClassName(u);
            if (cn != "OakAbilityAsset" && cn != "OakAugmentAsset" && cn != "OakBotData") continue;
            std::string nm = ue5::GetObjName(u);
            if (nm.empty() || nm.rfind("Default__", 0) == 0) continue;

            if (cn == "OakBotData") {
                BotEntry b{};
                b.uobj = u; b.rawName = nm; b.label = PrettyAssetName(nm);
                if (nm.find("Boss") != std::string::npos || nm.find("Dread") != std::string::npos || nm.find("Titan") != std::string::npos) b.tier = 2;
                else if (nm.find("Heavy") != std::string::npos || nm.find("Aegis") != std::string::npos || nm.find("Rocket") != std::string::npos || nm.find("Gold") != std::string::npos || nm.find("Welding") != std::string::npos) b.tier = 1;
                bots.push_back(std::move(b));
                continue;
            }

            AssetEntry e{};
            e.uobj = u;
            e.rawName = nm;
            e.label = PrettyAssetName(nm);
            e.primaryId = ue5::SafeRead<ue5::FPrimaryAssetId>(u + dz::kDataAssetIdOff);
            e.rarity = ue5::SafeRead<uint8_t>(u + dz::kItemAssetRarityOff);
            e.equipSlot = ue5::GetFName(ue5::SafeRead<int32_t>(u + dz::kItemAssetEquipSlotOff));
            uintptr_t outer = ue5::SafeRead<uintptr_t>(u + dz::kUObjOuterOff);
            e.pkgPath = outer ? ue5::GetObjName(outer) : "";
            auto tags = ue5::ReadTagContainer(u + dz::kDataAssetTagsOff);

            if (cn == "OakAugmentAsset") {
                std::string augType = ue5::GetFName(ue5::SafeRead<int32_t>(u + dz::kAugAssetTypeOff));
                if (augType == "ID.Augment.Type.Augment") {
                    e.groupTag = "Augment";
                    augs.push_back(std::move(e));
                } else if (augType == "ID.Perk.Type.Parent" || augType == "ID.Perk.Type.Child") {
                    // Extract family name from Perk_V2_<Family>_...
                    std::string fam = "Other";
                    if (nm.rfind("Perk_V2_", 0) == 0) {
                        size_t p2 = nm.find('_', 8);
                        if (p2 != std::string::npos) fam = nm.substr(8, p2 - 8);
                    }
                    e.groupTag = fam;
                    e.rarity = (augType == "ID.Perk.Type.Parent") ? 5 : 3;
                    perks.push_back(std::move(e));
                }
                continue;
            }

            // OakAbilityAsset classification
            if (nm.rfind("Item_Bot_", 0) == 0) continue;

            // 1) Affixes & WeaponMods
            bool isAffix = (nm.rfind("Affix_", 0) == 0) || (nm.rfind("WeaponMod_", 0) == 0);
            if (!isAffix) {
                for (const auto& t : tags) if (t.find("Weapon.Affix") != std::string::npos) { isAffix = true; break; }
            }
            if (isAffix) {
                if (nm.find("_Ability") != std::string::npos) continue; // skip internal ability sub-assets
                e.groupTag = (nm.rfind("WeaponMod_", 0) == 0) ? "Mod" : "Affix";
                for (const auto& t : tags) {
                    if (t.find("DamageType.ElementType.") != std::string::npos) { e.groupTag = "Elem"; break; }
                }
                affixes.push_back(std::move(e));
                continue;
            }

            // 2) Equippable Weapons, Armor 4-Piece, Abilities
            if (e.equipSlot == "EquipSlot.WeaponSlot.1" && nm.rfind("Item_Gun_", 0) == 0) {
                e.majorCat = EMAJ_PRIMARY; e.subCat = ClassifyGunSubCat(nm, tags);
                equip.push_back(std::move(e)); continue;
            }
            if (e.equipSlot == "EquipSlot.WeaponSlot.2" && nm.rfind("Item_Gun_", 0) == 0) {
                e.majorCat = EMAJ_SECONDARY; e.subCat = ClassifyGunSubCat(nm, tags);
                equip.push_back(std::move(e)); continue;
            }
            if (e.equipSlot == "EquipSlot.QuickMelee") {
                e.majorCat = EMAJ_MELEE; e.subCat = GCAT_MELEE;
                equip.push_back(std::move(e)); continue;
            }
            if (e.equipSlot.rfind("EquipSlot.Armor.", 0) == 0) {
                e.majorCat = EMAJ_ARMOR;
                if (e.equipSlot.find("Helmet") != std::string::npos) e.subCat = 0;
                else if (e.equipSlot.find("Chest") != std::string::npos) e.subCat = 1;
                else if (e.equipSlot.find("Hands") != std::string::npos) e.subCat = 2;
                else e.subCat = 3;
                equip.push_back(std::move(e)); continue;
            }
            if (e.equipSlot == "EquipSlot.Ability.1" && nm.rfind("Item_Ability_", 0) == 0) {
                e.majorCat = EMAJ_ABILITY; e.subCat = 0;
                equip.push_back(std::move(e)); continue;
            }

            // 3) Super Items (Mythical Echoes) vs Regular Items
            bool isEcho = false, isItemPerk = false;
            for (const auto& t : tags) {
                if (t == "ItemType.Perk.Echo") isEcho = true;
                if (t == "ItemType.Perk") isItemPerk = true;
            }
            if (isEcho || nm.rfind("Item_Echo_", 0) == 0) {
                e.rarity = 6; e.groupTag = "Echo";
                supers.push_back(std::move(e));
            } else if (isItemPerk && nm.rfind("Item_", 0) == 0) {
                if (e.rarity < 1 || e.rarity > 6) {
                    if (nm.size() > 2 && nm.substr(nm.size() - 2) == "_L") e.rarity = 5;
                    else if (nm.size() > 2 && nm.substr(nm.size() - 2) == "_E") e.rarity = 4;
                    else e.rarity = 3;
                }
                items.push_back(std::move(e));
            }
        }
    }

    auto byName = [](const AssetEntry& a, const AssetEntry& b) { return a.rawName < b.rawName; };
    std::sort(equip.begin(), equip.end(), byName);
    std::sort(affixes.begin(), affixes.end(), byName);
    std::sort(augs.begin(), augs.end(), byName);
    std::sort(items.begin(), items.end(), byName);
    std::sort(perks.begin(), perks.end(), [](const AssetEntry& a, const AssetEntry& b) {
        if (a.groupTag != b.groupTag) return a.groupTag < b.groupTag;
        if (a.rarity != b.rarity) return a.rarity > b.rarity; // Parents before children
        return a.rawName < b.rawName;
    });
    std::sort(supers.begin(), supers.end(), byName);
    std::sort(bots.begin(), bots.end(), [](const BotEntry& a, const BotEntry& b) {
        if (a.tier != b.tier) return a.tier < b.tier;
        return a.rawName < b.rawName;
    });

    if (!equip.empty() || !augs.empty() || !bots.empty()) {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        g_catEquip = std::move(equip);
        g_catAffixes = std::move(affixes);
        g_catAugments = std::move(augs);
        g_catItems = std::move(items);
        g_catPerks = std::move(perks);
        g_catSuperItems = std::move(supers);
        g_catBots = std::move(bots);
        // Only mark fully complete once Dungeon assets (bots + perks + affixes) have loaded!
        bool full = (!g_catBots.empty() && !g_catPerks.empty() && g_catAffixes.size() >= 20 && !g_catSuperItems.empty());
        g_catalogReady.store(full);
    }
}

// ---- Fast Per-Frame Enemy Refresh (Zero-Lag Projection!) ----
inline void RefreshEnemiesForFrame(std::vector<EnemySnap>& out, const ue5::Vec3& camLoc) {
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        out = g_enemySnap;
    }
    for (auto& e : out) {
        if (!ue5::IsLiveUObject(e.actor)) continue;
        ue5::Vec3 loc{};
        if (ue5::GetActorLocation(e.actor, loc)) {
            ue5::Vec3 delta = loc - e.origin;
            e.origin = loc;
            e.headPos = e.headPos + delta;
            e.chestPos = e.chestPos + delta;
            e.legsPos = e.legsPos + delta;
            e.boxCenter = e.boxCenter + delta;
            e.distM = (float)((loc - camLoc).Length() * 0.01);
        }
        uintptr_t attr = ue5::SafeRead<uintptr_t>(e.actor + dz::kOakCharAttributes);
        if (ue5::CanRead(attr + dz::kAttrShieldMax + 0x10, 4)) {
            e.hp = ue5::SafeRead<float>(attr + dz::kAttrHealth + dz::kAttrCurOff);
            e.maxHp = ue5::SafeRead<float>(attr + dz::kAttrHealthMax + dz::kAttrCurOff);
            e.shield = ue5::SafeRead<float>(attr + dz::kAttrShield + dz::kAttrCurOff);
            e.maxShield = ue5::SafeRead<float>(attr + dz::kAttrShieldMax + dz::kAttrCurOff);
        }
    }
    {
        std::lock_guard<std::mutex> glk(g_gtCacheMtx);
        for (auto& e : out) {
            auto it = g_enemyGtCache.find(e.actor);
            if (it != g_enemyGtCache.end()) {
                e.isAlive = it->second.isAlive;
                e.visible = it->second.visible;
            }
        }
        out.erase(std::remove_if(out.begin(), out.end(), [](const EnemySnap& e) {
            return !e.isAlive || e.hp <= 0.01f || !ue5::IsLiveUObject(e.actor);
        }), out.end());
    }
}

// ---- Main World Scanner (Runs on Worker Thread every 50ms) ----
inline void ScanWorldActors(int sw, int sh, bool scanStatic) {
    uintptr_t w = ue5::GetGWorld();
    WorldSnap ws{};
    ws.world = w;
    if (!w) {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        g_worldSnap = ws;
        g_enemySnap.clear();
        g_weaponSpotSnap.clear();
        g_coopSnap.clear();
        return;
    }

    if (w != g_catalogWorld) {
        g_catalogWorld = w;
        g_catalogReady.store(false);
        g_lastCatalogScanMs = 0;
    }
    if (!g_catalogReady.load()) BuildCatalogsOnce(false);

    ws.gm = ue5::SafeRead<uintptr_t>(w + dz::kWorldAuthorityGameMode);
    ws.gs = ue5::SafeRead<uintptr_t>(w + dz::kWorldGameState);
    uintptr_t gi = ue5::SafeRead<uintptr_t>(w + dz::kWorldGameInstance);
    uintptr_t lpArr = gi ? ue5::SafeRead<uintptr_t>(gi + dz::kGameInstLocalPlayers) : 0;
    uintptr_t lp0 = lpArr ? ue5::SafeRead<uintptr_t>(lpArr) : 0;
    ws.localPC = lp0 ? ue5::SafeRead<uintptr_t>(lp0 + dz::kLocalPlayerPC) : 0;
    g_localPCAtom.store(ws.localPC, std::memory_order_relaxed);

    if (ws.localPC && ue5::IsLiveUObject(ws.localPC)) {
        ws.localPawn = ue5::SafeRead<uintptr_t>(ws.localPC + dz::kPCAcknowledgedPawn);
        if (!ws.localPawn) ws.localPawn = ue5::SafeRead<uintptr_t>(ws.localPC + 0x0DA8); // CachedPawn fallback
        ws.localPS   = ue5::SafeRead<uintptr_t>(ws.localPC + dz::kControllerPlayerState);
        ws.invMgr    = ue5::SafeRead<uintptr_t>(ws.localPC + dz::kOakPCInventoryMgr);
        ws.isAuthority = (ue5::SafeRead<uint8_t>(ws.localPC + dz::kActorRole) == 3) || (ws.gm != 0);
        if (ws.localPS && ue5::IsLiveUObject(ws.localPS)) {
            ws.isHost = ue5::SafeRead<uint8_t>(ws.localPS + dz::kPSIsHost) != 0 || ws.isAuthority;
        }
        ReadCameraLive(ws.localPC, sw, sh);
    }

    if (ws.localPawn && ue5::IsLiveUObject(ws.localPawn)) {
        ue5::GetActorLocation(ws.localPawn, ws.playerLoc);
        uintptr_t attr = ue5::SafeRead<uintptr_t>(ws.localPawn + dz::kOakCharAttributes);
        if (ue5::CanRead(attr + dz::kAttrShieldMax + 0x10, 4)) {
            ws.playerHp = ue5::SafeRead<float>(attr + dz::kAttrHealth + dz::kAttrCurOff);
            ws.playerMaxHp = ue5::SafeRead<float>(attr + dz::kAttrHealthMax + dz::kAttrCurOff);
            ws.playerShield = ue5::SafeRead<float>(attr + dz::kAttrShield + dz::kAttrCurOff);
            ws.playerMaxShield = ue5::SafeRead<float>(attr + dz::kAttrShieldMax + dz::kAttrCurOff);
        }
    }

    if (ws.gs && ue5::IsLiveUObject(ws.gs)) {
        ws.difficulty = ue5::SafeRead<uint8_t>(ws.gs + dz::kGSCurrentDifficulty);
        ws.encTotal   = ue5::SafeRead<int32_t>(ws.gs + 0x0E78);
        ws.encCleared = ue5::SafeRead<int32_t>(ws.gs + 0x0E7C);
        ws.waveNum    = ue5::SafeRead<int32_t>(ws.gs + dz::kGSWaveIndex);
    }

    // Scan across ALL loaded UWorld::Levels (fallback to PersistentLevel) so no sublevel enemies/pickups are missed!
    std::vector<uintptr_t> levels;
    uintptr_t lvArr = ue5::SafeRead<uintptr_t>(w + dz::kWorldLevels);
    int32_t   lvCnt = ue5::SafeRead<int32_t>(w + dz::kWorldLevels + 8);
    if (lvArr && lvCnt > 0 && lvCnt <= 64) {
        for (int li = 0; li < lvCnt; ++li) {
            uintptr_t lv = ue5::SafeRead<uintptr_t>(lvArr + (uintptr_t)li * 8);
            if (lv && ue5::CanRead(lv + dz::kLevelActors, 16)) levels.push_back(lv);
        }
    }
    if (levels.empty()) {
        uintptr_t pl = ue5::SafeRead<uintptr_t>(w + dz::kWorldPersistentLevel);
        if (pl) levels.push_back(pl);
    }

    // Always scan live enemies while in-world so One-Hit Kill, Kill All, Aim/BT, and ESP never miss pooled respawns!
    bool wantEnemies = (ws.localPawn != 0);
    bool wantWeapons = C.espWeapon && scanStatic;

    std::vector<EnemySnap> newEnemies;
    std::vector<WeaponSpotSnap> newWeapons;

    if (!levels.empty() && (wantEnemies || wantWeapons)) {
        std::lock_guard<std::mutex> glk(g_gtCacheMtx);
        for (uintptr_t lv : levels) {
            uintptr_t arrData = ue5::SafeRead<uintptr_t>(lv + dz::kLevelActors);
            int32_t   arrCnt  = ue5::SafeRead<int32_t>(lv + dz::kLevelActors + 8);
            if (!arrData || arrCnt <= 0 || arrCnt > 32768) continue;
            for (int32_t i = 0; i < arrCnt; ++i) {
                uintptr_t a = ue5::SafeRead<uintptr_t>(arrData + (uintptr_t)i * 8);
                if (!a || a == ws.localPawn || !ue5::IsLiveUObject(a)) continue;
                std::string cn = ue5::GetClassName(a);
                if (cn.empty()) continue;

                // 1) Enemy Bot Detection (check CharBot / Bot / Boss / OakCharacter inheritance with r_BotConfigData != null && !bIsPet)
                bool maybeBot = (cn.find("CharBot") != std::string::npos || cn.find("OakCharacter") != std::string::npos ||
                                 cn.find("Boss") != std::string::npos || cn.find("Bot_") != std::string::npos);
                if (wantEnemies && maybeBot) {
                    uintptr_t botData = ue5::SafeRead<uintptr_t>(a + dz::kOakCharBotConfigData);
                    bool isPet = ue5::SafeRead<uint8_t>(a + dz::kOakCharIsPet) != 0;
                    if (botData && !isPet && ue5::IsLiveUObject(botData)) {
                        uintptr_t attr = ue5::SafeRead<uintptr_t>(a + dz::kOakCharAttributes);
                        if (!ue5::CanRead(attr + dz::kAttrShieldMax + 0x10, 4)) continue;
                        float hp = ue5::SafeRead<float>(attr + dz::kAttrHealth + dz::kAttrCurOff);
                        float maxHp = ue5::SafeRead<float>(attr + dz::kAttrHealthMax + dz::kAttrCurOff);
                        if (hp <= 0.01f || maxHp <= 0.01f) continue;

                        ue5::Vec3 loc{};
                        if (!ue5::GetActorLocation(a, loc)) continue;

                        EnemySnap es{};
                        es.actor = a;
                        std::string bdName = ue5::GetObjName(botData);
                        es.label = PrettyAssetName(bdName);
                        es.isBoss = (bdName.find("Boss") != std::string::npos || bdName.find("Dread") != std::string::npos || maxHp >= 4000.f);
                        es.hp = hp; es.maxHp = maxHp;
                        es.shield = ue5::SafeRead<float>(attr + dz::kAttrShield + dz::kAttrCurOff);
                        es.maxShield = ue5::SafeRead<float>(attr + dz::kAttrShieldMax + dz::kAttrCurOff);
                        es.origin = loc;
                        es.distM = (float)((loc - ws.playerLoc).Length() * 0.01);
                        uintptr_t rootC = ue5::SafeRead<uintptr_t>(a + dz::kActorRootComp);
                        if (ue5::CanRead(rootC + dz::kSceneCompToWorld, 32)) {
                            ue5::Quat rq = ue5::SafeRead<ue5::Quat>(rootC + dz::kSceneCompToWorld);
                            double qlen = rq.x*rq.x + rq.y*rq.y + rq.z*rq.z + rq.w*rq.w;
                            if (std::isfinite(qlen) && qlen > 0.5 && qlen < 1.5) es.boxRot = rq;
                        }

                        // NOTE: Do NOT drop actors here if cached isAlive==false!
                        // Pooled bots reuse the exact same actor address upon respawn, so keep them in g_enemySnap
                        // so Game Thread refreshes IsAlive() & LineOfSightTo() — DrawEnemyESP & Aim/BT filter !isAlive!
                        auto it = g_enemyGtCache.find(a);
                        if (it != g_enemyGtCache.end()) {
                            es.isAlive = it->second.isAlive;
                            es.visible = it->second.visible;
                            if (it->second.hasBounds) {
                                es.boxCenter = loc + it->second.boxLocalOffset;
                                es.boxExtent = it->second.boxExtent;
                            } else {
                                es.boxCenter = loc;
                                es.boxExtent = {38.0, 38.0, 88.0};
                            }
                            if (it->second.hasHead) {
                                es.headPos = loc + it->second.headLocalOffset;
                            } else {
                                es.headPos = {es.boxCenter.x, es.boxCenter.y, es.boxCenter.z + es.boxExtent.z * 0.72};
                            }
                        } else {
                            es.boxCenter = loc;
                            es.boxExtent = {38.0, 38.0, 88.0};
                            es.headPos = {loc.x, loc.y, loc.z + 64.0};
                        }
                        es.chestPos = {es.boxCenter.x, es.boxCenter.y, es.boxCenter.z + es.boxExtent.z * 0.25};
                        es.legsPos  = {es.boxCenter.x, es.boxCenter.y, es.boxCenter.z - es.boxExtent.z * 0.45};
                        newEnemies.push_back(std::move(es));
                        continue;
                    }
                }

                // 2) Independent Weapon ESP Spots (Ground Gun Drops / Bundles / Fabricators / Crates)
                if (wantWeapons) {
                    if (C.espWepShowDrops && cn.find("Pickup_Item") != std::string::npos) {
                        bool active = ue5::SafeRead<uint8_t>(a + dz::kPickupActiveOff) != 0;
                        bool pooled = ue5::SafeRead<uint8_t>(a + dz::kPickupPooledOff) != 0;
                        bool picked = ue5::SafeRead<uint8_t>(a + dz::kPickupPickedUpOff) != 0;
                        if (!active || pooled || picked) continue;
                        uintptr_t itAddr = a + dz::kPickupItemStructOff;
                        std::string eqSlot = ue5::GetFName(ue5::SafeRead<int32_t>(itAddr + dz::kInvItemEquipSlotOff));
                        if (eqSlot != "EquipSlot.WeaponSlot.1" && eqSlot != "EquipSlot.WeaponSlot.2" && eqSlot != "EquipSlot.QuickMelee") continue;
                        std::string anm = ue5::GetFName(ue5::SafeRead<int32_t>(itAddr + dz::kInvItemAssetIdOff + 8));
                        auto tags = ue5::ReadTagContainer(itAddr + dz::kInvItemGameplayTagsOff);
                        int gcat = ClassifyGunSubCat(anm, tags);
                        int rar = ue5::SafeRead<uint8_t>(itAddr + dz::kInvItemRarityOff);
                        int lv  = ue5::SafeRead<int32_t>(itAddr + dz::kInvItemUpgradeLvOff);
                        if (rar < C.espWepMinRarity || gcat < 0 || gcat >= GCAT_COUNT || !C.espWepCat[gcat]) continue;
                        ue5::Vec3 pos{};
                        if (!ue5::GetActorLocation(a, pos)) continue;
                        WeaponSpotSnap ws2{};
                        ws2.actor = a; ws2.kind = WSK_DROP; ws2.gunCat = gcat; ws2.rarity = std::max(1, rar); ws2.level = std::max(1, lv);
                        ws2.pos = pos; ws2.distM = (float)((pos - ws.playerLoc).Length() * 0.01);
                        ws2.label = PrettyAssetName(anm);
                        wchar_t dbuf[96];
                        swprintf(dbuf, 96, L"[%ls] Lv.%d %ls", GunCatLabel(gcat), ws2.level, RarityName(ws2.rarity));
                        ws2.detail = dbuf;
                        newWeapons.push_back(std::move(ws2));
                    } else if (C.espWepShowBundle && cn.find("Pickup_Bundle_Equipment") != std::string::npos) {
                        bool active = ue5::SafeRead<uint8_t>(a + dz::kPickupActiveOff) != 0;
                        bool picked = ue5::SafeRead<uint8_t>(a + dz::kPickupPickedUpOff) != 0;
                        if (!active || picked) continue;
                        ue5::Vec3 pos{};
                        if (!ue5::GetActorLocation(a, pos)) continue;
                        WeaponSpotSnap ws2{};
                        ws2.actor = a; ws2.kind = WSK_BUNDLE; ws2.gunCat = GCAT_AR; ws2.rarity = 4; ws2.level = 1;
                        ws2.pos = pos; ws2.distM = (float)((pos - ws.playerLoc).Length() * 0.01);
                        ws2.label = T(L"武器奖励球", L"武器獎勵球", L"Weapon Bundle");
                        ws2.detail = T(L"自选武器", L"自選武器", L"Pick Weapon");
                        newWeapons.push_back(std::move(ws2));
                    } else if (C.espWepShowFab && cn == "BP_Fabricator_C") {
                        ue5::Vec3 pos{};
                        if (!ue5::GetActorLocation(a, pos) || (pos.x == 0 && pos.y == 0 && pos.z == 0)) continue;
                        WeaponSpotSnap ws2{};
                        ws2.actor = a; ws2.kind = WSK_FABRICATOR; ws2.gunCat = GCAT_AR; ws2.rarity = 5; ws2.level = 0;
                        ws2.pos = pos; ws2.distM = (float)((pos - ws.playerLoc).Length() * 0.01);
                        ws2.label = T(L"武器制造台", L"武器製造台", L"Fabricator");
                        ws2.detail = T(L"购买/升级枪械", L"購買/升級槍械", L"Buy / Upgrade");
                        newWeapons.push_back(std::move(ws2));
                    } else if (C.espWepShowCrate && cn.find("LootCrate") != std::string::npos) {
                        uint8_t st = ue5::SafeRead<uint8_t>(a + 0x0319); // ECrateState
                        if (st >= 2) continue; // Already opened
                        ue5::Vec3 pos{};
                        if (!ue5::GetActorLocation(a, pos)) continue;
                        WeaponSpotSnap ws2{};
                        ws2.actor = a; ws2.kind = WSK_CRATE; ws2.gunCat = GCAT_AR; ws2.rarity = 3; ws2.level = 0;
                        ws2.pos = pos; ws2.distM = (float)((pos - ws.playerLoc).Length() * 0.01);
                        ws2.label = T(L"武器补给箱", L"武器補給箱", L"Loot Crate");
                        ws2.detail = T(L"未开启", L"未開啟", L"Unopened");
                        newWeapons.push_back(std::move(ws2));
                    }
                }
            }
        }
    }

    // Co-op PlayerArray scan (filter out enemy AI Bots which also hold OakPlayerState!)
    std::vector<CoopPlayerSnap> newCoop;
    if (scanStatic && ws.gs && ue5::IsLiveUObject(ws.gs)) {
        uintptr_t paData = ue5::SafeRead<uintptr_t>(ws.gs + dz::kGSPlayerArray);
        int32_t   paCnt  = ue5::SafeRead<int32_t>(ws.gs + dz::kGSPlayerArray + 8);
        if (paData && paCnt > 0 && paCnt <= 128) {
            for (int i = 0; i < paCnt; ++i) {
                uintptr_t ps = ue5::SafeRead<uintptr_t>(paData + (uintptr_t)i * 8);
                if (!ps || !ue5::IsLiveUObject(ps)) continue;
                bool isLocal = (ps == ws.localPS);
                uint8_t psFlags = ue5::SafeRead<uint8_t>(ps + dz::kPSFlags);
                if (!isLocal && ((psFlags & 0x08) != 0 || (psFlags & 0x20) != 0)) continue; // bIsABot or bIsInactive
                // Verified live: APlayerState::PawnPrivate is at +0x0328
                uintptr_t pp = ue5::SafeRead<uintptr_t>(ps + dz::kPSPawnPrivate);
                if (isLocal && ws.localPawn) pp = ws.localPawn;
                if (!isLocal && pp && ue5::IsLiveUObject(pp)) {
                    // Double-guard: skip any BP_CharBot_* or OakCharacter with r_BotConfigData != null
                    if (ue5::SafeRead<uintptr_t>(pp + dz::kOakCharBotConfigData) != 0) continue;
                    std::string pcn = ue5::GetClassName(pp);
                    if (pcn.find("CharBot") != std::string::npos) continue;
                }
                CoopPlayerSnap cp{};
                cp.ps = ps;
                cp.isLocal = isLocal;
                cp.isHost  = (ue5::SafeRead<uint8_t>(ps + dz::kPSIsHost) != 0) || (cp.isLocal && ws.isHost);
                cp.isDead  = ue5::SafeRead<uint8_t>(ps + dz::kPSIsDead) != 0;
                cp.name    = ue5::ReadFStringW(ps + dz::kPSPlayerName);
                if (cp.name.empty()) {
                    wchar_t nb[32]; swprintf(nb, 32, L"Player %d", (int)newCoop.size() + 1);
                    cp.name = nb;
                }
                if (pp && ue5::IsLiveUObject(pp)) {
                    cp.pawn = pp;
                    ue5::GetActorLocation(pp, cp.loc);
                    uintptr_t attr = ue5::SafeRead<uintptr_t>(pp + dz::kOakCharAttributes);
                    if (ue5::CanRead(attr + dz::kAttrShieldMax + 0x10, 4)) {
                        cp.hp = ue5::SafeRead<float>(attr + dz::kAttrHealth + dz::kAttrCurOff);
                        cp.maxHp = ue5::SafeRead<float>(attr + dz::kAttrHealthMax + dz::kAttrCurOff);
                        cp.shield = ue5::SafeRead<float>(attr + dz::kAttrShield + dz::kAttrCurOff);
                        cp.maxShield = ue5::SafeRead<float>(attr + dz::kAttrShieldMax + dz::kAttrCurOff);
                    }
                }
                newCoop.push_back(std::move(cp));
            }
        }
    }

    ws.enemiesLive = (int)newEnemies.size();
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        g_worldSnap = ws;
        if (wantEnemies) g_enemySnap = std::move(newEnemies);
        else g_enemySnap.clear();
        if (wantWeapons) g_weaponSpotSnap = std::move(newWeapons);
        else if (!C.espWeapon) g_weaponSpotSnap.clear();
        if (scanStatic) g_coopSnap = std::move(newCoop);
    }
}

} // namespace dz_mod
