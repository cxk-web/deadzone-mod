#pragma once
#include <cstdint>

// Verified live against Deadzone2Steam-Win64-Shipping.exe (Deadzone Rogue 2 Demo)
// Size: 204,006,152 bytes | Version: 0.1.0.13 | UE5 + GAS (/Script/Oak)
namespace dz {

// ---- Global RVAs ----
constexpr uintptr_t kRvaGNamesBlocks      = 0xB758B10; // FNamePool.Entries.Blocks[0] (FNamePool @ 0xB758B00 + 0x10)
constexpr uintptr_t kRvaGObjects          = 0xB83CD40; // FUObjectArray.ObjObjects (FChunkedFixedUObjectArray)
constexpr uintptr_t kRvaGWorld            = 0xB9CF858; // UWorld* GWorld
constexpr uintptr_t kRvaProcessEventUObj  = 0x15D0830; // UObject::ProcessEvent (VTable index 76 / +0x260)

// ---- Key Native Function RVAs ----
constexpr uintptr_t kRvaPCTickActor           = 0x61190E0; // AOakPlayerController::TickActor (vt+0x4B0, runs even under ESC pause!)
constexpr uintptr_t kRvaBasePCTickActor       = 0x42F8C80; // APlayerController::TickActor
constexpr uintptr_t kRvaOakCharTick           = 0x61CE040; // AOakCharacter::Tick
constexpr uintptr_t kRvaGATALineTracePerform  = 0x5E1FB00; // AOakGATA_LineTrace::PerformTrace
constexpr uintptr_t kRvaDamageExecCalc        = 0x5DDA930; // UOakDamageExecutionCalc::Execute_Implementation
constexpr uintptr_t kRvaExecParamGetTargetASC = 0x54BD0C0; // FGameplayEffectCustomExecutionParameters::GetTargetAbilitySystemComponent()
constexpr uintptr_t kRvaProjectWorldToScreen  = 0x3EDDAE0; // UGameplayStatics::ProjectWorldToScreen
constexpr uintptr_t kRvaActorSetEnableCol     = 0x3A33AA0; // AActor::SetActorEnableCollision
constexpr uintptr_t kRvaOakCharSuicide        = 0x61F51F0; // AOakCharacter::Suicide(const FGameplayTag*, AActor*) (verified via KillAllBots)
constexpr uintptr_t kRvaOakCharRefillAmmo     = 0x61E71E0; // AOakCharacter::RefillAmmo(bool)
constexpr uintptr_t kRvaOakCharSwapToSlot     = 0x61F5A50; // AOakCharacter::SwapToEquipSlot(FGameplayTag)
constexpr uintptr_t kRvaASCRefreshAllCharges  = 0x5E00430; // UOakAbilitySystemComponent::RefreshAllCharges() (verified)
constexpr uintptr_t kRvaRequestBotSpawn       = 0x5E8D820; // UOakAIBlueprintHelperLibrary::RequestBotSpawn(WorldCtx*, const BotSpawnRequest*, FGuid*)
constexpr uintptr_t kRvaFMemoryRealloc        = 0x1240FE0; // FMemory::Free / Realloc helper (verified in exec thunks)

// ---- Key Native VTable Byte Offsets ----
constexpr uint32_t kVOffProcessEvent          = 0x0260; // UObject::ProcessEvent (index 76)
constexpr uint32_t kVOffActorGetBounds        = 0x0358; // AActor::GetActorBounds(bool, FVector&, FVector&, bool)
constexpr uint32_t kVOffKickbackReset         = 0x04F0; // UOakKickbackComponent::ResetKickback() (verified)
constexpr uint32_t kVOffSceneGetSocketLoc     = 0x0510; // USceneComponent::GetSocketLocation(FName) -> FVector (sret)
constexpr uint32_t kVOffMoveSetMode           = 0x0638; // UCharacterMovementComponent::SetMovementMode(u8, u8)
constexpr uint32_t kVOffGataResetSpread       = 0x0790; // AOakGATA_Trace::ResetSpread(bool) (verified)
constexpr uint32_t kVOffInvMgrServerEquipAt   = 0x0760; // AOakInventoryManager::ServerEquipItemAt(FGameplayTag, FInventoryItem)
constexpr uint32_t kVOffInvMgrEquipAt         = 0x0A30; // AOakInventoryManager::EquipItemAt(FGameplayTag, FInventoryItem)
constexpr uint32_t kVOffOakCharResetAllCD     = 0x0E00; // AOakCharacter::ResetAllCooldowns() (verified from 0x6214368!)
constexpr uint32_t kVOffAugCompSpawnBundle    = 0x04E0; // UOakAugmentComponent::SpawnAugmentBundle(PS*, Actor*, Bundle*&)
constexpr uint32_t kVOffLootMgrGenerateLoot   = 0x02C0; // UOakLootManager::GenerateLoot(...)
constexpr uint32_t kVOffPSGivePerkItem        = 0x08D8; // AOakPlayerState::GivePerk(const FPrimaryAssetId&) -> Item/Echo!
constexpr uint32_t kVOffPSGiveAugment         = 0x0920; // AOakPlayerState::GiveAugment(const FPrimaryAssetId&) -> Augment/Perk!

// ---- FUObjectArray / UObject / UStruct / FField ----
constexpr uint32_t kFUObjectItemStride        = 0x18;
constexpr uint32_t kFUObjectItemObjOff        = 0x00; // Object* is at +0x00 in Deadzone Rogue 2!
constexpr uint32_t kGObjectsNumElemsOff       = 0x14;
constexpr uint32_t kGObjectsNumChunksOff      = 0x1C;
constexpr uint32_t kUObjFlagsOff              = 0x08;
constexpr uint32_t kUObjIndexOff              = 0x0C;
constexpr uint32_t kUObjClassOff              = 0x10;
constexpr uint32_t kUObjNameOff               = 0x18;
constexpr uint32_t kUObjOuterOff              = 0x20;
constexpr uint32_t kUFieldNextOff             = 0x28;
constexpr uint32_t kUStructSuperOff           = 0x40;
constexpr uint32_t kUStructChildrenOff        = 0x48;
constexpr uint32_t kUStructChildPropsOff      = 0x50;
constexpr uint32_t kUStructPropSizeOff        = 0x58;
constexpr uint32_t kUFuncFlagsOff             = 0xB0;
constexpr uint32_t kUFuncExecOff              = 0xD8;

// ---- UWorld / ULevel / AActor / Components ----
constexpr uint32_t kWorldPersistentLevel      = 0x0030;
constexpr uint32_t kWorldAuthorityGameMode    = 0x01A8;
constexpr uint32_t kWorldGameState            = 0x01B0;
constexpr uint32_t kWorldLevels               = 0x01C8;
constexpr uint32_t kWorldGameInstance         = 0x0228;
constexpr uint32_t kWorldTimeSeconds          = 0x0798;
constexpr uint32_t kLevelActors               = 0x00A0;

constexpr uint32_t kActorRemoteRole           = 0x0060;
constexpr uint32_t kActorOwner                = 0x0158;
constexpr uint32_t kActorRole                 = 0x0168; // 3 = ROLE_Authority
constexpr uint32_t kActorRootComp             = 0x01B8;

constexpr uint32_t kSceneRelLocation          = 0x0140; // FVector (double x3)
constexpr uint32_t kSceneRelRotation          = 0x0158; // FRotator (double x3)
constexpr uint32_t kSceneCompToWorld          = 0x01E0; // FTransform: Quat(0x20), Trans@+0x20 (+0x200), Scale@+0x40

// ---- Controller / PlayerController / Camera / Pawn / Character ----
constexpr uint32_t kGameInstLocalPlayers      = 0x0038;
constexpr uint32_t kLocalPlayerPC             = 0x0030;
constexpr uint32_t kControllerPlayerState     = 0x02B8;
constexpr uint32_t kControllerControlRot      = 0x0328;
constexpr uint32_t kPCPlayer                  = 0x0350;
constexpr uint32_t kPCAcknowledgedPawn        = 0x0358;
constexpr uint32_t kPCCameraManager           = 0x0368;
constexpr uint32_t kCamCachePOV               = 0x1540; // FMinimalViewInfo: Loc(0x00), Rot(0x18), FOV(0x30, float)

constexpr uint32_t kPawnPlayerState           = 0x02D8;
constexpr uint32_t kCharMesh                  = 0x0338;
constexpr uint32_t kCharMovement              = 0x0340;
constexpr uint32_t kCharCapsule               = 0x0348;
constexpr uint32_t kMoveMovementMode          = 0x0231; // UCharacterMovementComponent::MovementMode (1=Walking, 5=Flying)

// ---- OakPlayerController ----
constexpr uint32_t kOakPCCheatComp            = 0x0CA0;
constexpr uint32_t kOakPCCheatData            = 0x0CA8;
constexpr uint32_t kOakPCInventoryComp        = 0x0F98;
constexpr uint32_t kOakPCInventoryMgr         = 0x0FC8;

// ---- OakPlayerState ----
constexpr uint32_t kPSFlags                   = 0x02BA; // bit 0x02=Spectator, 0x08=bIsABot, 0x20=bIsInactive (verified live)
constexpr uint32_t kPSPawnPrivate             = 0x0328; // APlayerState::PawnPrivate (verified live)
constexpr uint32_t kPSPlayerName              = 0x0348; // APlayerState::PlayerNamePrivate (verified live)
constexpr uint32_t kPSMatchCurrency           = 0x053C; // int32
constexpr uint32_t kPSLivesRemaining          = 0x0540; // int32
constexpr uint32_t kPSIsDead                  = 0x0544; // bool
constexpr uint32_t kPSIsHost                  = 0x0680; // bool r_bIsHost
constexpr uint32_t kPSEquipment               = 0x0698; // TArray<InventorySlot>
constexpr uint32_t kPSPerkIds                 = 0x0730; // TArray<FPrimaryAssetId> (Items & Echoes)
constexpr uint32_t kPSAugmentIds              = 0x0770; // TArray<FPrimaryAssetId> (Augments & V2 Perks)

// ---- OakGameMode / OakGameState ----
constexpr uint32_t kGSPlayerArray             = 0x02C8; // AGameStateBase::PlayerArray (TArray<APlayerState*>)
constexpr uint32_t kGMLootManager             = 0x0C08; // UOakLootManager*
constexpr uint32_t kGMAugmentComp             = 0x0DF8; // UOakAugmentComponent*
constexpr uint32_t kGMShadowCachedPickupInfo  = 0x1298; // Weak<OakPickupInfo>
constexpr uint32_t kGSDroppedLoot             = 0x0D00; // TArray<OakPickup*>
constexpr uint32_t kGSCurrentDifficulty       = 0x0FC8; // uint8 r_CurrentDifficulty
constexpr uint32_t kGSScaledBotDifficulty     = 0x0F28; // int32 r_ScaledBotDifficulty
constexpr uint32_t kGSWaveIndex               = 0x13B8; // OakGameState_DungeonWaves::r_WaveData

// ---- OakCharacter ----
constexpr uint32_t kOakCharMesh1P             = 0x0778;
constexpr uint32_t kOakCharFPGun              = 0x0780;
constexpr uint32_t kOakCharTPGun              = 0x0798;
constexpr uint32_t kOakCharHeadBoneNames      = 0x07F0;
constexpr uint32_t kOakCharWeakpointBones     = 0x0858;
constexpr uint32_t kOakCharKickbackComp       = 0x08B0;
constexpr uint32_t kOakCharDefJumpHeight      = 0x0908; // float DefaultJumpHeight
constexpr uint32_t kOakCharDefDoubleJumpH     = 0x090C; // float DefaultDoubleJumpHeight
constexpr uint32_t kOakCharDoesNotDie         = 0x0931; // bool
constexpr uint32_t kOakCharIs3pCheatActive    = 0x0959; // bool
constexpr uint32_t kOakCharASC                = 0x0B48; // UOakAbilitySystemComponent*
constexpr uint32_t kOakCharAttributes         = 0x0B50; // UOakAttributeSet*
constexpr uint32_t kOakCharLineTraceTA        = 0x14B8; // AOakGATA_LineTrace*
constexpr uint32_t kOakCharShapeTraceTA       = 0x14D0; // AOakGATA_ShapeTrace*
constexpr uint32_t kOakCharStamina            = 0x14D8; // float
constexpr uint32_t kOakCharAmmoData           = 0x15A0; // TArray<FOakAmmoData> (stride 0x24)
constexpr uint32_t kOakCharBotConfigData      = 0x1748; // UOakBotData* r_BotConfigData
constexpr uint32_t kOakCharIsPet              = 0x17E8; // bool bIsPet
constexpr uint32_t kOakCharCustomViewRot      = 0x1780; // FVector_NetQuantize100

// ---- OakAttributeSet (FGameplayAttributeData: +0x08 BaseValue, +0x0C CurrentValue) ----
constexpr uint32_t kAttrBaseOff               = 0x08;
constexpr uint32_t kAttrCurOff                = 0x0C;

constexpr uint32_t kAttrHealth                = 0x0030;
constexpr uint32_t kAttrHealthMax             = 0x0040;
constexpr uint32_t kAttrHealthMaxMult         = 0x0050;
constexpr uint32_t kAttrTempHealth            = 0x0060;
constexpr uint32_t kAttrShield                = 0x0070;
constexpr uint32_t kAttrShieldMax             = 0x0080;
constexpr uint32_t kAttrTempShield            = 0x0090;
constexpr uint32_t kAttrShieldRechargeRate    = 0x00A0;
constexpr uint32_t kAttrShieldRechargeDelay   = 0x00B0;
constexpr uint32_t kAttrHealthRegenAmount     = 0x00C0;
constexpr uint32_t kAttrShieldRegenAmount     = 0x00E0;

constexpr uint32_t kAttrSpreadRedMod          = 0x0100;
constexpr uint32_t kAttrAttackSpread          = 0x0110;
constexpr uint32_t kAttrAimingSpread          = 0x0120;
constexpr uint32_t kAttrMovingSpread          = 0x0130;
constexpr uint32_t kAttrCrouchingSpread       = 0x0140;
constexpr uint32_t kAttrFallingSpread         = 0x0150;
constexpr uint32_t kAttrSpreadInc             = 0x0160;
constexpr uint32_t kAttrSpreadMax             = 0x0170;

constexpr uint32_t kAttrAttackDamage          = 0x0190;
constexpr uint32_t kAttrGlobalDmgMult         = 0x01A0;
constexpr uint32_t kAttrPrimaryDmgMult        = 0x01B0;
constexpr uint32_t kAttrSecondaryDmgMult      = 0x01C0;
constexpr uint32_t kAttrMeleeDmgMult          = 0x01D0;
constexpr uint32_t kAttrAllWeaponsDmgMult     = 0x01E0;
constexpr uint32_t kAttrGlobalAOEDmgMult      = 0x0200;
constexpr uint32_t kAttrCritChanceMod         = 0x0220;
constexpr uint32_t kAttrCritDmgMult           = 0x0230;
constexpr uint32_t kAttrAttackRate            = 0x02A0;
constexpr uint32_t kAttrAttackRateMult        = 0x02B0;
constexpr uint32_t kAttrReloadSpeed           = 0x02F0;
constexpr uint32_t kAttrReloadTimeMult        = 0x0350;
constexpr uint32_t kAttrMovementSpeed         = 0x03D0;
constexpr uint32_t kAttrClipAmmoMax           = 0x03F0;
constexpr uint32_t kAttrAmmoUsedPerShot       = 0x0470;
constexpr uint32_t kAttrScrapPickupMult       = 0x0480;
constexpr uint32_t kAttrTechPickupMult        = 0x0490;
constexpr uint32_t kAttrFabricatorPriceMult   = 0x04B0;
constexpr uint32_t kAttrHeadshotDmgMod        = 0x0510;
constexpr uint32_t kAttrWeakpointDmgMod       = 0x0520;
constexpr uint32_t kAttrFlinchPitch           = 0x0550;
constexpr uint32_t kAttrFlinchRoll            = 0x0560;
constexpr uint32_t kAttrKickbackMod           = 0x0580;
constexpr uint32_t kAttrMaxGroundSpdMult      = 0x0590;
constexpr uint32_t kAttrSprintSpdMult         = 0x05A0;
constexpr uint32_t kAttrJumpHeightMult        = 0x05B0;
constexpr uint32_t kAttrDoubleJumpMult        = 0x05C0;
constexpr uint32_t kAttrDashSpeedMult         = 0x05D0;
constexpr uint32_t kAttrFullyAimedDmgMod      = 0x0630;
constexpr uint32_t kAttrHipfireDmgMod         = 0x0640;
constexpr uint32_t kAttrAOEMod                = 0x0650;
constexpr uint32_t kAttrAbilityDmgMult        = 0x0690;
constexpr uint32_t kAttrGrenadeDmgMult        = 0x06B0;
constexpr uint32_t kAttrGrenadeCDMod          = 0x06D0;
constexpr uint32_t kAttrArmorRatingMult       = 0x0760;
constexpr uint32_t kAttrArmorRatingAdd        = 0x0770;
constexpr uint32_t kAttrAmmoConsumeMult       = 0x0870;
constexpr uint32_t kAttrLootDropChanceMult    = 0x0970;
constexpr uint32_t kAttrLootDropQualityMult   = 0x0980;
constexpr uint32_t kAttrAbility1CDMod         = 0x0990;
constexpr uint32_t kAttrAbility1FlatCDMod     = 0x09A0;
constexpr uint32_t kAttrUniversalCDMod        = 0x09B0;
constexpr uint32_t kAttrDashCDMod             = 0x09C0;
constexpr uint32_t kAttrGrenadeFlatCDMod      = 0x09D0;
constexpr uint32_t kAttrDashFlatCDMod         = 0x09E0;

// 9 Elements: Damage (+0xA20..0xAA0), AllElem (+0xAB0), ProcChance (+0xAC0..0xB60), Debuff (+0xB80..0xCA0), ProcDmg (+0xD00..0xD90)
constexpr uint32_t kAttrCryoDmgMod            = 0x0A20;
constexpr uint32_t kAttrElectroDmgMod         = 0x0A30;
constexpr uint32_t kAttrFireDmgMod            = 0x0A40;
constexpr uint32_t kAttrVoidDmgMod            = 0x0A50;
constexpr uint32_t kAttrRadiationDmgMod       = 0x0A60;
constexpr uint32_t kAttrPsionicDmgMod         = 0x0A70;
constexpr uint32_t kAttrNanoDmgMod            = 0x0A80;
constexpr uint32_t kAttrPlasmaDmgMod          = 0x0A90;
constexpr uint32_t kAttrMagneticDmgMod        = 0x0AA0;
constexpr uint32_t kAttrAllElemDmgMod         = 0x0AB0;
constexpr uint32_t kAttrElemProcChanceMult    = 0x0AC0;
constexpr uint32_t kAttrCryoProcChance        = 0x0AD0;
constexpr uint32_t kAttrFireProcChance        = 0x0AE0;
constexpr uint32_t kAttrLightningProcChance   = 0x0AF0;
constexpr uint32_t kAttrVoidProcChance        = 0x0B10;
constexpr uint32_t kAttrRadiationProcChance   = 0x0B20;
constexpr uint32_t kAttrPsionicProcChance     = 0x0B30;
constexpr uint32_t kAttrNanoProcChance        = 0x0B40;
constexpr uint32_t kAttrPlasmaProcChance      = 0x0B50;
constexpr uint32_t kAttrMagneticProcChance    = 0x0B60;
constexpr uint32_t kAttrElemDebuffDurMult     = 0x0C90;
constexpr uint32_t kAttrElemDebuffPotMult     = 0x0CA0;
constexpr uint32_t kAttrUniversalProcChance   = 0x0CD0;
constexpr uint32_t kAttrCryoProcDmg           = 0x0D00;
constexpr uint32_t kAttrFireProcDmg           = 0x0D10;
constexpr uint32_t kAttrLightningProcDmg      = 0x0D20;
constexpr uint32_t kAttrVoidProcDmg           = 0x0D30;
constexpr uint32_t kAttrRadiationProcDmg      = 0x0D40;
constexpr uint32_t kAttrPsionicProcDmg        = 0x0D50;
constexpr uint32_t kAttrNanoProcDmg           = 0x0D60;
constexpr uint32_t kAttrPlasmaProcDmg         = 0x0D70;
constexpr uint32_t kAttrMagneticProcDmg       = 0x0D80;
constexpr uint32_t kAttrProcDmgMult           = 0x0D90;

// ---- OakInventoryManager / InventorySlot (0x138) / InventoryItem (0x130) / OakItemModifier (0x60) ----
constexpr uint32_t kInvMgrEquippedSlots       = 0x0368; // TArray<InventorySlot>
constexpr uint32_t kInvSlotStride             = 0x0138;
constexpr uint32_t kInvSlotItemOff            = 0x0008;
constexpr uint32_t kInvItemSize               = 0x0130;
constexpr uint32_t kInvItemAssetIdOff         = 0x0010; // FPrimaryAssetId (16B: Type FName, Name FName)
constexpr uint32_t kInvItemQuantityOff        = 0x0024;
constexpr uint32_t kInvItemUpgradeLvOff       = 0x0038;
constexpr uint32_t kInvItemGameplayTagsOff    = 0x0068; // FGameplayTagContainer (0x20)
constexpr uint32_t kInvItemArmorOff           = 0x0088; // float
constexpr uint32_t kInvItemPowerOff           = 0x008C; // float
constexpr uint32_t kInvItemRarityOff          = 0x0090; // uint8 ERarity (1..6)
constexpr uint32_t kInvItemEquipSlotOff       = 0x0094; // FGameplayTag (8B)
constexpr uint32_t kInvItemModifiersOff       = 0x00A0; // TArray<OakItemModifier> (stride 0x60)
constexpr uint32_t kInvItemPlayerAttrDataOff  = 0x00C0; // TArray<PlayerAttributeData>
constexpr uint32_t kInvItemSanctityLvOff      = 0x0108; // int32

// ---- OakDataAsset / OakItemAsset / OakAugmentAsset ----
constexpr uint32_t kDataAssetIdOff            = 0x0044; // FPrimaryAssetId (16B)
constexpr uint32_t kDataAssetTagsOff          = 0x0058; // FGameplayTagContainer
constexpr uint32_t kDataAssetDisplayNameOff   = 0x00A0; // FText
constexpr uint32_t kItemAssetLevelOff         = 0x0118; // int32
constexpr uint32_t kItemAssetRarityOff        = 0x011C; // uint8
constexpr uint32_t kItemAssetEquipSlotOff     = 0x0120; // FGameplayTag
constexpr uint32_t kAugAssetTypeOff           = 0x0300; // FGameplayTag (Augment / Parent / Child)

// ---- OakPickup / OakPickup_Item / OakPickup_Bundle ----
constexpr uint32_t kPickupActiveOff           = 0x02C8; // bool r_bPickupActive
constexpr uint32_t kPickupPooledOff           = 0x0370; // bool r_bPooled
constexpr uint32_t kPickupPickedUpOff         = 0x0420; // bool bPickedUp
constexpr uint32_t kPickupItemStructOff       = 0x04D8; // InventoryItem (0x130)
constexpr uint32_t kPickupBundleGroupTagOff   = 0x0624; // FGameplayTag ItemGroupType
constexpr uint32_t kPickupBundleItemsOff      = 0x0630; // TArray<InventoryItem> r_BundleItems

} // namespace dz
