# DeadZoneMod 更新日志 (CHANGELOG)

## v1.1.0 (2026-12-23) — 柔光深炭护眼新 UI · 免费开源标签 & GitHub / Bug 反馈入口

### 视觉与交互升级
- **柔光深炭 · 低饱和冰蓝灰护眼新 UI**：去高饱和紫青霓虹，升级为中性深炭主面板（`#111318`）、冷静石墨标题栏、低眩光柔白文字（`#E6EAF2` / `#9AA3B5`）与克制冰蓝强调色（`#5B8DEF` / `#8AB8F8`），长时间浏览更耐看舒适。
- **免费开源标签与社区直达入口**：标题栏新增三语「免费开源 · 严禁倒卖」胶囊、纯矢量 GitHub Octocat 仓库按钮与「反馈 Bug」按钮（直达 GitHub Issues 意见区），均已排除标题栏拖拽热区防误触。

## v1.0.5 (2026-12-09) — 对象池复生怪漏绘修复与真实视线可见性校验

### 核心修复
- **修复「有些怪 ESP 不显示」**：定位根因为本游戏通过 `UOakActorPoolComponent` 复用死亡敌人的内存地址，旧扫描逻辑遇到缓存 `isAlive == false` 直接跳过，导致池化复生怪被永久黑名单、既不显示 ESP 也无法被自瞄/子追选中；同时将扫描范围由单 `PersistentLevel` 扩展至全部 `UWorld::Levels` 并放宽 Boss/Bot 类名匹配。现已解除死锁，复生怪每帧重新刷新 `IsAlive()` 立即恢复显示与锁定。
- **修复「仅瞄准可见目标」对自瞄与静默子追无效（及 ESP 可见性变色）**：在 Game Thread 接入实测官方 **`APlayerController::LineOfSightTo` (`PropSize=0x28`, `bAlternateChecks=1`)**，每 40ms 对场上每个存活敌人执行真实射线可见性检测，使 ESP 绿/红可见变色、自瞄「仅瞄准可见目标」与子弹追踪「仅追踪可见目标」全部真实生效。

## v1.0.4 (2026-12-09) — 全武器伤害倍率实时生效与精英怪头部定位修复

### 核心修复
- **全武器伤害倍率 100% 实时生效（绕过 GAS `FAggregator` 缓存）**：新增 `UOakDamageExecutionCalc::Execute_Implementation` (`0x5DDA930`, 18 字节 RIP-safe 内联 Hook)，在伤害结算输出 `FGameplayEffectCustomExecutionOutput::OutputModifiers[i].Magnitude (+0x3C, stride 0x50)` 处实时乘算 `wepDmgMult`（同时支持实时缩放敌人伤害倍率、一击必杀与无敌免伤），战斗中拖动滑条立刻生效，无需切枪或重新触发 Buff。
- **修复部分精英怪头部位置异常**：定位原因为 UE5 `USceneComponent::GetSocketLocation` 在精英怪骨架缺少对应骨骼名时会静默回退返回 `ComponentToWorld` 脚底原点。现已新增严格骨点校验（剔除与 `meshOrigin` 重合的脚底回退点、低于包围盒下四分位点及异常离体点），依次遍历 `HeadBoneNames (+0x7F0)`、`WeakpointBones (+0x858)` 及 7 种通用骨骼名，无匹配时自动回退至紧凑碰撞盒上 72% 高度。

## v1.0.3 (2026-12-09) — 一键补弹崩溃修复、死亡残留清理与核心倍率修正

### 崩溃与核心修复
- **修复「一键补满弹药」崩溃 (`+0x61E72A1` 读 `0x8`)**：原 `0x61E71E0` 实际第 2 参数为 `FGameplayTag*` 而非 `bool`，误传 `0` 导致空指针崩溃。现改为直接安全写入 `pawn->AmmoData (+0x15A0)` 全武器槽位 `ClipAmmo = ClipAmmoMax`，即时满弹零崩溃。
- **修复「部分怪死亡后 ESP 残留」**：在 Game Thread 接入实测官方 **`IOakDamageableInterface::IsAlive()` (`actor+0x688 -> vt+0x20`)**，并在扫描与帧刷新双端同步剔除 `!isAlive` 目标，怪物死亡瞬间立即清除 ESP。
- **修复「敌人图鉴无法召唤敌人」**：反汇编证实 `RequestBotSpawn` (`0x5E8D880`) 强制校验 `BotSpawnRequest.Requester` (`FWeakObjectPtr::IsValid @ 0x160C470`)。现已新增 `ue5::MakeWeakObjectPtr` 自动填充合法 `ObjectIndex` 与 `FUObjectItem::SerialNumber (+0x10)`，支持在前方召唤选中敌人。
- **修复「换弹速度倍率方向反转」**：改为直接以 `wepReloadMult` 同向放大 `ReloadSpeed (+0x2F0)` 与 `ReloadTimeMultiplier (+0x350)`，倍率越高换弹越快。
- **修复「全武器伤害倍率无效」**：同步联动 `AllWeaponsDamageMultiplier`、`GlobalDamageMultiplier` 与 `Primary/Secondary/MeleeDamageMultiplier`，全武器伤害即时生效。
- **修复「自定义最大生命无效」**：开启自定义最大生命或调整数值时，同步刷新 `HealthMax` 与当前 `Health`（含上限夹紧），血条立即生效。
- **修复「自定义跳跃高度无效」**：新增运行时 `FField` 反射查找 `UCharacterMovementComponent::JumpZVelocity`，同步缩放 `JumpZVelocity`、`DefaultJumpHeight (+0x908)`、`DefaultDoubleJumpHeight (+0x90C)` 与 `JumpHeightMultiplier`。
- **界面精简**：删除「冲刺无冷却」、「无限耐力」与「波次控制」二级子页（当前为 6 大分类 / 16 个二级子页）。

## v1.0.2 (2026-12-09) — 全项崩溃/绘制/手感/技能/召唤专项修复

### 崩溃修复
- **修复「技能与手雷无冷却」崩溃 (`+0x61EF63F` 读 `0xFFFFFFFFFFFFF008`)**：实测反汇编证实 `AOakCharacter::ResetAllCooldowns` 真实虚表槽位为 **`+0xE00`**（此前误用 `+0xB20`），现已修正并同步接入 `UOakAbilitySystemComponent::RefreshAllCharges` (`0x5E00430`)。
- **修复「3 秒自动清场 / 全场击杀」崩溃 (`+0x611B2A3`)**：原 `0x5EBCA20` / `0x5EC3F30` 实际为 `GetHealthAttribute` / `GetShieldAttribute` Thunk，误调会覆写 Actor 虚表指针。现已彻底移除误调，击杀统一改用官方 `KillAllBots` 底层原生 **`AOakCharacter::Suicide` (`0x61F51F0`)**，回血/回盾统一改用 `OakAttributeSet` 安全直写。

### 功能与手感修复
- **绘制异常修复**：将投影自校准升级为 **DPI/宽高比/渲染分辨率无关的三点自校准**（消除 `2560x1600` 缩放偏心）；`GetActorBoundsNative` 改为仅计算碰撞盒 (`bOnlyColliding=true`) 并夹紧尺寸，同步读取真实旋转四元数 `boxRot`，并将包围盒与头骨坐标改为相对局部偏移（彻底消除高速移动拖影）。
- **自瞄与静默子追触发方式调整**：统一改为 **开火 / 开镜 / 开火+开镜 (`LMB && RMB`) / 常驻 / 自定义**。
- **移除「无限备弹」**：适配本游戏无备弹机制，精简武器调校页面与配置项。
- **修复「无后坐力」与「无子弹扩散」**：无后坐力接入 `OakKickbackComponent::ResetKickback` (`vt+0x4F0`) 与偏移清零；无子弹扩散接入 `OakGATA_Trace::ResetSpread` (`vt+0x790`)、`BaseSpread/Increment/Max` 清零、`AttackSpreadReductionModifier=1.0`，并在 `PerformTrace` 钩子内将射线终点直接吸附至准星中心（真正零扩散激光准度）。
- **修复「冲刺无冷却」开启后无法冲刺**：移除破坏 GAS 冷却校验的 `0.0f` / `-999.f` 写入，改用安全正倍率 `0.05f` + `AirDashCount=0` + 非冲刺态充能刷新。
- **修复「一击必杀」无效**：改为进局后常驻扫描敌人快照，开启一击必杀后同步压制敌方 `Health=1` 与 `TempHealth/Shield/TempShield=0`。
- **修复「敌人图鉴为空且无法召唤」**：修复大厅注入后目录永久锁死的问题（切图/局内自动重扫全部 56 种敌人/177 专长/54 词条/18 超强物品，并新增手动刷新按钮），同时接入原生 **`UOakAIBlueprintHelperLibrary::RequestBotSpawn` (`0x5E8D820`)** 实现在前方自由召唤 1–10 名指定敌人。

## v1.0.1 (2026-12-09) — 开火崩溃修复与联机模块全面修正

### 崩溃与核心修复
- **修复开火瞬间触发 `UE-Oak EXCEPTION_ACCESS_VIOLATION` 崩溃**：经活体崩溃栈（`+0x5E1FB4F -> +0x3C61668`）与反汇编定位，`AOakGATA_LineTrace::PerformTrace` (`0x5E1FB00`) 实际为 **8 参数 ABI**（第 7/8 参数为 `FName ProfileName` 与按值传参的 `FCollisionQueryParams`，此前钩子仅转发 6 参数导致第 8 参数为空指针）。现已补齐全部 8 参数转发，并改为直接几何重定向第 6 参数 `TraceEnd` 实现真正的零视角晃动静默子弹追踪。
- **修复联机模块（Co-op）全链路偏移与 AI 混入问题**：
  - 实测发现敌方 AI 单位（`BP_CharBot_*`）也会挂载 `OakPlayerState` 并出现在 `AGameStateBase::PlayerArray` 中，导致联机列表混入大量敌方机器人并溢出；现通过 `APlayerState::bIsABot (+0x2BA & 0x08)`、`bIsInactive (+0x2BA & 0x20)` 与 `r_BotConfigData / CharBot` 双重过滤，仅保留真实联机玩家。
  - 实测校正 `APlayerState::PawnPrivate`（`+0x320` -> **`+0x328`**）与 `APlayerState::PlayerNamePrivate`（`+0x340` -> **`+0x348`**），房间玩家列表现可正确显示真实玩家名、房主标识及实时血量/护盾。
  - 校正 UE5 `K2_SetActorLocation` 参数结构体对齐（`SweepHitResult @ +0x20`、`bTeleport @ +0x120`，总长 `0x128` 字节并加入 `static_assert`），彻底修复联机传送与自由飞行的参数错位。
  - 在 `玩家列表` 子页新增**点选指定玩家单独操作**（传送我到其身边 / 拉其到我身边 / 为其满血满盾 / 冻结解冻 / 单独击杀），同时保留房主批量操作与非房主锁定提示。
  - 补齐房主联机防护真实后端执行逻辑：**房主防飞天**（检测远端队友 `UCharacterMovementComponent::MovementMode @ +0x231 == MOVE_Flying` 并强制切回步行+恢复碰撞）与 **房主防崩溃**（拦截远端非法 NaN/Inf/越界坐标与异常时间膨胀）。

## v1.0.0 (2026-12-09) — Deadzone Rogue 2 Demo (`v0.1.0.13`) 初始完整版

### 核心功能
- **完全独立的双 ESP 透视体系**：
  - **敌人 ESP (`开启敌人 ESP`)**：2D 方框、3D OBB 立体方框、可见性变色、头部/弱点红点、自适应血条与敌方护盾条、名称/Boss 高亮、血盾数值与距离、引导射线、顶部灵动岛实时计数。
  - **枪械 ESP (`开启枪械 ESP`，独立二级子页)**：独立绘制地面掉落枪械（按 6 档品质着彩）、武器奖励球、武器制造台与未开补给箱；支持 7 大枪械品类（突击步枪 / 射手狙击 / 机枪加特林 / 冲锋枪 / 霰弹枪 / 手枪 / 近战武器）逐类复选筛选、最低品质与最大距离调节。
- **独立自瞄与静默子弹追踪**：
  - 125Hz 速度预判自瞄（自定义 FOV、平滑度、骨骼部位、可见性过滤、自动开火与 5 种触发方式）。
  - 静默子弹追踪（`AOakGATA_LineTrace::PerformTrace` 内联 Hook，开火瞬间重定向弹道后立即还原，零视角晃动）。
- **四大奖励系统（替代卡牌）**：
  - 自动从 `GObjects` 全量发现并支持原生发放：**强化奖励 (`Augments`, 12)**、**物品奖励 (`Items`, 300)**、**专长奖励 (`Perks`, 177，选子专长自动补发父专长)**、**超强物品奖励 (`Super Items / Mythical Echoes`, 18)**；附带一键生成官方奖励球与每帧限流 2 项的安全全拿队列。
- **武器 & 护甲四件套统一自定义打造器**：
  - 覆盖 **主武器 / 副武器 / 近战武器 / 护甲四件套（头盔、胸甲、手套、靴子）/ 能力装备** 全部大类及枪械子分类。
  - 武器与护甲完全共用一套自定义打造：6 档品质 (`ERarity`)、强化星级/等级 (`UpgradeLevel 1–20`)、圣化等级 (`0–5`)、自定义护甲/威力值、多选 54 项词条与武器模组（可调触发概率）、多选 16 项装备附加属性 (`EPlayerAttributeType`)；支持一键穿戴全套自定义护甲四件套与原地升级当前已装备槽位。
- **武器调校、冲刺无冷却与 9 元素伤害属性子页**：
  - 无限弹夹/备弹、无后坐力、无扩散、**冲刺无冷却 (`Dash No-CD`)**、技能/手雷无冷却、全武器伤害/射速/换弹倍率与全局补弹热键。
  - 独立 **伤害与元素** 子页：暴击率、暴击伤害、弱点伤害、爆头伤害、全局/主/副/近战/开镜/腰射/AOE/技能/手雷伤害，以及全元素伤害/触发几率/触发伤害/异常持续与强度，外加 **冰霜/火焰/闪电/虚空/辐射/灵能/纳米/等离子/磁力** 9 大单元素独立倍率调校。
- **生存与自定义护盾、移动、敌人波次与联机管理**：
  - 无敌模式、自定义最大生命、独立 **自定义护盾卡片**（最大护盾、无限锁盾、一键满盾、临时护盾、充能延迟 0 秒秒充、充能速度倍率、护甲减伤倍率）、资源货币注入、全图吸取、制造台免费。
  - 冲刺速度/移速/跳跃倍率、无限耐力、自由飞行、穿墙模式、第三人称热键。
  - 敌人血量/速度/伤害倍率、一击必杀、冻结全场、3 秒自动清场、波次推进、强制结束遭遇战与 57 种敌方单位图鉴。
  - 联机房主权限识别（非房主自动灰显加锁提示）、批量队友管理、本地安全大陀螺、16 项内置 HSV 调色盘与 `config.ini` 持久化。

### 底层架构与安全性
- 适配 `Deadzone2Steam-Win64-Shipping.exe` (`v0.1.0.13`, `204,006,152 B`) UE5 + GAS (`/Script/Oak`)。
- `AOakPlayerController::TickActor` (`0x61190E0`) 非暂停主线程心跳钩子，所有对象/属性修改 100% 原始基线记录并在关闭开关或卸载 (`END` / `--eject`) 时完整还原，支持无崩热重载。
