#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objbase.h>
#include <deque>
#include <mutex>
#include <vector>
#include <string>
#include <unordered_map>
#include <cmath>
#include <algorithm>
#include "scanner.h"

namespace dz_mod {

// ---- Binary-Exact UE5 / Oak Inventory Structs ----
#pragma pack(push, 1)
struct FPlayerAttrData {
    uint8_t type = 0;
    uint8_t pad[3]{};
    float   value = 0.f;
};
static_assert(sizeof(FPlayerAttrData) == 0x08, "FPlayerAttrData must be 8 bytes");

struct FOakItemModifier {
    uint8_t              bApplyToSource = 0;
    uint8_t              bUseRarityChances = 0;
    uint8_t              pad0[2]{};
    float                appChance = 0.5f;
    uint8_t              bUseCondition = 0;
    uint8_t              pad1[3]{};
    ue5::FGameplayTag    condType{};
    float                condBonusChance = 0.f;
    int32_t              reqStackAmt = 0;
    uint8_t              pad2[4]{};
    ue5::TArray<uint8_t> effectMagOverrides{}; // +0x20 (16B)
    uint32_t             weakIdx = 0;          // +0x30
    uint32_t             weakSer = 0;          // +0x34
    ue5::FName           assetPkg{};           // +0x38
    ue5::FName           assetName{};          // +0x40
    ue5::FString         subPath{};            // +0x48 (16B)
    ue5::FGameplayTag    modType{};            // +0x58 (8B)
};
static_assert(sizeof(FOakItemModifier) == 0x60, "FOakItemModifier must be 0x60 bytes");

struct FInventoryItemRaw {
    uint8_t bytes[dz::kInvItemSize]{};
};
static_assert(sizeof(FInventoryItemRaw) == 0x130, "FInventoryItemRaw must be 0x130 bytes");
#pragma pack(pop)

// ---- Custom Weapon / Armor Craft Request ----
struct CraftItemSpec {
    std::string equipSlot;
    std::string assetName;
    ue5::FPrimaryAssetId primaryId{};
    int   rarity = 5;            // 1..6 (Common..Mythical)
    int   upgradeLevel = 10;     // Star / Upgrade Level
    int   sanctityLevel = 0;     // Sanctity Level
    float armorVal = 0.f;        // Custom Armor value (for Armor 4-piece)
    float powerVal = 2.0f;       // Offensive power
    float affixChance = 1.0f;    // Trigger chance (0.0..1.0)
    bool  equipAllArmor = false; // If true, craft & equip all 4 armor slots
    bool  swapNow = true;
    std::vector<int> affixIndices;                 // Indices into g_catAffixes
    std::vector<FPlayerAttrData> customAttrs;      // Custom EPlayerAttributeType values
};

// ---- Main-Thread Safe Job Queue ----
enum MtJobType : int {
    JOB_NONE = 0,
    JOB_REFILL_AMMO,
    JOB_REFILL_SHIELD,
    JOB_REVIVE_HEAL,
    JOB_GRANT_AUGMENT,       // Reward 1 (Augment) & Reward 3 (V2 Perk)
    JOB_GRANT_ITEM,          // Reward 2 (Item) & Reward 4 (SuperItem/Echo)
    JOB_GRANT_ALL_CATEGORY,  // Safe paced batch grant
    JOB_SPAWN_BUNDLE,        // arg0: 0=Augment/Perk, 1=Item, 2=SuperItem, 3=Equipment
    JOB_CRAFT_EQUIP,         // Custom Weapon / Armor / Ability
    JOB_UPGRADE_EQUIPPED,    // Upgrade current slot in-place
    JOB_ADD_CURRENCY,        // strArg=currency asset name, arg0=amount
    JOB_VACUUM_PICKUPS,
    JOB_KILL_ALL_ENEMIES,
    JOB_ADVANCE_WAVE,
    JOB_END_ENCOUNTER,
    JOB_SPAWN_BOT,           // strArg=bot rawName, arg0=count
    JOB_COOP_TP_ALL,
    JOB_COOP_REVIVE_ALL,
    JOB_COOP_FREEZE_ALL,
    JOB_COOP_UNFREEZE_ALL,
    JOB_COOP_KILL_ALL,
    JOB_COOP_TP_ONE_TO_ME,
    JOB_COOP_TP_ME_TO_ONE,
    JOB_COOP_HEAL_ONE,
    JOB_COOP_FREEZE_ONE,
    JOB_COOP_UNFREEZE_ONE,
    JOB_COOP_KILL_ONE,
};

// Verified exact UE5 K2_SetActorLocation reflection layout (PropSize=0x128)
struct alignas(8) SetActorLocParams {
    ue5::Vec3 loc;           // +0x00 (0x18)
    uint8_t   bSweep;        // +0x18
    uint8_t   pad0[7];       // +0x19..0x1F
    uint8_t   hit[0x100];    // +0x20 (0x100)
    uint8_t   bTp;           // +0x120
    uint8_t   ret;           // +0x121
    uint8_t   pad1[6];       // +0x122..0x127
};
static_assert(sizeof(SetActorLocParams) == 0x128, "SetActorLocParams must be 0x128 bytes");

// Verified exact BotSpawnRequest (size=0xD0) for RequestBotSpawn @ RVA 0x5E8D820
struct alignas(16) BotSpawnRequestRaw {
    uint32_t  reqWeakIdx = 0;      // +0x00
    uint32_t  reqWeakSer = 0;      // +0x04
    uint8_t   pad0[8]{};           // +0x08..0x0F (FTransform 16-byte aligned!)
    ue5::Quat rot{0, 0, 0, 1};     // +0x10 (0x20)
    ue5::Vec3 loc{0, 0, 0};        // +0x30 (0x18)
    uint8_t   pad1[8]{};           // +0x48..0x4F
    ue5::Vec3 scale{1, 1, 1};      // +0x50 (0x18)
    uint8_t   pad2[8]{};           // +0x68..0x6F
    uintptr_t botData = 0;         // +0x70 OakBotData*
    ue5::FName teamDef{};          // +0x78
    int32_t   teamId = 2;          // +0x80 (Enemy team)
    uint8_t   delegateBuf[16]{};   // +0x84..0x93
    uint8_t   spawnRules = 3;      // +0x94 AlwaysSpawn
    uint8_t   pad3[3]{};           // +0x95..0x97
    uint64_t  optOwner = 0;        // +0x98
    uint64_t  optStateTree = 0;    // +0xA0
    GUID      reqId{};             // +0xA8 (0x10)
    uintptr_t spawningBot = 0;     // +0xB8
    uint8_t   canBeDamaged = 1;    // +0xC0
    uint8_t   pad4[15]{};          // +0xC1..0xCF
};
static_assert(sizeof(BotSpawnRequestRaw) == 0xD0, "BotSpawnRequestRaw must be 0xD0 bytes");

inline bool IsCharacterAliveNative(uintptr_t actor) {
    if (!actor || !ue5::IsLiveUObject(actor) || !ue5::CanRead(actor + 0x688, 8)) return false;
    uintptr_t dmgIface = actor + 0x688; // IOakDamageableInterface subobject (verified via IsAlive 0x620F2B0 & KillAllBots 0x5F18AB9)
    uintptr_t vt = ue5::SafeRead<uintptr_t>(dmgIface);
    if (!ue5::CanRead(vt + 0x20, 8)) return true;
    uintptr_t fn = ue5::SafeRead<uintptr_t>(vt + 0x20);
    if (!fn) return true;
    return ((uint8_t(__fastcall*)(void*))fn)((void*)dmgIface) != 0;
}

inline void KillCharacterNative(uintptr_t actor, uintptr_t instigator) {
    if (!actor || !ue5::IsLiveUObject(actor)) return;
    ue5::FGameplayTag emptyTag{};
    using SuicideFn = void(__fastcall*)(void*, const ue5::FGameplayTag*, void*);
    ((SuicideFn)(ue5::g_base + dz::kRvaOakCharSuicide))((void*)actor, &emptyTag, (void*)instigator);
}

inline void ResetAllCooldownsSafe(uintptr_t pawn) {
    if (!pawn || !ue5::IsLiveUObject(pawn)) return;
    uintptr_t vt = ue5::SafeRead<uintptr_t>(pawn);
    if (ue5::CanRead(vt + dz::kVOffOakCharResetAllCD, 8)) {
        uintptr_t fnCD = ue5::SafeRead<uintptr_t>(vt + dz::kVOffOakCharResetAllCD);
        if (fnCD) ((void(__fastcall*)(void*))fnCD)((void*)pawn);
    }
}

inline void RefreshAllChargesSafe(uintptr_t pawn) {
    if (!pawn || !ue5::IsLiveUObject(pawn)) return;
    uintptr_t asc = ue5::SafeRead<uintptr_t>(pawn + dz::kOakCharASC);
    if (asc && ue5::IsLiveUObject(asc)) {
        ((void(__fastcall*)(void*))(ue5::g_base + dz::kRvaASCRefreshAllCharges))((void*)asc);
    }
}

inline void TeleportActorNative(uintptr_t actor, const ue5::Vec3& loc) {
    if (!actor || !ue5::IsLiveUObject(actor)) return;
    if (!std::isfinite(loc.x) || !std::isfinite(loc.y) || !std::isfinite(loc.z)) return;
    uintptr_t fnTp = ue5::FindFunctionOnClass(ue5::GetObjClass(actor), "K2_SetActorLocation");
    if (!fnTp) return;
    SetActorLocParams prm{};
    prm.loc = loc;
    prm.bSweep = 0;
    prm.bTp = 1;
    ue5::CallProcessEvent(actor, fnTp, &prm);
}

struct MtJob {
    MtJobType     type = JOB_NONE;
    int           arg0 = 0;
    int           arg1 = 0;
    std::string   strArg;
    ue5::FPrimaryAssetId primaryId{};
    CraftItemSpec craft{};
};

inline std::mutex        g_jobMtx;
inline std::deque<MtJob> g_jobQueue;
inline std::deque<ue5::FPrimaryAssetId> g_pacedAugQueue;
inline std::deque<ue5::FPrimaryAssetId> g_pacedItemQueue;

inline std::atomic<bool> g_wantUnloadRestore{false};
inline std::atomic<bool> g_unloadRestoreDone{false};

inline ue5::InlineHook   g_pcTickHook{};
inline ue5::InlineHook   g_gataTraceHook{};
inline ue5::InlineHook   g_dmgExecHook{};

inline void QueueJob(MtJob job) {
    std::lock_guard<std::mutex> lk(g_jobMtx);
    g_jobQueue.push_back(std::move(job));
}
inline void QueueSimpleJob(MtJobType t, int a0 = 0, int a1 = 0, const std::string& s = "") {
    MtJob j{}; j.type = t; j.arg0 = a0; j.arg1 = a1; j.strArg = s;
    QueueJob(std::move(j));
}

// ---- Attribute Baseline Tracker (100% Reversible on Toggle-Off / Unload) ----
struct AttrSlotState {
    float origBase = 0.f;
    float origCur  = 0.f;
    bool  captured = false;
    bool  modified = false;
};

inline uintptr_t g_trackedAttrSet = 0;
inline std::unordered_map<uint32_t, AttrSlotState> g_attrBaselines;

inline void ResetAttrTracking(uintptr_t newAttrSet) {
    if (g_trackedAttrSet != newAttrSet) {
        g_attrBaselines.clear();
        g_trackedAttrSet = newAttrSet;
    }
}

inline void ApplyAttrOverride(uintptr_t attrSet, uint32_t off, bool active, float targetVal, bool multiplyBaseline = false) {
    if (!attrSet || !ue5::CanRead(attrSet + off, 16)) return;
    auto& st = g_attrBaselines[off];
    if (!st.captured) {
        st.origBase = ue5::SafeRead<float>(attrSet + off + dz::kAttrBaseOff);
        st.origCur  = ue5::SafeRead<float>(attrSet + off + dz::kAttrCurOff);
        if (!std::isfinite(st.origBase)) st.origBase = 1.f;
        if (!std::isfinite(st.origCur))  st.origCur  = st.origBase;
        st.captured = true;
    }
    if (active) {
        float nv = multiplyBaseline ? ((st.origBase > 0.001f ? st.origBase : 1.f) * targetVal) : targetVal;
        ue5::SafeWrite<float>(attrSet + off + dz::kAttrBaseOff, nv);
        ue5::SafeWrite<float>(attrSet + off + dz::kAttrCurOff, nv);
        st.modified = true;
    } else if (st.modified) {
        ue5::SafeWrite<float>(attrSet + off + dz::kAttrBaseOff, st.origBase);
        ue5::SafeWrite<float>(attrSet + off + dz::kAttrCurOff, st.origCur);
        st.modified = false;
    }
}

inline void RestoreAllTrackedAttrs(uintptr_t attrSet) {
    if (!attrSet || attrSet != g_trackedAttrSet) { g_attrBaselines.clear(); return; }
    for (auto& kv : g_attrBaselines) {
        if (kv.second.captured && kv.second.modified && ue5::CanRead(attrSet + kv.first, 16)) {
            ue5::SafeWrite<float>(attrSet + kv.first + dz::kAttrBaseOff, kv.second.origBase);
            ue5::SafeWrite<float>(attrSet + kv.first + dz::kAttrCurOff, kv.second.origCur);
            kv.second.modified = false;
        }
    }
}

// ---- Native Equipment Crafting & Equipping (Weapons + Armor 4-Piece + Abilities) ----
inline bool EquipCustomItemGT(uintptr_t invMgr, uintptr_t pawn, const CraftItemSpec& spec) {
    if (!invMgr || !ue5::IsLiveUObject(invMgr)) return false;
    if (spec.equipSlot.empty() || spec.assetName.empty()) return false;

    ue5::FName slotFn = ue5::FindFNameByText(spec.equipSlot.c_str());
    if (slotFn.compIdx <= 0) return false;
    ue5::FGameplayTag slotTag{ slotFn };

    // Resolve PrimaryAssetId (from spec or FName lookup)
    ue5::FPrimaryAssetId pid = spec.primaryId;
    if (pid.assetName.compIdx <= 0) {
        pid.assetType = ue5::FindFNameByText("OakItemAsset");
        pid.assetName = ue5::FindFNameByText(spec.assetName.c_str());
    }
    if (pid.assetName.compIdx <= 0) return false;

    // Build stack-backed GameplayTags, Modifiers, and PlayerAttributeData
    std::vector<ue5::FGameplayTag> itemTags;
    std::vector<FOakItemModifier>  mods;
    std::vector<FPlayerAttrData>   pAttrs = spec.customAttrs;

    // Copy base tags from the catalog asset if available
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        for (const auto& ae : g_catEquip) {
            if (ae.rawName == spec.assetName && ae.uobj && ue5::IsLiveUObject(ae.uobj)) {
                auto baseTags = ue5::ReadTagContainer(ae.uobj + dz::kDataAssetTagsOff);
                for (const auto& ts : baseTags) {
                    ue5::FName fn = ue5::FindFNameByText(ts.c_str());
                    if (fn.compIdx > 0) itemTags.push_back({fn});
                }
                break;
            }
        }
        ue5::FName affixTypeTag = ue5::FindFNameByText("ItemType.Modifier.Affix");
        ue5::FName wmodTypeTag  = ue5::FindFNameByText("ItemType.Modifier.WeaponMod");
        for (int aidx : spec.affixIndices) {
            if (aidx < 0 || aidx >= (int)g_catAffixes.size()) continue;
            const auto& af = g_catAffixes[aidx];
            FOakItemModifier m{};
            m.bApplyToSource = 0;
            m.appChance = std::max(0.f, std::min(1.f, spec.affixChance));
            m.assetPkg  = ue5::FindFNameByText(af.pkgPath.c_str());
            m.assetName = ue5::FindFNameByText(af.rawName.c_str());
            bool isWmod = (af.rawName.rfind("WeaponMod_", 0) == 0);
            m.modType   = { (isWmod && wmodTypeTag.compIdx > 0) ? wmodTypeTag : affixTypeTag };
            if (m.assetName.compIdx > 0) {
                mods.push_back(m);
                if (af.uobj && ue5::IsLiveUObject(af.uobj)) {
                    auto atags = ue5::ReadTagContainer(af.uobj + dz::kDataAssetTagsOff);
                    for (const auto& ts : atags) {
                        ue5::FName fn = ue5::FindFNameByText(ts.c_str());
                        if (fn.compIdx > 0) itemTags.push_back({fn});
                    }
                }
            }
        }
    }
    itemTags.push_back(slotTag);

    // Construct FInventoryItemRaw (0x130 bytes)
    FInventoryItemRaw raw{};
    GUID g{}; CoCreateGuid(&g);
    std::memcpy(raw.bytes + 0x00, &g, 16);
    std::memcpy(raw.bytes + dz::kInvItemAssetIdOff, &pid, 16);
    *(int32_t*)(raw.bytes + dz::kInvItemQuantityOff) = 1;
    *(int32_t*)(raw.bytes + dz::kInvItemUpgradeLvOff) = std::max(1, spec.upgradeLevel);
    *(int32_t*)(raw.bytes + 0x3C) = 3; // AffixRerollsRemaining
    *(int32_t*)(raw.bytes + 0x40) = 3; // RarityUpgradesRemaining
    *(float*)(raw.bytes + dz::kInvItemArmorOff) = spec.armorVal;
    *(float*)(raw.bytes + dz::kInvItemPowerOff) = spec.powerVal;
    *(uint8_t*)(raw.bytes + dz::kInvItemRarityOff) = (uint8_t)std::max(1, std::min(6, spec.rarity));
    std::memcpy(raw.bytes + dz::kInvItemEquipSlotOff, &slotTag, 8);
    *(int32_t*)(raw.bytes + dz::kInvItemSanctityLvOff) = std::max(0, spec.sanctityLevel);

    // Attach temporary stack views for TArrays (EquipItemAt takes const FInventoryItem& and deep-copies internally)
    if (!itemTags.empty()) {
        auto* tc = (ue5::FGameplayTagContainer*)(raw.bytes + dz::kInvItemGameplayTagsOff);
        tc->tags.data = itemTags.data();
        tc->tags.count = (int32_t)itemTags.size();
        tc->tags.max   = (int32_t)itemTags.size();
    }
    if (!mods.empty()) {
        auto* ma = (ue5::TArray<FOakItemModifier>*)(raw.bytes + dz::kInvItemModifiersOff);
        ma->data  = mods.data();
        ma->count = (int32_t)mods.size();
        ma->max   = (int32_t)mods.size();
    }
    if (!pAttrs.empty()) {
        auto* pa = (ue5::TArray<FPlayerAttrData>*)(raw.bytes + dz::kInvItemPlayerAttrDataOff);
        pa->data  = pAttrs.data();
        pa->count = (int32_t)pAttrs.size();
        pa->max   = (int32_t)pAttrs.size();
    }

    uintptr_t vt = ue5::SafeRead<uintptr_t>(invMgr);
    if (!ue5::CanRead(vt + dz::kVOffInvMgrEquipAt, 8)) return false;
    uintptr_t fnAddr = ue5::SafeRead<uintptr_t>(vt + dz::kVOffInvMgrEquipAt);
    if (!fnAddr) return false;
    using EquipFn = void(__fastcall*)(void* invMgr, const ue5::FGameplayTag* slot, const FInventoryItemRaw* item);
    ((EquipFn)fnAddr)((void*)invMgr, &slotTag, &raw);

    if (spec.swapNow && pawn && ue5::IsLiveUObject(pawn) &&
        (spec.equipSlot == "EquipSlot.WeaponSlot.1" || spec.equipSlot == "EquipSlot.WeaponSlot.2")) {
        using SwapFn = void(__fastcall*)(void* pawn, ue5::FGameplayTag slot);
        ((SwapFn)(ue5::g_base + dz::kRvaOakCharSwapToSlot))((void*)pawn, slotTag);
    }
    return true;
}

// ---- Reward Grant Helpers (Game Thread Only) ----
inline void GrantAugmentOrPerkGT(uintptr_t ps, const ue5::FPrimaryAssetId& pid) {
    if (!ps || !ue5::IsLiveUObject(ps) || pid.assetName.compIdx <= 0) return;
    uintptr_t vt = ue5::SafeRead<uintptr_t>(ps);
    if (!ue5::CanRead(vt + dz::kVOffPSGiveAugment, 8)) return;
    uintptr_t fn = ue5::SafeRead<uintptr_t>(vt + dz::kVOffPSGiveAugment);
    if (!fn) return;
    using GiveFn = void(__fastcall*)(void* ps, const ue5::FPrimaryAssetId* pid);
    ((GiveFn)fn)((void*)ps, &pid);
}

inline void GrantItemOrEchoGT(uintptr_t ps, const ue5::FPrimaryAssetId& pid) {
    if (!ps || !ue5::IsLiveUObject(ps) || pid.assetName.compIdx <= 0) return;
    uintptr_t vt = ue5::SafeRead<uintptr_t>(ps);
    if (!ue5::CanRead(vt + dz::kVOffPSGivePerkItem, 8)) return;
    uintptr_t fn = ue5::SafeRead<uintptr_t>(vt + dz::kVOffPSGivePerkItem);
    if (!fn) return;
    using GiveFn = void(__fastcall*)(void* ps, const ue5::FPrimaryAssetId* pid);
    ((GiveFn)fn)((void*)ps, &pid);
}

// ---- Process Queued Main-Thread Jobs ----
inline void ProcessMtJobs(uintptr_t pc, uintptr_t pawn, uintptr_t ps, uintptr_t im, uintptr_t gm, uintptr_t /*gs*/) {
    // Paced batch grants (max 2 per frame to prevent hitching/GAS spam)
    for (int k = 0; k < 2 && !g_pacedAugQueue.empty(); ++k) {
        auto id = g_pacedAugQueue.front(); g_pacedAugQueue.pop_front();
        GrantAugmentOrPerkGT(ps, id);
    }
    for (int k = 0; k < 2 && !g_pacedItemQueue.empty(); ++k) {
        auto id = g_pacedItemQueue.front(); g_pacedItemQueue.pop_front();
        GrantItemOrEchoGT(ps, id);
    }

    std::deque<MtJob> local;
    {
        std::lock_guard<std::mutex> lk(g_jobMtx);
        local.swap(g_jobQueue);
    }
    for (auto& j : local) {
        switch (j.type) {
            case JOB_REFILL_AMMO: {
                if (pawn && ue5::IsLiveUObject(pawn)) {
                    uintptr_t ad = ue5::SafeRead<uintptr_t>(pawn + dz::kOakCharAmmoData);
                    int32_t   ac = ue5::SafeRead<int32_t>(pawn + dz::kOakCharAmmoData + 8);
                    if (ad && ac > 0 && ac < 16 && ue5::CanRead(ad, (size_t)ac * 0x24)) {
                        for (int i = 0; i < ac; ++i) {
                            uintptr_t s = ad + (uintptr_t)i * 0x24;
                            float cmax = ue5::SafeRead<float>(s + 0x10);
                            if (cmax < 1.f) cmax = ue5::SafeRead<float>(s + 0x14);
                            if (cmax >= 1.f) ue5::SafeWrite<float>(s + 0x08, cmax);
                        }
                    }
                }
                break;
            }
            case JOB_REFILL_SHIELD: {
                if (pawn && ue5::IsLiveUObject(pawn)) {
                    uintptr_t attr = ue5::SafeRead<uintptr_t>(pawn + dz::kOakCharAttributes);
                    if (attr && ue5::CanRead(attr + dz::kAttrShieldMax + 16, 4)) {
                        float maxSh = ue5::SafeRead<float>(attr + dz::kAttrShieldMax + dz::kAttrCurOff);
                        if (maxSh < 1.f) maxSh = C.customShieldOn ? C.customMaxShield : 100.f;
                        ue5::SafeWrite<float>(attr + dz::kAttrShield + dz::kAttrBaseOff, maxSh);
                        ue5::SafeWrite<float>(attr + dz::kAttrShield + dz::kAttrCurOff,  maxSh);
                    }
                }
                break;
            }
            case JOB_REVIVE_HEAL: {
                if (gm && ue5::IsLiveUObject(gm)) {
                    uintptr_t fnRev = ue5::FindFunctionOnClass(ue5::GetObjClass(gm), "ReviveDeadTeamMembers");
                    if (fnRev) ue5::CallProcessEvent(gm, fnRev, nullptr);
                }
                if (pawn && ue5::IsLiveUObject(pawn)) {
                    uintptr_t attr = ue5::SafeRead<uintptr_t>(pawn + dz::kOakCharAttributes);
                    if (attr && ue5::CanRead(attr + dz::kAttrShieldMax + 16, 4)) {
                        float maxHp = ue5::SafeRead<float>(attr + dz::kAttrHealthMax + dz::kAttrCurOff);
                        float maxSh = ue5::SafeRead<float>(attr + dz::kAttrShieldMax + dz::kAttrCurOff);
                        if (maxHp > 1.f) {
                            ue5::SafeWrite<float>(attr + dz::kAttrHealth + dz::kAttrBaseOff, maxHp);
                            ue5::SafeWrite<float>(attr + dz::kAttrHealth + dz::kAttrCurOff,  maxHp);
                        }
                        if (maxSh > 0.f) {
                            ue5::SafeWrite<float>(attr + dz::kAttrShield + dz::kAttrBaseOff, maxSh);
                            ue5::SafeWrite<float>(attr + dz::kAttrShield + dz::kAttrCurOff,  maxSh);
                        }
                    }
                    ResetAllCooldownsSafe(pawn);
                    RefreshAllChargesSafe(pawn);
                }
                break;
            }
            case JOB_GRANT_AUGMENT: {
                // Auto-grant Perk Parent first if this is a Perk Child!
                if (!j.strArg.empty() && j.strArg.find("_Child") != std::string::npos) {
                    size_t p = j.strArg.find("_Child");
                    std::string parName = j.strArg.substr(0, p) + "_Parent";
                    ue5::FPrimaryAssetId parId{};
                    parId.assetType = j.primaryId.assetType;
                    parId.assetName = ue5::FindFNameByText(parName.c_str());
                    if (parId.assetName.compIdx > 0) GrantAugmentOrPerkGT(ps, parId);
                }
                GrantAugmentOrPerkGT(ps, j.primaryId);
                break;
            }
            case JOB_GRANT_ITEM: {
                GrantItemOrEchoGT(ps, j.primaryId);
                break;
            }
            case JOB_GRANT_ALL_CATEGORY: {
                std::lock_guard<std::mutex> lk(g_snapMtx);
                if (j.arg0 == 0) { // All Augments
                    for (const auto& a : g_catAugments) g_pacedAugQueue.push_back(a.primaryId);
                } else if (j.arg0 == 1) { // All Legendary Items
                    for (const auto& a : g_catItems) if (a.rarity >= 5) g_pacedItemQueue.push_back(a.primaryId);
                } else if (j.arg0 == 2) { // All Perk Parents (or specific family)
                    for (const auto& a : g_catPerks) if (j.strArg.empty() || a.groupTag == j.strArg) g_pacedAugQueue.push_back(a.primaryId);
                } else if (j.arg0 == 3) { // All Super Items (Mythical Echoes)
                    for (const auto& a : g_catSuperItems) g_pacedItemQueue.push_back(a.primaryId);
                }
                break;
            }
            case JOB_SPAWN_BUNDLE: {
                // Spawn official Augment/Perk bundle via GameMode->AugmentComponent::SpawnAugmentBundle
                if (gm && ps && pawn && ue5::IsLiveUObject(gm)) {
                    uintptr_t augComp = ue5::SafeRead<uintptr_t>(gm + dz::kGMAugmentComp);
                    if (augComp && ue5::IsLiveUObject(augComp)) {
                        uintptr_t vt = ue5::SafeRead<uintptr_t>(augComp);
                        if (ue5::CanRead(vt + dz::kVOffAugCompSpawnBundle, 8)) {
                            uintptr_t fn = ue5::SafeRead<uintptr_t>(vt + dz::kVOffAugCompSpawnBundle);
                            if (fn) {
                                uintptr_t outBundle = 0;
                                using SpawnBdlFn = uint8_t(__fastcall*)(void*, void*, void*, void**);
                                ((SpawnBdlFn)fn)((void*)augComp, (void*)ps, (void*)pawn, (void**)&outBundle);
                            }
                        }
                    }
                }
                break;
            }
            case JOB_CRAFT_EQUIP: {
                if (j.craft.equipAllArmor) {
                    static const char* kArmorSlots[4]  = { "EquipSlot.Armor.Helmet", "EquipSlot.Armor.Chest", "EquipSlot.Armor.Hands", "EquipSlot.Armor.Feet" };
                    static const char* kArmorAssets[4] = { "Item_Armor_Helmet", "Item_Armor_Chest", "Item_Armor_Gloves", "Item_Armor_Boots" };
                    for (int s = 0; s < 4; ++s) {
                        CraftItemSpec sub = j.craft;
                        sub.equipSlot = kArmorSlots[s];
                        sub.assetName = kArmorAssets[s];
                        sub.primaryId = {};
                        sub.swapNow = false;
                        EquipCustomItemGT(im, pawn, sub);
                    }
                } else {
                    EquipCustomItemGT(im, pawn, j.craft);
                }
                break;
            }
            case JOB_UPGRADE_EQUIPPED: {
                if (im && ue5::IsLiveUObject(im)) {
                    uintptr_t sp = ue5::SafeRead<uintptr_t>(im + dz::kInvMgrEquippedSlots);
                    int32_t   sc = ue5::SafeRead<int32_t>(im + dz::kInvMgrEquippedSlots + 8);
                    for (int i = 0; i < sc && i < 64; ++i) {
                        uintptr_t it = sp + (uintptr_t)i * dz::kInvSlotStride + dz::kInvSlotItemOff;
                        std::string sl = ue5::GetFName(ue5::SafeRead<int32_t>(it + dz::kInvItemEquipSlotOff));
                        if (sl == j.craft.equipSlot) {
                            std::string anm = ue5::GetFName(ue5::SafeRead<int32_t>(it + dz::kInvItemAssetIdOff + 8));
                            if (anm != "None" && !anm.empty()) {
                                j.craft.assetName = anm;
                                j.craft.primaryId = ue5::SafeRead<ue5::FPrimaryAssetId>(it + dz::kInvItemAssetIdOff);
                                EquipCustomItemGT(im, pawn, j.craft);
                            }
                            break;
                        }
                    }
                }
                break;
            }
            case JOB_ADD_CURRENCY: {
                if (pc && ue5::IsLiveUObject(pc)) {
                    uintptr_t invComp = ue5::SafeRead<uintptr_t>(pc + dz::kOakPCInventoryComp);
                    if (invComp && ue5::IsLiveUObject(invComp)) {
                        uintptr_t fnAdd = ue5::FindFunctionOnClass(ue5::GetObjClass(invComp), "AddInventoryCount");
                        if (fnAdd) {
                            struct Params { ue5::FPrimaryAssetId id; int32_t count; uint8_t ret; uint8_t pad[3]; } p{};
                            p.id.assetType = ue5::FindFNameByText("OakItemAsset");
                            p.id.assetName = ue5::FindFNameByText(j.strArg.c_str());
                            p.count = j.arg0;
                            if (p.id.assetName.compIdx > 0) ue5::CallProcessEvent(invComp, fnAdd, &p);
                        }
                    }
                }
                break;
            }
            case JOB_VACUUM_PICKUPS: {
                uintptr_t pinfo = ue5::FindObjectByName("BP_PickupInfo_C");
                if (!pinfo) {
                    uintptr_t w = ue5::GetGWorld();
                    uintptr_t pl = w ? ue5::SafeRead<uintptr_t>(w + dz::kWorldPersistentLevel) : 0;
                    uintptr_t ad = pl ? ue5::SafeRead<uintptr_t>(pl + dz::kLevelActors) : 0;
                    int32_t ac = pl ? ue5::SafeRead<int32_t>(pl + dz::kLevelActors + 8) : 0;
                    for (int i = 0; i < ac && i < 16384; ++i) {
                        uintptr_t a = ue5::SafeRead<uintptr_t>(ad + (uintptr_t)i * 8);
                        if (a && ue5::GetClassName(a).find("PickupInfo") != std::string::npos) { pinfo = a; break; }
                    }
                }
                if (pinfo && pc && ue5::IsLiveUObject(pinfo)) {
                    uintptr_t fn = ue5::FindFunctionOnClass(ue5::GetObjClass(pinfo), "PickupAllPickups");
                    if (fn) {
                        struct { uintptr_t ctrl; } p{ pc };
                        ue5::CallProcessEvent(pinfo, fn, &p);
                    }
                }
                break;
            }
            case JOB_KILL_ALL_ENEMIES: {
                std::vector<uintptr_t> targets;
                {
                    std::lock_guard<std::mutex> lk(g_snapMtx);
                    for (const auto& e : g_enemySnap) targets.push_back(e.actor);
                }
                for (uintptr_t a : targets) {
                    if (!ue5::IsLiveUObject(a)) continue;
                    KillCharacterNative(a, pawn);
                }
                break;
            }
            case JOB_SPAWN_BOT: {
                uintptr_t botUobj = 0;
                {
                    std::lock_guard<std::mutex> lk(g_snapMtx);
                    for (const auto& b : g_catBots) {
                        if (b.rawName == j.strArg) { botUobj = b.uobj; break; }
                    }
                }
                ue5::Vec3 baseLoc{};
                ue5::CamView cv{};
                uintptr_t w = ue5::GetGWorld();
                if (w && pawn && botUobj && ue5::IsLiveUObject(botUobj) && ue5::GetActorLocation(pawn, baseLoc)) {
                    ue5::Vec3 fwd{ 1.0, 0.0, 0.0 };
                    if (g_cam.Read(cv) && cv.valid) {
                        fwd = { cv.forward.x, cv.forward.y, 0.0 };
                        if (fwd.Length() > 0.01) fwd = fwd.Normalized();
                    }
                    ue5::Vec3 right{ -fwd.y, fwd.x, 0.0 };
                    int cnt = std::max(1, std::min(10, j.arg0));
                    using SpawnBotFn = uint8_t(__fastcall*)(void* worldCtx, const BotSpawnRequestRaw* req, GUID* outId);
                    auto fnSpawn = (SpawnBotFn)(ue5::g_base + dz::kRvaRequestBotSpawn);
                    for (int k = 0; k < cnt; ++k) {
                        BotSpawnRequestRaw req{};
                        // Populate valid FWeakObjectPtr Requester (required by RequestBotSpawn @ 0x5E8D8F4!)
                        if (!ue5::MakeWeakObjectPtr(pawn, req.reqWeakIdx, req.reqWeakSer)) {
                            if (!ue5::MakeWeakObjectPtr(gm, req.reqWeakIdx, req.reqWeakSer)) {
                                ue5::MakeWeakObjectPtr(w, req.reqWeakIdx, req.reqWeakSer);
                            }
                        }
                        double side = ((k % 5) - 2) * 140.0;
                        double depth = 450.0 + (k / 5) * 180.0;
                        req.loc = { baseLoc.x + fwd.x * depth + right.x * side,
                                    baseLoc.y + fwd.y * depth + right.y * side,
                                    baseLoc.z + 40.0 };
                        req.botData = botUobj;
                        req.teamId = 2;
                        req.spawnRules = 3; // AlwaysSpawn
                        req.canBeDamaged = 1;
                        CoCreateGuid(&req.reqId);
                        GUID outId{};
                        fnSpawn((void*)w, &req, &outId);
                    }
                }
                break;
            }
            case JOB_ADVANCE_WAVE: {
                if (gm && ue5::IsLiveUObject(gm)) {
                    uintptr_t fn = ue5::FindFunctionOnClass(ue5::GetObjClass(gm), "AdvanceWave");
                    if (fn) ue5::CallProcessEvent(gm, fn, nullptr);
                }
                break;
            }
            case JOB_END_ENCOUNTER: {
                if (gm && ue5::IsLiveUObject(gm)) {
                    uintptr_t fn = ue5::FindFunctionOnClass(ue5::GetObjClass(gm), "ForceEndEncounter");
                    if (fn) ue5::CallProcessEvent(gm, fn, nullptr);
                }
                break;
            }
            case JOB_COOP_TP_ALL: {
                if (pawn && ue5::IsLiveUObject(pawn)) {
                    ue5::Vec3 myLoc{};
                    if (ue5::GetActorLocation(pawn, myLoc)) {
                        std::vector<uintptr_t> peers;
                        {
                            std::lock_guard<std::mutex> lk(g_snapMtx);
                            for (const auto& cp : g_coopSnap) if (!cp.isLocal && cp.pawn) peers.push_back(cp.pawn);
                        }
                        int idx = 0;
                        for (uintptr_t p : peers) {
                            if (!ue5::IsLiveUObject(p)) continue;
                            double ang = idx * 1.57;
                            TeleportActorNative(p, { myLoc.x + std::cos(ang) * 180.0, myLoc.y + std::sin(ang) * 180.0, myLoc.z + 20.0 });
                            ++idx;
                        }
                    }
                }
                break;
            }
            case JOB_COOP_TP_ONE_TO_ME: {
                uintptr_t tgt = 0;
                {
                    std::lock_guard<std::mutex> lk(g_snapMtx);
                    if (j.arg0 >= 0 && j.arg0 < (int)g_coopSnap.size()) tgt = g_coopSnap[j.arg0].pawn;
                }
                ue5::Vec3 myLoc{};
                if (pawn && tgt && tgt != pawn && ue5::IsLiveUObject(tgt) && ue5::GetActorLocation(pawn, myLoc)) {
                    TeleportActorNative(tgt, { myLoc.x + 160.0, myLoc.y, myLoc.z + 20.0 });
                }
                break;
            }
            case JOB_COOP_TP_ME_TO_ONE: {
                uintptr_t tgt = 0;
                {
                    std::lock_guard<std::mutex> lk(g_snapMtx);
                    if (j.arg0 >= 0 && j.arg0 < (int)g_coopSnap.size()) tgt = g_coopSnap[j.arg0].pawn;
                }
                ue5::Vec3 tLoc{};
                if (pawn && tgt && tgt != pawn && ue5::IsLiveUObject(tgt) && ue5::GetActorLocation(tgt, tLoc)) {
                    TeleportActorNative(pawn, { tLoc.x + 150.0, tLoc.y, tLoc.z + 20.0 });
                }
                break;
            }
            case JOB_COOP_HEAL_ONE: {
                uintptr_t tgt = 0;
                {
                    std::lock_guard<std::mutex> lk(g_snapMtx);
                    if (j.arg0 >= 0 && j.arg0 < (int)g_coopSnap.size()) tgt = g_coopSnap[j.arg0].pawn;
                }
                if (tgt && ue5::IsLiveUObject(tgt)) {
                    uintptr_t ta = ue5::SafeRead<uintptr_t>(tgt + dz::kOakCharAttributes);
                    if (ta && ue5::CanRead(ta + dz::kAttrShieldMax + 16, 4)) {
                        float mhp = ue5::SafeRead<float>(ta + dz::kAttrHealthMax + dz::kAttrCurOff);
                        float msh = ue5::SafeRead<float>(ta + dz::kAttrShieldMax + dz::kAttrCurOff);
                        if (mhp > 1.f) {
                            ue5::SafeWrite<float>(ta + dz::kAttrHealth + dz::kAttrBaseOff, mhp);
                            ue5::SafeWrite<float>(ta + dz::kAttrHealth + dz::kAttrCurOff,  mhp);
                        }
                        if (msh > 0.f) {
                            ue5::SafeWrite<float>(ta + dz::kAttrShield + dz::kAttrBaseOff, msh);
                            ue5::SafeWrite<float>(ta + dz::kAttrShield + dz::kAttrCurOff,  msh);
                        }
                    }
                }
                break;
            }
            case JOB_COOP_FREEZE_ONE:
            case JOB_COOP_UNFREEZE_ONE: {
                uintptr_t tgt = 0;
                {
                    std::lock_guard<std::mutex> lk(g_snapMtx);
                    if (j.arg0 >= 0 && j.arg0 < (int)g_coopSnap.size()) tgt = g_coopSnap[j.arg0].pawn;
                }
                if (tgt && tgt != pawn && ue5::IsLiveUObject(tgt)) {
                    ue5::SafeWrite<float>(tgt + 0x68, (j.type == JOB_COOP_FREEZE_ONE) ? 0.0001f : 1.0f);
                }
                break;
            }
            case JOB_COOP_KILL_ONE: {
                uintptr_t tgt = 0;
                {
                    std::lock_guard<std::mutex> lk(g_snapMtx);
                    if (j.arg0 >= 0 && j.arg0 < (int)g_coopSnap.size()) tgt = g_coopSnap[j.arg0].pawn;
                }
                if (tgt && tgt != pawn && ue5::IsLiveUObject(tgt)) {
                    KillCharacterNative(tgt, pawn);
                }
                break;
            }
            case JOB_COOP_REVIVE_ALL: {
                if (gm && ue5::IsLiveUObject(gm)) {
                    uintptr_t fnRev = ue5::FindFunctionOnClass(ue5::GetObjClass(gm), "ReviveDeadTeamMembers");
                    if (fnRev) ue5::CallProcessEvent(gm, fnRev, nullptr);
                }
                break;
            }
            case JOB_COOP_FREEZE_ALL:
            case JOB_COOP_UNFREEZE_ALL: {
                float td = (j.type == JOB_COOP_FREEZE_ALL) ? 0.0001f : 1.0f;
                std::lock_guard<std::mutex> lk(g_snapMtx);
                for (const auto& cp : g_coopSnap) {
                    if (!cp.isLocal && cp.pawn && ue5::IsLiveUObject(cp.pawn)) {
                        ue5::SafeWrite<float>(cp.pawn + 0x68, td);
                    }
                }
                break;
            }
            case JOB_COOP_KILL_ALL: {
                std::vector<uintptr_t> peers;
                {
                    std::lock_guard<std::mutex> lk(g_snapMtx);
                    for (const auto& cp : g_coopSnap) if (!cp.isLocal && cp.pawn) peers.push_back(cp.pawn);
                }
                for (uintptr_t p : peers) {
                    if (!ue5::IsLiveUObject(p)) continue;
                    KillCharacterNative(p, pawn);
                }
                break;
            }
            default: break;
        }
    }
}

// ---- Per-Frame Game Thread Gameplay Maintenance ----
inline bool g_prevFly = false;
inline bool g_prevNoclip = false;
inline bool g_prevFreeze = false;
inline bool g_prev3p = false;
inline ULONGLONG g_lastAutoClearMs = 0;
inline ULONGLONG g_lastBoundsRefreshMs = 0;
inline uint32_t  g_aspectCalibTick = 0;

inline void TickGameplayModsGT(uintptr_t pc, float dt) {
    if (!pc || !ue5::IsLiveUObject(pc)) return;
    uintptr_t w    = ue5::GetGWorld();
    uintptr_t gm   = w ? ue5::SafeRead<uintptr_t>(w + dz::kWorldAuthorityGameMode) : 0;
    uintptr_t gs   = w ? ue5::SafeRead<uintptr_t>(w + dz::kWorldGameState) : 0;
    uintptr_t ps   = ue5::SafeRead<uintptr_t>(pc + dz::kControllerPlayerState);
    uintptr_t im   = ue5::SafeRead<uintptr_t>(pc + dz::kOakPCInventoryMgr);
    uintptr_t pawn = ue5::SafeRead<uintptr_t>(pc + dz::kPCAcknowledgedPawn);
    if (!pawn) pawn = ue5::SafeRead<uintptr_t>(pc + 0x0DA8);
    if (pawn && !ue5::IsLiveUObject(pawn)) pawn = 0;
    uintptr_t attr = pawn ? ue5::SafeRead<uintptr_t>(pawn + dz::kOakCharAttributes) : 0;
    if (attr && !ue5::IsLiveUObject(attr)) attr = 0;

    // 0) Safe Unload Restoration Pass
    if (g_wantUnloadRestore.load()) {
        if (attr) RestoreAllTrackedAttrs(attr);
        if (pawn) {
            ue5::SafeWrite<uint8_t>(pawn + dz::kOakCharDoesNotDie, 0);
            if (g_prev3p) ue5::SafeWrite<uint8_t>(pawn + dz::kOakCharIs3pCheatActive, 0);
            if (g_prevFly) {
                uintptr_t mv = ue5::SafeRead<uintptr_t>(pawn + dz::kCharMovement);
                if (mv) ue5::SetMovementModeNative(mv, 1, 0); // MOVE_Walking
            }
            if (g_prevNoclip) ue5::SetActorCollisionNative(pawn, true);
        }
        if (g_prevFreeze) {
            std::lock_guard<std::mutex> lk(g_snapMtx);
            for (const auto& e : g_enemySnap) {
                if (ue5::IsLiveUObject(e.actor)) ue5::SafeWrite<float>(e.actor + 0x68, 1.0f);
            }
        }
        g_unloadRestoreDone.store(true);
        return;
    }

    // 1) Drain Main-Thread Job Queue (works even while paused!)
    ProcessMtJobs(pc, pawn, ps, im, gm, gs);

    // 2) DPI- & Aspect-Invariant 3-Point Projection Auto-Calibration every 60 ticks
    if ((++g_aspectCalibTick % 60) == 10) {
        ue5::CamView cv{};
        if (g_cam.Read(cv) && cv.valid && cv.screenW > 100 && cv.screenH > 100) {
            ue5::Vec3 p0 = cv.loc + cv.forward * 500.0;
            ue5::Vec3 pR = p0 + cv.right * 150.0;
            ue5::Vec3 pU = p0 + cv.up * 100.0;
            ue5::Vec2 n0{}, nR{}, nU{};
            if (ue5::ProjectWorldToScreenNative(pc, p0, n0) &&
                ue5::ProjectWorldToScreenNative(pc, pR, nR) &&
                ue5::ProjectWorldToScreenNative(pc, pU, nU) &&
                std::isfinite(n0.x) && std::isfinite(nR.x) && std::isfinite(nU.y) &&
                n0.x > 100.0 && n0.y > 100.0) {
                double halfW = cv.screenW * 0.5, halfH = cv.screenH * 0.5;
                double baseScale = halfW / (500.0 * cv.tanHalfFov);
                double rawDx = 150.0 * baseScale, rawDy = 100.0 * baseScale;
                double dpiX = halfW / n0.x, dpiY = halfH / n0.y;
                double natDx = (nR.x - n0.x) * dpiX;
                double natDy = (n0.y - nU.y) * dpiY;
                if (std::fabs(rawDx) > 10.0 && std::fabs(rawDy) > 10.0) {
                    double cx = natDx / rawDx;
                    double cy = natDy / rawDy;
                    if (cx > 0.45 && cx < 2.2 && cy > 0.45 && cy < 2.2) {
                        ue5::g_projCorrX.store(cx, std::memory_order_relaxed);
                        ue5::g_projCorrY.store(cy, std::memory_order_relaxed);
                    }
                }
            }
        }
    }

    // 3) Throttled Enemy IsAlive, Real LineOfSightTo Visibility, Head Bones, Tight Bounds & Velocity (every 40ms)
    ULONGLONG now = GetTickCount64();
    if ((C.espEnemy || C.aimEnabled || C.btEnabled) && now - g_lastBoundsRefreshMs >= 40) {
        g_lastBoundsRefreshMs = now;
        std::vector<uintptr_t> acts;
        {
            std::lock_guard<std::mutex> lk(g_snapMtx);
            acts.reserve(g_enemySnap.size());
            for (const auto& e : g_enemySnap) acts.push_back(e.actor);
        }
        // Resolve APlayerController::LineOfSightTo (PropSize=0x28: Other@0, ViewPoint@8, bAlternateChecks@0x20, Ret@0x21)
        uintptr_t fnLos = ue5::FindFunctionOnClass(ue5::GetObjClass(pc), "LineOfSightTo");
        ue5::CamView cvLos{};
        bool hasCamLos = g_cam.Read(cvLos) && cvLos.valid;
        struct alignas(8) LineOfSightParams {
            uintptr_t other;            // +0x00
            ue5::Vec3 viewPoint;        // +0x08 (0x18)
            uint8_t   bAlternateChecks; // +0x20
            uint8_t   retVal;           // +0x21
            uint8_t   pad[6];           // +0x22..0x27
        };
        static_assert(sizeof(LineOfSightParams) == 0x28, "LineOfSightParams must be 0x28 bytes");

        std::lock_guard<std::mutex> glk(g_gtCacheMtx);
        for (uintptr_t a : acts) {
            if (!ue5::IsLiveUObject(a)) continue;
            auto& c = g_enemyGtCache[a];
            c.isAlive = IsCharacterAliveNative(a);
            if (!c.isAlive) continue;
            if (fnLos) {
                LineOfSightParams lp{};
                lp.other = a;
                lp.viewPoint = hasCamLos ? cvLos.loc : ue5::Vec3{0.0, 0.0, 0.0};
                lp.bAlternateChecks = 1;
                lp.retVal = 0;
                ue5::CallProcessEvent(pc, fnLos, &lp);
                c.visible = (lp.retVal != 0);
            } else {
                c.visible = true;
            }
            ue5::Vec3 curLoc{};
            if (!ue5::GetActorLocation(a, curLoc)) continue;
            ue5::Vec3 orig{}, ext{};
            if (ue5::GetActorBoundsNative(a, true, orig, ext, false) && ext.z > 10.0 && ext.z < 350.0) {
                ext.x = std::max(22.0, std::min(110.0, ext.x));
                ext.y = std::max(22.0, std::min(110.0, ext.y));
                ext.z = std::max(40.0, std::min(190.0, ext.z));
                ue5::Vec3 rel = orig - curLoc;
                if (rel.Length() < 160.0) {
                    c.boxLocalOffset = rel;
                    c.boxExtent = ext;
                    c.hasBounds = true;
                }
            }
            // Velocity tracking
            if (c.lastVelMs > 0 && now > c.lastVelMs && (now - c.lastVelMs) < 500) {
                double dsec = (double)(now - c.lastVelMs) * 0.001;
                ue5::Vec3 instV = (curLoc - c.prevPos) * (1.0 / dsec);
                c.vel = c.vel * 0.55 + instV * 0.45;
            }
            c.prevPos = curLoc;
            c.lastVelMs = now;
            // Head/Weakpoint Bone (Strict validation: reject UE5 GetSocketLocation root-origin fallback on Elites!)
            uintptr_t mesh = ue5::SafeRead<uintptr_t>(a + dz::kCharMesh);
            if (mesh && ue5::IsLiveUObject(mesh)) {
                ue5::Vec3 meshOrigin{};
                bool hasMeshOrig = ue5::CanRead(mesh + dz::kSceneCompToWorld + 0x20, 24);
                if (hasMeshOrig) meshOrigin = ue5::SafeRead<ue5::Vec3>(mesh + dz::kSceneCompToWorld + 0x20);
                ue5::Vec3 boxCenter = c.hasBounds ? (curLoc + c.boxLocalOffset) : curLoc;
                ue5::Vec3 boxExt    = c.hasBounds ? c.boxExtent : ue5::Vec3{38.0, 38.0, 88.0};

                auto tryBone = [&](ue5::FName fn, ue5::Vec3& outRel) -> bool {
                    if (fn.compIdx <= 0) return false;
                    ue5::Vec3 hpos{};
                    if (!ue5::GetSocketLocationNative(mesh, fn, hpos)) return false;
                    // Reject UE5 fallback where missing socket returns mesh ComponentToWorld origin (feet!)
                    if (hasMeshOrig && (hpos - meshOrigin).Length() < 2.0) return false;
                    // Reject points below lower body or detached far outside bounding envelope
                    if (hpos.z < boxCenter.z - boxExt.z * 0.25) return false;
                    if ((hpos - boxCenter).Length() > std::max(180.0, boxExt.z * 2.2)) return false;
                    outRel = hpos - curLoc;
                    return true;
                };

                bool foundHead = false;
                ue5::Vec3 hrel{};
                // 1) Try OakCharacter::HeadBoneNames (+0x7F0)
                uintptr_t hbData = ue5::SafeRead<uintptr_t>(a + dz::kOakCharHeadBoneNames);
                int32_t   hbCnt  = ue5::SafeRead<int32_t>(a + dz::kOakCharHeadBoneNames + 8);
                if (hbData && hbCnt > 0 && hbCnt < 16 && ue5::CanRead(hbData, (size_t)hbCnt * 8)) {
                    for (int bi = 0; bi < hbCnt && !foundHead; ++bi) {
                        foundHead = tryBone(ue5::SafeRead<ue5::FName>(hbData + (uintptr_t)bi * 8), hrel);
                    }
                }
                // 2) Try OakCharacter::WeakpointBones (+0x858)
                if (!foundHead) {
                    uintptr_t wbData = ue5::SafeRead<uintptr_t>(a + dz::kOakCharWeakpointBones);
                    int32_t   wbCnt  = ue5::SafeRead<int32_t>(a + dz::kOakCharWeakpointBones + 8);
                    if (wbData && wbCnt > 0 && wbCnt < 16 && ue5::CanRead(wbData, (size_t)wbCnt * 8)) {
                        for (int bi = 0; bi < wbCnt && !foundHead; ++bi) {
                            foundHead = tryBone(ue5::SafeRead<ue5::FName>(wbData + (uintptr_t)bi * 8), hrel);
                        }
                    }
                }
                // 3) Common UE5 skeleton fallbacks
                if (!foundHead) {
                    static ue5::FName s_fallbacks[] = {
                        ue5::FindFNameByText("weak_head"),
                        ue5::FindFNameByText("head"),
                        ue5::FindFNameByText("Head"),
                        ue5::FindFNameByText("head_01"),
                        ue5::FindFNameByText("Bip001-Head"),
                        ue5::FindFNameByText("neck_01"),
                        ue5::FindFNameByText("spine_03")
                    };
                    for (const auto& fb : s_fallbacks) {
                        if (tryBone(fb, hrel)) { foundHead = true; break; }
                    }
                }
                if (foundHead) {
                    c.headLocalOffset = hrel;
                    c.hasHead = true;
                } else {
                    // Clean upper-box head estimate for non-humanoid elites/drones/turrets
                    c.headLocalOffset = (boxCenter - curLoc) + ue5::Vec3{0.0, 0.0, boxExt.z * 0.72};
                    c.hasHead = true;
                }
            }
        }
    }

    if (!pawn || !attr) return;
    ResetAttrTracking(attr);

    // 4) Survival & Custom Shield
    ue5::SafeWrite<uint8_t>(pawn + dz::kOakCharDoesNotDie, C.godMode ? 1 : 0);
    ApplyAttrOverride(attr, dz::kAttrHealthMax, C.customMaxHpOn, C.customMaxHp, false);
    {
        static bool  s_prevCustomHpOn = false;
        static float s_prevCustomHpVal = -1.f;
        if (C.customMaxHpOn) {
            float chp = ue5::SafeRead<float>(attr + dz::kAttrHealth + dz::kAttrCurOff);
            bool changed = (!s_prevCustomHpOn) || (std::fabs(C.customMaxHp - s_prevCustomHpVal) > 0.5f);
            if (changed || chp > C.customMaxHp + 0.5f) {
                ue5::SafeWrite<float>(attr + dz::kAttrHealth + dz::kAttrBaseOff, C.customMaxHp);
                ue5::SafeWrite<float>(attr + dz::kAttrHealth + dz::kAttrCurOff,  C.customMaxHp);
            }
            s_prevCustomHpVal = C.customMaxHp;
        }
        s_prevCustomHpOn = C.customMaxHpOn;
    }
    if (C.godMode) {
        float mhp = ue5::SafeRead<float>(attr + dz::kAttrHealthMax + dz::kAttrCurOff);
        float chp = ue5::SafeRead<float>(attr + dz::kAttrHealth + dz::kAttrCurOff);
        if (mhp > 1.f && chp < mhp) {
            ue5::SafeWrite<float>(attr + dz::kAttrHealth + dz::kAttrBaseOff, mhp);
            ue5::SafeWrite<float>(attr + dz::kAttrHealth + dz::kAttrCurOff, mhp);
        }
    }

    // Custom Shield Block
    ApplyAttrOverride(attr, dz::kAttrShieldMax,           C.customShieldOn, C.customMaxShield, false);
    ApplyAttrOverride(attr, dz::kAttrShieldRechargeDelay, C.customShieldOn, C.shieldDelaySec,  false);
    ApplyAttrOverride(attr, dz::kAttrShieldRechargeRate,  C.customShieldOn && std::fabs(C.shieldRateMult - 1.f) > 0.01f, C.shieldRateMult, true);
    ApplyAttrOverride(attr, dz::kAttrArmorRatingMult,     C.customShieldOn && std::fabs(C.armorRatingMult - 1.f) > 0.01f, C.armorRatingMult, false);
    if (C.customShieldOn && C.customTempShield > 0.5f) {
        ue5::SafeWrite<float>(attr + dz::kAttrTempShield + dz::kAttrBaseOff, C.customTempShield);
        ue5::SafeWrite<float>(attr + dz::kAttrTempShield + dz::kAttrCurOff,  C.customTempShield);
    }
    if (C.infShield || C.godMode) {
        float msh = ue5::SafeRead<float>(attr + dz::kAttrShieldMax + dz::kAttrCurOff);
        float csh = ue5::SafeRead<float>(attr + dz::kAttrShield + dz::kAttrCurOff);
        if (msh > 0.5f && csh < msh - 0.1f) {
            ue5::SafeWrite<float>(attr + dz::kAttrShield + dz::kAttrBaseOff, msh);
            ue5::SafeWrite<float>(attr + dz::kAttrShield + dz::kAttrCurOff,  msh);
        }
    }
    ApplyAttrOverride(attr, dz::kAttrHealthRegenAmount, C.hpRegenAmt > 0.01f, C.hpRegenAmt, false);
    ApplyAttrOverride(attr, dz::kAttrShieldRegenAmount, C.shRegenAmt > 0.01f, C.shRegenAmt, false);

    // 5) Weapon Tuning, Ammo, Real No-Recoil, Real No-Spread & Safe Cooldowns
    ApplyAttrOverride(attr, dz::kAttrAmmoUsedPerShot,     C.infMag, 0.f, false);
    ApplyAttrOverride(attr, dz::kAttrAmmoConsumeMult,     C.infMag, 0.f, false);
    if (C.infMag) {
        uintptr_t ad = ue5::SafeRead<uintptr_t>(pawn + dz::kOakCharAmmoData);
        int32_t   ac = ue5::SafeRead<int32_t>(pawn + dz::kOakCharAmmoData + 8);
        if (ad && ac > 0 && ac < 16 && ue5::CanRead(ad, (size_t)ac * 0x24)) {
            for (int i = 0; i < ac; ++i) {
                uintptr_t s = ad + (uintptr_t)i * 0x24;
                float cmax = ue5::SafeRead<float>(s + 0x10);
                if (cmax < 1.f) cmax = ue5::SafeRead<float>(s + 0x14);
                if (cmax >= 1.f) ue5::SafeWrite<float>(s + 0x08, cmax);
            }
        }
    }

    // Real No-Recoil: OakAttributeSet + OakKickbackComponent (ResetKickback + zero offsets/curve eval)
    ApplyAttrOverride(attr, dz::kAttrKickbackMod,  C.noRecoil, 0.f, false);
    ApplyAttrOverride(attr, dz::kAttrFlinchPitch,  C.noRecoil, 0.f, false);
    ApplyAttrOverride(attr, dz::kAttrFlinchRoll,   C.noRecoil, 0.f, false);
    if (C.noRecoil) {
        uintptr_t kb = ue5::SafeRead<uintptr_t>(pawn + dz::kOakCharKickbackComp);
        if (kb && ue5::IsLiveUObject(kb) && ue5::CanRead(kb + 0x120, 8)) {
            ue5::SafeWrite<double>(kb + 0x00B8, 0.0); // CurrentOffset.X
            ue5::SafeWrite<double>(kb + 0x00C0, 0.0); // CurrentOffset.Y
            ue5::SafeWrite<float>(kb + 0x00D8, 0.f);  // KickbackEval
            ue5::SafeWrite<float>(kb + 0x00DC, 0.f);  // DurationRemaining
            ue5::SafeWrite<ue5::Rotator>(kb + 0x0110, {0.0, 0.0, 0.0}); // DeltaFiringRotation
            uintptr_t kvt = ue5::SafeRead<uintptr_t>(kb);
            if (ue5::CanRead(kvt + dz::kVOffKickbackReset, 8)) {
                uintptr_t fnR = ue5::SafeRead<uintptr_t>(kvt + dz::kVOffKickbackReset);
                if (fnR) ((void(__fastcall*)(void*))fnR)((void*)kb);
            }
        }
    }

    // Real No-Spread: OakAttributeSet + LineTraceTargetActor ResetSpread & zero base/inc/max (+ laser snap in HookGataLineTrace!)
    ApplyAttrOverride(attr, dz::kAttrSpreadRedMod,    C.noSpread, 1.f, false);
    ApplyAttrOverride(attr, dz::kAttrAttackSpread,    C.noSpread, 0.f, false);
    ApplyAttrOverride(attr, dz::kAttrAimingSpread,    C.noSpread, 0.f, false);
    ApplyAttrOverride(attr, dz::kAttrMovingSpread,    C.noSpread, 0.f, false);
    ApplyAttrOverride(attr, dz::kAttrCrouchingSpread, C.noSpread, 0.f, false);
    ApplyAttrOverride(attr, dz::kAttrFallingSpread,   C.noSpread, 0.f, false);
    ApplyAttrOverride(attr, dz::kAttrSpreadInc,       C.noSpread, 0.f, false);
    ApplyAttrOverride(attr, dz::kAttrSpreadMax,       C.noSpread, 0.f, false);
    if (C.noSpread) {
        uintptr_t gata = ue5::SafeRead<uintptr_t>(pawn + dz::kOakCharLineTraceTA);
        if (gata && ue5::IsLiveUObject(gata) && ue5::CanRead(gata + 0x0408, 4)) {
            ue5::SafeWrite<float>(gata + 0x03F8, 0.f); // BaseSpread
            ue5::SafeWrite<float>(gata + 0x03FC, 0.f); // TargetingSpreadIncrement
            ue5::SafeWrite<float>(gata + 0x0400, 0.f); // TargetingSpreadMax
            uintptr_t gvt = ue5::SafeRead<uintptr_t>(gata);
            if (ue5::CanRead(gvt + dz::kVOffGataResetSpread, 8)) {
                uintptr_t fnRs = ue5::SafeRead<uintptr_t>(gvt + dz::kVOffGataResetSpread);
                if (fnRs) ((void(__fastcall*)(void*, uint8_t))fnRs)((void*)gata, 1);
            }
        }
    }

    bool wepDmgOn = std::fabs(C.wepDmgMult - 1.f) > 0.01f;
    ApplyAttrOverride(attr, dz::kAttrAllWeaponsDmgMult, wepDmgOn,                                        C.wepDmgMult,      true);
    ApplyAttrOverride(attr, dz::kAttrAttackRateMult,    std::fabs(C.wepFireRateMult - 1.f) > 0.01f,      C.wepFireRateMult, true);
    // Higher Reload Speed Mult => Faster Reload (both ReloadSpeed +0x2F0 & ReloadTimeMultiplier +0x350!)
    ApplyAttrOverride(attr, dz::kAttrReloadSpeed,       std::fabs(C.wepReloadMult - 1.f) > 0.01f,        C.wepReloadMult,   true);
    ApplyAttrOverride(attr, dz::kAttrReloadTimeMult,    std::fabs(C.wepReloadMult - 1.f) > 0.01f,        C.wepReloadMult,   true);

    // Safe Skill/Grenade No-Cooldown (uses positive 0.05f multiplier + verified ResetAllCooldowns vt+0xE00 & RefreshAllCharges 0x5E00430)
    ApplyAttrOverride(attr, dz::kAttrUniversalCDMod, C.skillNoCD, 0.05f, false);
    ApplyAttrOverride(attr, dz::kAttrGrenadeCDMod,   C.skillNoCD, 0.05f, false);
    ApplyAttrOverride(attr, dz::kAttrAbility1CDMod,  C.skillNoCD, 0.05f, false);
    if (C.skillNoCD) {
        static uint32_t s_cdTick = 0;
        if ((++s_cdTick % 15) == 0) {
            ResetAllCooldownsSafe(pawn);
            RefreshAllChargesSafe(pawn);
        }
    }

    // 6) Custom Damage & 9-Element Attributes (Fig. 2) + Combined All-Weapon Damage Mult
    bool dm = C.customDmgStats;
    float effGlobalDmg    = (dm ? C.globalDmgMult    : 1.f) * C.wepDmgMult;
    float effPrimaryDmg   = (dm ? C.primaryDmgMult   : 1.f) * C.wepDmgMult;
    float effSecondaryDmg = (dm ? C.secondaryDmgMult : 1.f) * C.wepDmgMult;
    float effMeleeDmg     = (dm ? C.meleeDmgMult     : 1.f) * C.wepDmgMult;
    ApplyAttrOverride(attr, dz::kAttrCritChanceMod,     dm && C.critChancePct > 0.1f,                  C.critChancePct * 0.01f, false);
    ApplyAttrOverride(attr, dz::kAttrCritDmgMult,       dm && std::fabs(C.critDmgMult - 1.f) > 0.01f,  C.critDmgMult,      true);
    ApplyAttrOverride(attr, dz::kAttrWeakpointDmgMod,   dm && std::fabs(C.weakpointDmgMult - 1.f) > 0.01f, C.weakpointDmgMult, true);
    ApplyAttrOverride(attr, dz::kAttrHeadshotDmgMod,    dm && std::fabs(C.headshotDmgMult - 1.f) > 0.01f,  C.headshotDmgMult,  true);
    ApplyAttrOverride(attr, dz::kAttrGlobalDmgMult,     std::fabs(effGlobalDmg - 1.f) > 0.01f,         effGlobalDmg,       true);
    ApplyAttrOverride(attr, dz::kAttrPrimaryDmgMult,    std::fabs(effPrimaryDmg - 1.f) > 0.01f,        effPrimaryDmg,      true);
    ApplyAttrOverride(attr, dz::kAttrSecondaryDmgMult,  std::fabs(effSecondaryDmg - 1.f) > 0.01f,      effSecondaryDmg,    true);
    ApplyAttrOverride(attr, dz::kAttrMeleeDmgMult,      std::fabs(effMeleeDmg - 1.f) > 0.01f,          effMeleeDmg,        true);
    ApplyAttrOverride(attr, dz::kAttrFullyAimedDmgMod,  dm && std::fabs(C.adsDmgMult - 1.f) > 0.01f,       C.adsDmgMult,       true);
    ApplyAttrOverride(attr, dz::kAttrHipfireDmgMod,     dm && std::fabs(C.hipfireDmgMult - 1.f) > 0.01f,   C.hipfireDmgMult,   true);
    ApplyAttrOverride(attr, dz::kAttrGlobalAOEDmgMult,  dm && std::fabs(C.aoeDmgMult - 1.f) > 0.01f,       C.aoeDmgMult,       true);
    ApplyAttrOverride(attr, dz::kAttrAOEMod,            dm && std::fabs(C.aoeRadiusMult - 1.f) > 0.01f,    C.aoeRadiusMult,    true);
    ApplyAttrOverride(attr, dz::kAttrAbilityDmgMult,    dm && std::fabs(C.abilityDmgMult - 1.f) > 0.01f,   C.abilityDmgMult,   true);
    ApplyAttrOverride(attr, dz::kAttrGrenadeDmgMult,    dm && std::fabs(C.grenadeDmgMult - 1.f) > 0.01f,   C.grenadeDmgMult,   true);

    ApplyAttrOverride(attr, dz::kAttrAllElemDmgMod,       dm && std::fabs(C.allElemDmgMult - 1.f) > 0.01f,      C.allElemDmgMult,      true);
    ApplyAttrOverride(attr, dz::kAttrElemProcChanceMult,  dm && std::fabs(C.allElemProcChance - 1.f) > 0.01f,   C.allElemProcChance,   true);
    ApplyAttrOverride(attr, dz::kAttrUniversalProcChance, dm && std::fabs(C.allElemProcChance - 1.f) > 0.01f,   C.allElemProcChance,   true);
    ApplyAttrOverride(attr, dz::kAttrProcDmgMult,         dm && std::fabs(C.allElemProcDmgMult - 1.f) > 0.01f,  C.allElemProcDmgMult,  true);
    ApplyAttrOverride(attr, dz::kAttrElemDebuffDurMult,   dm && std::fabs(C.allElemDurationMult - 1.f) > 0.01f, C.allElemDurationMult, true);
    ApplyAttrOverride(attr, dz::kAttrElemDebuffPotMult,   dm && std::fabs(C.allElemPotencyMult - 1.f) > 0.01f,  C.allElemPotencyMult,  true);

    static const uint32_t kElemDmgOff[ELEM_COUNT] = {
        dz::kAttrCryoDmgMod, dz::kAttrFireDmgMod, dz::kAttrElectroDmgMod,
        dz::kAttrVoidDmgMod, dz::kAttrRadiationDmgMod, dz::kAttrPsionicDmgMod,
        dz::kAttrNanoDmgMod, dz::kAttrPlasmaDmgMod, dz::kAttrMagneticDmgMod
    };
    static const uint32_t kElemProcOff[ELEM_COUNT] = {
        dz::kAttrCryoProcChance, dz::kAttrFireProcChance, dz::kAttrLightningProcChance,
        dz::kAttrVoidProcChance, dz::kAttrRadiationProcChance, dz::kAttrPsionicProcChance,
        dz::kAttrNanoProcChance, dz::kAttrPlasmaProcChance, dz::kAttrMagneticProcChance
    };
    static const uint32_t kElemPDmgOff[ELEM_COUNT] = {
        dz::kAttrCryoProcDmg, dz::kAttrFireProcDmg, dz::kAttrLightningProcDmg,
        dz::kAttrVoidProcDmg, dz::kAttrRadiationProcDmg, dz::kAttrPsionicProcDmg,
        dz::kAttrNanoProcDmg, dz::kAttrPlasmaProcDmg, dz::kAttrMagneticProcDmg
    };
    for (int ei = 0; ei < ELEM_COUNT; ++ei) {
        ApplyAttrOverride(attr, kElemDmgOff[ei],  dm && std::fabs(C.elemDmgMult[ei] - 1.f) > 0.01f,    C.elemDmgMult[ei],    true);
        ApplyAttrOverride(attr, kElemProcOff[ei], dm && std::fabs(C.elemProcChance[ei] - 1.f) > 0.01f, C.elemProcChance[ei], true);
        ApplyAttrOverride(attr, kElemPDmgOff[ei], dm && std::fabs(C.elemProcDmg[ei] - 1.f) > 0.01f,    C.elemProcDmg[ei],    true);
    }

    // 7) Economy, Loot, Movement, Fly, NoClip, 3P
    ApplyAttrOverride(attr, dz::kAttrScrapPickupMult,     std::fabs(C.scrapPickupMult - 1.f) > 0.01f, C.scrapPickupMult, true);
    ApplyAttrOverride(attr, dz::kAttrTechPickupMult,      std::fabs(C.techPickupMult - 1.f) > 0.01f,  C.techPickupMult,  true);
    ApplyAttrOverride(attr, dz::kAttrFabricatorPriceMult, C.freeFabricator,                           0.f,               false);
    ApplyAttrOverride(attr, dz::kAttrLootDropChanceMult,  std::fabs(C.lootDropMult - 1.f) > 0.01f,    C.lootDropMult,    true);
    ApplyAttrOverride(attr, dz::kAttrLootDropQualityMult, std::fabs(C.lootQualityMult - 1.f) > 0.01f, C.lootQualityMult, true);

    ApplyAttrOverride(attr, dz::kAttrMaxGroundSpdMult, std::fabs(C.playerSpeedMult - 1.f) > 0.01f, C.playerSpeedMult, true);
    ApplyAttrOverride(attr, dz::kAttrSprintSpdMult,    std::fabs(C.playerSpeedMult - 1.f) > 0.01f, C.playerSpeedMult, true);
    ApplyAttrOverride(attr, dz::kAttrJumpHeightMult,   std::fabs(C.jumpHeightMult - 1.f) > 0.01f,  C.jumpHeightMult,  true);
    ApplyAttrOverride(attr, dz::kAttrDoubleJumpMult,   std::fabs(C.jumpHeightMult - 1.f) > 0.01f,  C.jumpHeightMult,  true);
    ApplyAttrOverride(attr, dz::kAttrDashSpeedMult,    std::fabs(C.dashSpeedMult - 1.f) > 0.01f,   C.dashSpeedMult,   true);

    // Real Jump Height: directly scale UCharacterMovementComponent::JumpZVelocity (reflection-resolved) + OakCharacter DefaultJumpHeight!
    uintptr_t mv = ue5::SafeRead<uintptr_t>(pawn + dz::kCharMovement);
    {
        static uintptr_t s_jumpMv = 0;
        static uint32_t  s_jumpZOff = 0;
        static float     s_origJumpZ = 0.f, s_origDefJump = 0.f, s_origDefDblJump = 0.f;
        static bool      s_jumpMod = false;
        if (mv && ue5::IsLiveUObject(mv)) {
            if (mv != s_jumpMv) {
                s_jumpMv = mv;
                s_jumpZOff = ue5::FindPropertyOffset(ue5::GetObjClass(mv), "JumpZVelocity");
                s_origJumpZ = (s_jumpZOff > 0) ? ue5::SafeRead<float>(mv + s_jumpZOff) : 0.f;
                s_origDefJump = ue5::SafeRead<float>(pawn + dz::kOakCharDefJumpHeight);
                s_origDefDblJump = ue5::SafeRead<float>(pawn + dz::kOakCharDefDoubleJumpH);
                s_jumpMod = false;
            }
            bool wantJump = std::fabs(C.jumpHeightMult - 1.f) > 0.01f;
            if (wantJump) {
                if (s_jumpZOff > 0 && s_origJumpZ > 10.f) {
                    // Jump height h = v^2 / (2g) => v scales with sqrt(heightMult) or direct mult for snappy feel
                    ue5::SafeWrite<float>(mv + s_jumpZOff, s_origJumpZ * std::sqrt(C.jumpHeightMult));
                }
                if (s_origDefJump > 10.f)    ue5::SafeWrite<float>(pawn + dz::kOakCharDefJumpHeight,  s_origDefJump * C.jumpHeightMult);
                if (s_origDefDblJump > 10.f) ue5::SafeWrite<float>(pawn + dz::kOakCharDefDoubleJumpH, s_origDefDblJump * C.jumpHeightMult);
                s_jumpMod = true;
            } else if (s_jumpMod) {
                if (s_jumpZOff > 0 && s_origJumpZ > 10.f) ue5::SafeWrite<float>(mv + s_jumpZOff, s_origJumpZ);
                if (s_origDefJump > 10.f)    ue5::SafeWrite<float>(pawn + dz::kOakCharDefJumpHeight,  s_origDefJump);
                if (s_origDefDblJump > 10.f) ue5::SafeWrite<float>(pawn + dz::kOakCharDefDoubleJumpH, s_origDefDblJump);
                s_jumpMod = false;
            }
        }
    }

    // Fly Mode (MOVE_Flying = 5, MOVE_Walking = 1)
    if (C.flyMode && mv && ue5::IsLiveUObject(mv)) {
        ue5::SetMovementModeNative(mv, 5, 0);
        g_prevFly = true;
        ue5::CamView cv{};
        if (g_cam.Read(cv) && cv.valid) {
            ue5::Vec3 dir{};
            if (GetAsyncKeyState('W') & 0x8000) dir = dir + cv.forward;
            if (GetAsyncKeyState('S') & 0x8000) dir = dir - cv.forward;
            if (GetAsyncKeyState('D') & 0x8000) dir = dir + cv.right;
            if (GetAsyncKeyState('A') & 0x8000) dir = dir - cv.right;
            if ((GetAsyncKeyState(VK_SPACE) & 0x8000) || (GetAsyncKeyState(VK_PRIOR) & 0x8000)) dir.z += 1.0;
            if ((GetAsyncKeyState(VK_CONTROL) & 0x8000) || (GetAsyncKeyState(VK_NEXT) & 0x8000)) dir.z -= 1.0;
            if (dir.Length() > 0.01) {
                ue5::Vec3 pos{};
                if (ue5::GetActorLocation(pawn, pos)) {
                    double step = (double)C.flySpeed * 100.0 * (double)std::max(0.004f, std::min(0.05f, dt));
                    ue5::Vec3 npos = pos + dir.Normalized() * step;
                    TeleportActorNative(pawn, npos);
                }
            }
        }
    } else if (g_prevFly && mv && ue5::IsLiveUObject(mv)) {
        ue5::SetMovementModeNative(mv, 1, 0);
        g_prevFly = false;
    }

    if (C.noclipMode != g_prevNoclip) {
        ue5::SetActorCollisionNative(pawn, !C.noclipMode);
        g_prevNoclip = C.noclipMode;
    }
    if (C.thirdPerson != g_prev3p) {
        ue5::SafeWrite<uint8_t>(pawn + dz::kOakCharIs3pCheatActive, C.thirdPerson ? 1 : 0);
        g_prev3p = C.thirdPerson;
    }

    // Anti-Aim (external sync rotation only, does not touch local 1P camera!)
    if (C.antiAim) {
        static double s_aaYaw = 0.0;
        s_aaYaw = std::fmod(s_aaYaw + (double)C.antiAimSpeed * (double)dt, 360.0);
        ue5::Vec3 cvr{ (double)C.antiAimPitch, s_aaYaw, 0.0 };
        ue5::SafeWrite<ue5::Vec3>(pawn + dz::kOakCharCustomViewRot, cvr);
    }

    // Host Co-op Protections (Anti-Fly & Anti-Crash for remote peers; Authority only)
    if (gm && (C.hostAntiFly || C.hostAntiCrash)) {
        std::vector<uintptr_t> peers;
        {
            std::lock_guard<std::mutex> lk(g_snapMtx);
            for (const auto& cp : g_coopSnap) {
                if (!cp.isLocal && cp.pawn) peers.push_back(cp.pawn);
            }
        }
        ue5::Vec3 safeLoc{};
        bool hasSafe = ue5::GetActorLocation(pawn, safeLoc);
        for (uintptr_t p : peers) {
            if (!ue5::IsLiveUObject(p)) continue;
            if (C.hostAntiFly) {
                uintptr_t pmv = ue5::SafeRead<uintptr_t>(p + dz::kCharMovement);
                if (pmv && ue5::IsLiveUObject(pmv)) {
                    uint8_t mode = ue5::SafeRead<uint8_t>(pmv + dz::kMoveMovementMode);
                    if (mode == 5) { // MOVE_Flying
                        ue5::SetMovementModeNative(pmv, 1, 0); // Force MOVE_Walking
                        ue5::SetActorCollisionNative(p, true);
                    }
                }
            }
            if (C.hostAntiCrash) {
                ue5::Vec3 ploc{};
                if (ue5::GetActorLocation(p, ploc)) {
                    bool badPos = !std::isfinite(ploc.x) || !std::isfinite(ploc.y) || !std::isfinite(ploc.z) ||
                                  std::fabs(ploc.x) > 5e5 || std::fabs(ploc.y) > 5e5 || std::fabs(ploc.z) > 5e5;
                    if (badPos && hasSafe) {
                        TeleportActorNative(p, { safeLoc.x + 150.0, safeLoc.y, safeLoc.z + 20.0 });
                    }
                }
                ue5::Vec3 pvr = ue5::SafeRead<ue5::Vec3>(p + dz::kOakCharCustomViewRot);
                if (!std::isfinite(pvr.x) || !std::isfinite(pvr.y) || !std::isfinite(pvr.z)) {
                    ue5::SafeWrite<ue5::Vec3>(p + dz::kOakCharCustomViewRot, {0.0, 0.0, 0.0});
                }
                float td = ue5::SafeRead<float>(p + 0x68);
                if (!std::isfinite(td) || td < 0.0f || td > 10.0f) {
                    ue5::SafeWrite<float>(p + 0x68, 1.0f);
                }
            }
        }
    }

    // 8) Enemy Live Modifiers (HP Mult, Dmg Mult, Freeze, One-Hit Kill, Speed, Auto-Clear)
    static std::unordered_map<uintptr_t, float> s_enemyOrigMaxHp;
    static std::unordered_map<uintptr_t, float> s_enemyOrigDmg;
    bool hpMod  = std::fabs(C.enemyHpMult - 1.f) > 0.02f;
    bool dmgMod = std::fabs(C.enemyDmgMult - 1.f) > 0.02f;
    if (C.freezeEnemies || g_prevFreeze || C.oneHitKill || hpMod || dmgMod || std::fabs(C.enemySpeedMult - 1.f) > 0.02f) {
        std::vector<uintptr_t> enemies;
        {
            std::lock_guard<std::mutex> lk(g_snapMtx);
            for (const auto& e : g_enemySnap) enemies.push_back(e.actor);
        }
        float desiredDilation = C.freezeEnemies ? 0.0001f : C.enemySpeedMult;
        for (uintptr_t a : enemies) {
            if (!ue5::IsLiveUObject(a)) continue;
            ue5::SafeWrite<float>(a + 0x68, desiredDilation); // AActor::CustomTimeDilation
            uintptr_t ea = ue5::SafeRead<uintptr_t>(a + dz::kOakCharAttributes);
            if (!ea || !ue5::CanRead(ea + dz::kAttrGlobalDmgMult + 16, 4)) continue;
            if (C.oneHitKill) {
                if (ue5::SafeRead<float>(ea + dz::kAttrHealth + dz::kAttrCurOff) > 1.f) {
                    ue5::SafeWrite<float>(ea + dz::kAttrHealth + dz::kAttrBaseOff, 1.f);
                    ue5::SafeWrite<float>(ea + dz::kAttrHealth + dz::kAttrCurOff, 1.f);
                }
                if (ue5::SafeRead<float>(ea + dz::kAttrTempHealth + dz::kAttrCurOff) > 0.f) {
                    ue5::SafeWrite<float>(ea + dz::kAttrTempHealth + dz::kAttrBaseOff, 0.f);
                    ue5::SafeWrite<float>(ea + dz::kAttrTempHealth + dz::kAttrCurOff, 0.f);
                }
                if (ue5::SafeRead<float>(ea + dz::kAttrShield + dz::kAttrCurOff) > 0.f) {
                    ue5::SafeWrite<float>(ea + dz::kAttrShield + dz::kAttrBaseOff, 0.f);
                    ue5::SafeWrite<float>(ea + dz::kAttrShield + dz::kAttrCurOff, 0.f);
                }
                if (ue5::SafeRead<float>(ea + dz::kAttrTempShield + dz::kAttrCurOff) > 0.f) {
                    ue5::SafeWrite<float>(ea + dz::kAttrTempShield + dz::kAttrBaseOff, 0.f);
                    ue5::SafeWrite<float>(ea + dz::kAttrTempShield + dz::kAttrCurOff, 0.f);
                }
            } else if (hpMod) {
                if (s_enemyOrigMaxHp.find(a) == s_enemyOrigMaxHp.end()) {
                    float om = ue5::SafeRead<float>(ea + dz::kAttrHealthMax + dz::kAttrBaseOff);
                    if (om > 1.f && std::isfinite(om)) s_enemyOrigMaxHp[a] = om;
                }
                auto it = s_enemyOrigMaxHp.find(a);
                if (it != s_enemyOrigMaxHp.end()) {
                    float targetMax = std::max(1.f, it->second * C.enemyHpMult);
                    float curMax = ue5::SafeRead<float>(ea + dz::kAttrHealthMax + dz::kAttrCurOff);
                    if (std::fabs(curMax - targetMax) > 1.f) {
                        float curHp = ue5::SafeRead<float>(ea + dz::kAttrHealth + dz::kAttrCurOff);
                        float frac = (curMax > 1.f) ? std::max(0.01f, std::min(1.f, curHp / curMax)) : 1.f;
                        ue5::SafeWrite<float>(ea + dz::kAttrHealthMax + dz::kAttrBaseOff, targetMax);
                        ue5::SafeWrite<float>(ea + dz::kAttrHealthMax + dz::kAttrCurOff, targetMax);
                        ue5::SafeWrite<float>(ea + dz::kAttrHealth + dz::kAttrBaseOff, targetMax * frac);
                        ue5::SafeWrite<float>(ea + dz::kAttrHealth + dz::kAttrCurOff, targetMax * frac);
                    }
                }
            }
            if (dmgMod) {
                if (s_enemyOrigDmg.find(a) == s_enemyOrigDmg.end()) {
                    float od = ue5::SafeRead<float>(ea + dz::kAttrGlobalDmgMult + dz::kAttrBaseOff);
                    s_enemyOrigDmg[a] = (od > 0.01f && std::isfinite(od)) ? od : 1.f;
                }
                float td = s_enemyOrigDmg[a] * C.enemyDmgMult;
                ue5::SafeWrite<float>(ea + dz::kAttrGlobalDmgMult + dz::kAttrBaseOff, td);
                ue5::SafeWrite<float>(ea + dz::kAttrGlobalDmgMult + dz::kAttrCurOff, td);
            }
        }
        g_prevFreeze = C.freezeEnemies;
    }

    if (C.autoClearRoom && now - g_lastAutoClearMs >= 3000) {
        g_lastAutoClearMs = now;
        QueueSimpleJob(JOB_KILL_ALL_ENEMIES);
    }
}

// ---- Hook Trampoline Entry: AOakPlayerController::TickActor ----
using OakPCTickFn = void(__fastcall*)(void* pc, float dt, int tickType, void* tickFn);
inline void __fastcall HookOakPCTickActor(void* pc, float dt, int tickType, void* tickFn) {
    ((OakPCTickFn)g_pcTickHook.tramp)(pc, dt, tickType, tickFn);
    if ((uintptr_t)pc == g_localPCAtom.load(std::memory_order_relaxed)) {
        g_mtTickCount.fetch_add(1, std::memory_order_relaxed);
        TickGameplayModsGT((uintptr_t)pc, dt);
    }
}

inline bool InstallPCTickHook() {
    static const uint8_t kExp[17] = {
        0x40,0x53,0x48,0x83,0xEC,0x30,0x0F,0x29,0x74,0x24,0x20,0x48,0x8B,0xD9,0x0F,0x28,0xF1
    };
    return ue5::InstallInlineHook(g_pcTickHook, ue5::g_base + dz::kRvaPCTickActor, (void*)&HookOakPCTickActor, 17, kExp, 17);
}

// ---- Real-Time Damage Execution Hook (UOakDamageExecutionCalc::Execute_Implementation @ 0x5DDA930) ----
// Directly scales OutputModifiers[i].Magnitude (+0x3C, stride 0x50) in real-time, bypassing GAS FAggregator caching!
using DamageExecFn = void(__fastcall*)(void* calc, void* execParams, void* outExecOutput);
inline void __fastcall HookDamageExecCalc(void* calc, void* execParams, void* outExecOutput) {
    ((DamageExecFn)g_dmgExecHook.tramp)(calc, execParams, outExecOutput);
    if (!execParams || !outExecOutput) return;

    bool wantWepDmg = std::fabs(C.wepDmgMult - 1.f) > 0.01f;
    bool wantEnmDmg = std::fabs(C.enemyDmgMult - 1.f) > 0.01f;
    if (!wantWepDmg && !wantEnmDmg && !C.oneHitKill && !C.godMode) return;

    uintptr_t localPC = g_localPCAtom.load(std::memory_order_relaxed);
    uintptr_t localPawn = localPC ? ue5::SafeRead<uintptr_t>(localPC + dz::kPCAcknowledgedPawn) : 0;
    if (!localPawn && localPC) localPawn = ue5::SafeRead<uintptr_t>(localPC + 0x0DA8);
    uintptr_t localASC = localPawn ? ue5::SafeRead<uintptr_t>(localPawn + dz::kOakCharASC) : 0;
    if (!localASC) return;

    using GetTargetAscFn = uintptr_t(__fastcall*)(void*);
    uintptr_t targetASC = ((GetTargetAscFn)(ue5::g_base + dz::kRvaExecParamGetTargetASC))(execParams);
    if (!targetASC) return;

    // FGameplayEffectCustomExecutionOutput::OutputModifiers (TArray<FGameplayModifierEvaluatedData>, stride 0x50, Magnitude @ +0x3C)
    uintptr_t modData = ue5::SafeRead<uintptr_t>((uintptr_t)outExecOutput + 0x00);
    int32_t   modCnt  = ue5::SafeRead<int32_t>((uintptr_t)outExecOutput + 0x08);
    if (!modData || modCnt <= 0 || modCnt > 32 || !ue5::CanRead(modData, (size_t)modCnt * 0x50)) return;

    bool targetIsLocal = (targetASC == localASC);
    for (int i = 0; i < modCnt; ++i) {
        uintptr_t entry = modData + (uintptr_t)i * 0x50;
        float mag = ue5::SafeRead<float>(entry + 0x3C);
        if (!std::isfinite(mag) || mag == 0.f) continue;
        if (targetIsLocal) {
            if (C.godMode) {
                ue5::SafeWrite<float>(entry + 0x3C, 0.f);
            } else if (wantEnmDmg) {
                ue5::SafeWrite<float>(entry + 0x3C, mag * C.enemyDmgMult);
            }
        } else {
            if (C.oneHitKill) {
                ue5::SafeWrite<float>(entry + 0x3C, (mag > 0.f) ? 9999999.f : -9999999.f);
            } else if (wantWepDmg) {
                ue5::SafeWrite<float>(entry + 0x3C, mag * C.wepDmgMult);
            }
        }
    }
}

inline bool InstallDamageExecHook() {
    static const uint8_t kExp[18] = {
        0x4C,0x8B,0xDC,0x55,0x49,0x8D,0xAB,0x18,0xFC,0xFF,0xFF,0x48,0x81,0xEC,0xE0,0x04,0x00,0x00
    };
    return ue5::InstallInlineHook(g_dmgExecHook, ue5::g_base + dz::kRvaDamageExecCalc, (void*)&HookDamageExecCalc, 18, kExp, 18);
}

} // namespace dz_mod
