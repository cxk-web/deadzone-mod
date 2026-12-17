# DeadZoneMod — Deadzone Rogue 2 Demo 原生 C++17 修改器与暗黑玻璃覆盖层

面向 **Deadzone Rogue 2 Demo** (`Deadzone2Steam-Win64-Shipping.exe`, `v0.1.0.13`, UE5 + GAS `/Script/Oak`) 的原生 C++17 单文件修改器，采用标准暗黑玻璃 (`#12141D` / `#8B6CFF` / `#76EBFF`) GDI+ 覆盖层与 2 级导航菜单（6 大主分类 / 16 个二级子页），支持简/繁/英三语即时切换与热重载。

## 快速开始

1. 先启动游戏 **Deadzone Rogue 2 Demo**。
2. 双击运行 `dist\DeadZoneMod.exe`（支持命令行参数 `--no-pause` 无停顿注入、`--eject` 优雅卸载）。
3. 进游戏后按 **`INSERT`** 开关菜单，按 **`END`** 安全还原所有属性并完全卸载；菜单内使用纯鼠标点选，拖拽顶部标题栏可自由移动面板。
4. 配置文件保存在 `%LOCALAPPDATA%\DeadZoneMod\config.ini`，运行日志位于 `%TEMP%\deadzone\DeadZoneMod.log`。

## 功能总览（6 大分类 / 16 二级子页）

| 一级分类 | 二级子页 | 核心功能 |
| :--- | :--- | :--- |
| **透视战斗** | 敌人 ESP / 枪械 ESP / 自瞄 / 子弹追踪 | 敌人与枪械 ESP 各自独立开关互不干扰；枪械 ESP 支持 7 大武器品类勾选、品质/距离过滤与掉落/奖励球/制造台/补给箱；125Hz 预判自瞄与无晃动静默子弹追踪（开火 / 开镜 / 开火+开镜 / 常驻 / 自定义） |
| **武器装备** | 武器调校 / 伤害与元素 / 奖励系统 / 装备与枪械库 | 无限弹夹、无后坐/扩散、技能无冷却、射速/换弹/全武器伤害倍率；自定义暴击/爆伤/弱点/爆头/9大单元素伤害与触发几率；四大奖励（强化/物品/专长/超强物品）一键发放；主/副/近战武器与**护甲四件套**统一自定义打造（品质/星级/圣化/多词条模组/16项附加属性/一键穿戴全套护甲） |
| **敌人管理** | 敌人属性 / 敌人图鉴 | 敌人血量/速度/伤害倍率、一击必杀、冻结全场、3秒自动清场、56种敌方单位图鉴与原生前方召唤 |
| **玩家状态** | 生存与护盾 / 移动控制 | 无敌、自定义最大生命、**独立自定义护盾系统**（上限/锁盾/满盾/临时盾/充能延迟与速度/护甲减伤）、货币与全图吸取、移速/跳跃/冲刺速度/飞天/穿墙/第三人称 |
| **联机功能** | 玩家列表 / 整活与防护 | 房间玩家状态、房主专属批量队友管理（非房主自动锁定提示）、本地无晃动大陀螺、房主防护 |
| **配置颜色** | 配置管理 / ESP 颜色 | `config.ini` 增删读写与运行状态统计；16 项 ESP/自瞄/子追内置 HSV 实时调色盘 |

## 构建与打包（MinGW-w64）

```powershell
# 1. 零警告编译主模块 DLL
& "D:\Program Files\mingw64\bin\g++.exe" -std=c++17 -O2 -Wall -Wextra -Werror -shared `
  -o build\DeadZoneMod.dll src\mod\mod.cpp `
  -lgdiplus -lgdi32 -luser32 -lole32 -lpsapi -static-libgcc -static-libstdc++ "-Wl,-Bstatic" -lwinpthread "-Wl,-Bdynamic"

# 2. 编译启动器 Stub
& "D:\Program Files\mingw64\bin\g++.exe" -std=c++17 -O2 -Wall -Wextra -municode `
  -o build\stub.exe src\launcher\launcher.cpp -static-libgcc -static-libstdc++ -lpsapi -lshell32

# 3. 封装单文件 dist\DeadZoneMod.exe
python tools\pack.py

# 4. 保存改后快照
python tools\snapshot.py -m "版本说明"
```

## 目录结构

- `src/ue5/deadzone_offsets.h` — 已活体验证的 `Deadzone2Steam-Win64-Shipping.exe` (`v0.1.0.13`) 全局 RVA、VTable 与 `OakAttributeSet` / `InventoryItem` 偏移
- `src/ue5/ue5_core.h` — UE5 反射、FName/Tag、Seqlock 相机与 W2S 投影、x64 RIP-safe 内联 Hook
- `src/mod/` — `i18n_deadzone.h`、`config.h`、`scanner.h`、`game_actions.h`、`combat_assist.h`、`ui_widgets.h`、`menu_pages.h`、`mod.cpp`
- `src/launcher/launcher.cpp` — 单文件自解压、热重载注入与 `--eject` 启动器
- `tools/pack.py` & `tools/snapshot.py` — 单文件打包与版本快照工具
