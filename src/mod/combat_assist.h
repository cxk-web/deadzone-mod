#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include "game_actions.h"

namespace dz_mod {

// Shared visual lock state for overlay rendering
inline bool  g_aimHasLock = false;
inline float g_aimLockX = 0.f, g_aimLockY = 0.f;
inline bool  g_btHasLock = false;
inline float g_btLockX = 0.f, g_btLockY = 0.f;

inline std::mutex g_btTargetMtx;
inline bool       g_btWorldLock = false;
inline ue5::Vec3  g_btWorldPos{};

inline bool CheckTriggerActive(int mode, int customVk) {
    bool lmb = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
    bool rmb = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
    switch (mode) {
        case 0: return lmb;            // 开火
        case 1: return rmb;            // 开镜
        case 2: return lmb && rmb;     // 开火并开镜
        case 3: return true;           // 常驻
        case 4: return customVk > 0 && (GetAsyncKeyState(customVk) & 0x8000) != 0; // 自定义
        default: return false;
    }
}

inline ue5::Vec3 GetEnemyAimPoint(const EnemySnap& e, int bone) {
    if (bone == 0) return e.headPos;
    if (bone == 2) return e.legsPos;
    return e.chestPos;
}

inline bool SelectBestTarget(const ue5::CamView& cam, float maxFovPx, int prio, int bone, bool visOnly,
                             EnemySnap& outEnemy, ue5::Vec3& outWorld, float& outSx, float& outSy) {
    if (!cam.valid) return false;
    std::vector<EnemySnap> snap;
    RefreshEnemiesForFrame(snap, cam.loc);
    if (snap.empty()) return false;

    float cx = cam.screenW * 0.5f, cy = cam.screenH * 0.5f;
    float bestScore = 1e9f;
    bool found = false;

    for (const auto& e : snap) {
        if (visOnly && !e.visible) continue;
        ue5::Vec3 wp = GetEnemyAimPoint(e, bone);
        // Subtle velocity lead (~65ms) for fast-moving bots
        wp = wp + e.vel * 0.065;
        float sx = 0.f, sy = 0.f;
        if (!ue5::ProjectW2S(cam, wp, sx, sy)) continue;
        float dx = sx - cx, dy = sy - cy;
        float pixDist = std::sqrt(dx * dx + dy * dy);
        if (pixDist > maxFovPx) continue;
        float score = (prio == 0) ? pixDist : e.distM;
        if (score < bestScore) {
            bestScore = score;
            outEnemy = e;
            outWorld = wp;
            outSx = sx;
            outSy = sy;
            found = true;
        }
    }
    return found;
}

inline void SendRelativeMouse(int dx, int dy) {
    if (dx == 0 && dy == 0) return;
    INPUT in{};
    in.type = INPUT_MOUSE;
    in.mi.dx = dx;
    in.mi.dy = dy;
    in.mi.dwFlags = MOUSEEVENTF_MOVE;
    SendInput(1, &in, sizeof(INPUT));
}

inline void TickAimAssist(const ue5::CamView& cam, float dt) {
    g_aimHasLock = false;
    if (!C.aimEnabled || !cam.valid) return;

    EnemySnap tgt{}; ue5::Vec3 wp{}; float sx = 0.f, sy = 0.f;
    if (!SelectBestTarget(cam, C.aimFov, C.aimPriority, C.aimBone, C.aimVisOnly, tgt, wp, sx, sy)) return;

    g_aimHasLock = true;
    g_aimLockX = sx;
    g_aimLockY = sy;

    if (!CheckTriggerActive(C.aimTrigMode, C.aimKey)) return;

    float cx = cam.screenW * 0.5f, cy = cam.screenH * 0.5f;
    float errX = sx - cx, errY = sy - cy;
    float gain = std::max(0.08f, std::min(1.0f, (C.aimStrength * 0.085f) * std::max(0.5f, std::min(2.0f, dt / 0.008f))));
    int mx = (int)std::round(errX * gain);
    int my = (int)std::round(errY * gain);
    if (mx == 0 && std::fabs(errX) > 2.0f) mx = (errX > 0 ? 1 : -1);
    if (my == 0 && std::fabs(errY) > 2.0f) my = (errY > 0 ? 1 : -1);
    SendRelativeMouse(mx, my);

    if (C.aimAutoFire && std::hypot(errX, errY) < 16.0f && !(GetAsyncKeyState(VK_LBUTTON) & 0x8000)) {
        INPUT clk[2]{};
        clk[0].type = INPUT_MOUSE; clk[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
        clk[1].type = INPUT_MOUSE; clk[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
        SendInput(2, clk, sizeof(INPUT));
    }
}

inline void TickBtIndicator(const ue5::CamView& cam) {
    g_btHasLock = false;
    if (!C.btEnabled || !cam.valid) {
        std::lock_guard<std::mutex> lk(g_btTargetMtx);
        g_btWorldLock = false;
        return;
    }
    EnemySnap tgt{}; ue5::Vec3 wp{}; float sx = 0.f, sy = 0.f;
    if (SelectBestTarget(cam, C.btFov, C.btPriority, C.btBone, C.btVisOnly, tgt, wp, sx, sy)) {
        g_btHasLock = true;
        g_btLockX = sx;
        g_btLockY = sy;
        std::lock_guard<std::mutex> lk(g_btTargetMtx);
        g_btWorldLock = true;
        g_btWorldPos = wp;
    } else {
        std::lock_guard<std::mutex> lk(g_btTargetMtx);
        g_btWorldLock = false;
    }
}

// ---- Silent Bullet Tracking Hook (OakGATA_LineTrace::PerformTrace @ RVA 0x5E1FB00) ----
// Verified exact 8-arg ABI from disassembly:
//   p1=gata, p2=outHits, p3=world, p4=TSharedPtr* Filter, p5=const FVector* TraceStart,
//   p6=const FVector* TraceEnd, p7=FName ProfileName, p8=FCollisionQueryParams* (callee-destroyed!)
// Redirects TraceEnd (p6) geometrically straight through locked target — zero camera shake!
using GataTraceFn = void(__fastcall*)(void* gata, void* outHits, void* world, void* p4Filter,
                                      const ue5::Vec3* startLoc, const ue5::Vec3* endLoc,
                                      void* p7Profile, void* p8Params);
inline void __fastcall HookGataLineTrace(void* gata, void* outHits, void* world, void* p4Filter,
                                         const ue5::Vec3* startLoc, const ue5::Vec3* endLoc,
                                         void* p7Profile, void* p8Params) {
    const ue5::Vec3* useEnd = endLoc;
    ue5::Vec3 redirectedEnd{};

    if ((C.btEnabled || C.noSpread) && gata && startLoc && endLoc &&
        ue5::CanRead((uintptr_t)startLoc, sizeof(ue5::Vec3)) &&
        ue5::CanRead((uintptr_t)endLoc, sizeof(ue5::Vec3))) {
        uintptr_t localPC = g_localPCAtom.load(std::memory_order_relaxed);
        uintptr_t ownerPawn = ue5::SafeRead<uintptr_t>((uintptr_t)gata + 0x0478); // OakCharacterOwner
        uintptr_t localPawn = localPC ? ue5::SafeRead<uintptr_t>(localPC + dz::kPCAcknowledgedPawn) : 0;
        if (!localPawn && localPC) localPawn = ue5::SafeRead<uintptr_t>(localPC + 0x0DA8);

        if (localPawn && ownerPawn == localPawn) {
            bool didBt = false;
            if (C.btEnabled && CheckTriggerActive(C.btTrigMode, C.btKey)) {
                bool rollOk = (C.btChance >= 99.5f) || ((std::rand() % 100) < (int)C.btChance);
                ue5::Vec3 tgtPos{};
                bool hasTgt = false;
                {
                    std::lock_guard<std::mutex> lk(g_btTargetMtx);
                    hasTgt = g_btWorldLock;
                    tgtPos = g_btWorldPos;
                }
                if (rollOk && hasTgt) {
                    ue5::Vec3 s = *startLoc;
                    ue5::Vec3 e = *endLoc;
                    if (std::isfinite(s.x) && std::isfinite(e.x) && std::isfinite(tgtPos.x)) {
                        ue5::Vec3 dir = tgtPos - s;
                        double dLen = dir.Length();
                        if (dLen > 5.0) {
                            double traceLen = std::max(5000.0, (e - s).Length());
                            redirectedEnd = s + dir * (traceLen / dLen);
                            useEnd = &redirectedEnd;
                            didBt = true;
                        }
                    }
                }
            }
            // True 0-spread laser snap along exact camera center ray when No Spread is enabled!
            if (!didBt && C.noSpread) {
                ue5::CamView cv{};
                if (g_cam.Read(cv) && cv.valid) {
                    ue5::Vec3 s = *startLoc;
                    ue5::Vec3 e = *endLoc;
                    if (std::isfinite(s.x) && std::isfinite(e.x)) {
                        double traceLen = std::max(5000.0, (e - s).Length());
                        ue5::Vec3 aimPt = cv.loc + cv.forward * traceLen;
                        ue5::Vec3 dir = (aimPt - s).Normalized();
                        redirectedEnd = s + dir * traceLen;
                        useEnd = &redirectedEnd;
                    }
                }
            }
        }
    }

    ((GataTraceFn)g_gataTraceHook.tramp)(gata, outHits, world, p4Filter, startLoc, useEnd, p7Profile, p8Params);
}

inline bool InstallBulletTrackHook() {
    static const uint8_t kExp[20] = {
        0x40,0x53,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x81,0xEC,0xD8,0x00,0x00,0x00
    };
    return ue5::InstallInlineHook(g_gataTraceHook, ue5::g_base + dz::kRvaGATALineTracePerform, (void*)&HookGataLineTrace, 20, kExp, 20);
}

} // namespace dz_mod
