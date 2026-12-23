// DeadZoneMod — Dark-Glass UE5 Overlay & Mod for Deadzone Rogue 2 Demo
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <share.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <atomic>
#include <string>
#include <thread>
#include <vector>
#include "menu_pages.h"

using namespace dz_mod;

static void OpenExternalUrl(const wchar_t* url) {
    if (!url || !url[0]) return;
    std::wstring u(url);
    std::thread([u]() {
        HMODULE hShell = LoadLibraryW(L"shell32.dll");
        if (!hShell) return;
        using ShellExecWFn = HINSTANCE(WINAPI*)(HWND, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, INT);
        auto fn = (ShellExecWFn)(void*)GetProcAddress(hShell, "ShellExecuteW");
        if (fn) fn(nullptr, L"open", u.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }).detach();
}

static void DrawGitHubIcon(Graphics& g, float cx, float cy, float r, Color col) {
    SolidBrush br(col);
    g.FillEllipse(&br, cx - r * 0.62f, cy - r * 0.56f, r * 1.24f, r * 0.96f);
    PointF earL[3] = { {cx - r * 0.54f, cy - r * 0.24f}, {cx - r * 0.48f, cy - r * 0.84f}, {cx - r * 0.14f, cy - r * 0.50f} };
    PointF earR[3] = { {cx + r * 0.54f, cy - r * 0.24f}, {cx + r * 0.48f, cy - r * 0.84f}, {cx + r * 0.14f, cy - r * 0.50f} };
    g.FillPolygon(&br, earL, 3);
    g.FillPolygon(&br, earR, 3);
    g.FillEllipse(&br, cx - r * 0.42f, cy + r * 0.22f, r * 0.84f, r * 0.68f);
    Pen tail(col, std::max(1.6f, r * 0.19f));
    tail.SetStartCap(LineCapRound);
    tail.SetEndCap(LineCapRound);
    g.DrawBezier(&tail, cx - r * 0.34f, cy + r * 0.58f, cx - r * 0.72f, cy + r * 0.68f,
                 cx - r * 0.78f, cy + r * 0.28f, cx - r * 0.96f, cy + r * 0.30f);
}

static void DrawBugIcon(Graphics& g, float cx, float cy, float r, Color col) {
    Pen pen(col, 1.45f);
    SolidBrush br(col);
    g.DrawEllipse(&pen, cx - r * 0.44f, cy - r * 0.32f, r * 0.88f, r * 0.98f);
    g.FillEllipse(&br,  cx - r * 0.28f, cy - r * 0.68f, r * 0.56f, r * 0.44f);
    g.DrawLine(&pen, cx - r * 0.16f, cy - r * 0.64f, cx - r * 0.44f, cy - r * 0.92f);
    g.DrawLine(&pen, cx + r * 0.16f, cy - r * 0.64f, cx + r * 0.44f, cy - r * 0.92f);
    g.DrawLine(&pen, cx - r * 0.44f, cy - r * 0.10f, cx - r * 0.82f, cy - r * 0.26f);
    g.DrawLine(&pen, cx + r * 0.44f, cy - r * 0.10f, cx + r * 0.82f, cy - r * 0.26f);
    g.DrawLine(&pen, cx - r * 0.46f, cy + r * 0.18f, cx - r * 0.86f, cy + r * 0.18f);
    g.DrawLine(&pen, cx + r * 0.46f, cy + r * 0.18f, cx + r * 0.86f, cy + r * 0.18f);
    g.DrawLine(&pen, cx - r * 0.40f, cy + r * 0.46f, cx - r * 0.78f, cy + r * 0.68f);
    g.DrawLine(&pen, cx + r * 0.40f, cy + r * 0.46f, cx + r * 0.78f, cy + r * 0.68f);
}

static HMODULE g_self = nullptr;
static HWND    g_ov   = nullptr;
static HWND    g_game = nullptr;
static std::atomic<bool> g_running{true};

static FILE* g_logFile = nullptr;
static void LogInit() {
    wchar_t dir[MAX_PATH]{};
    GetTempPathW(MAX_PATH, dir);
    std::wstring p = std::wstring(dir) + L"deadzone";
    CreateDirectoryW(p.c_str(), nullptr);
    p += L"\\DeadZoneMod.log";
    g_logFile = _wfsopen(p.c_str(), L"w", _SH_DENYNO);
}
static void LogMsg(const char* fmt, ...) {
    if (!g_logFile) return;
    va_list ap; va_start(ap, fmt);
    fprintf(g_logFile, "[%lu] ", (unsigned long)GetTickCount());
    vfprintf(g_logFile, fmt, ap);
    fprintf(g_logFile, "\n");
    fflush(g_logFile);
    va_end(ap);
}

static HWND FindDeadZoneWindow() {
    DWORD selfPid = GetCurrentProcessId();
    struct Ctx { DWORD pid; HWND out; } ctx{ selfPid, nullptr };
    EnumWindows([](HWND hw, LPARAM lp) -> BOOL {
        auto* c = (Ctx*)lp;
        if (!IsWindowVisible(hw)) return TRUE;
        DWORD wp = 0; GetWindowThreadProcessId(hw, &wp);
        if (wp != c->pid) return TRUE;
        wchar_t cls[64]{}; GetClassNameW(hw, cls, 64);
        if (wcscmp(cls, L"DeadZoneModOverlay") == 0) return TRUE;
        if (wcscmp(cls, L"UnrealWindow") == 0) { c->out = hw; return FALSE; }
        RECT r{}; GetClientRect(hw, &r);
        if ((r.right - r.left) >= 640 && (r.bottom - r.top) >= 360) c->out = hw;
        return TRUE;
    }, (LPARAM)&ctx);
    return ctx.out;
}

static LRESULT CALLBACK OverlayProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_NCHITTEST) return HTTRANSPARENT;
    if (m == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (m == WM_ERASEBKGND) return 1;
    return DefWindowProcW(h, m, wp, lp);
}

// ---- Dark-Glass Menu Shell (Mouse-Only Interaction) ----
static void DrawMenu(Graphics& g, int w, int h) {
    g_rows.clear();
    g_tooltipText = nullptr;
    g_uiLangRef = C.uiLang;

    float mw = std::min(1040.f, (float)w - 60.f);
    float mh = std::min(900.f,  (float)h - 60.f);
    if (g_menuX < 0.f || g_menuY < 0.f) {
        g_menuX = (w - mw) * 0.5f;
        g_menuY = (h - mh) * 0.5f;
    }
    if (g_menuDragging && g_mdown) {
        g_menuX = (float)g_mx - g_menuDragOffX;
        g_menuY = (float)g_my - g_menuDragOffY;
    } else if (!g_mdown) {
        g_menuDragging = false;
    }
    g_menuX = std::max(8.f, std::min((float)w - mw - 8.f, g_menuX));
    g_menuY = std::max(8.f, std::min((float)h - mh - 8.f, g_menuY));
    float x = g_menuX, y = g_menuY;

    // Outer 8px soft shadow + soft charcoal panel
    FillRound(g, RectF(x - 8, y - 8, mw + 16, mh + 16), 18, Color(125, 0, 0, 0));
    FillRound(g, RectF(x, y, mw, mh), 12, Panel(250));
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, mw - 1, mh - 1), 12, Color(195, 42, 47, 58), 1.f);

    // Top 62px calm graphite header (entire header draggable EXCEPT language pill & links)
    float hh = 62.f;
    LinearGradientBrush grad(PointF(x, y), PointF(x, y + hh), Color(255, 26, 29, 36), Color(255, 20, 23, 29));
    {
        GraphicsPath p; float d = 24.f;
        p.AddArc(x, y, d, d, 180, 90);
        p.AddArc(x + mw - d, y, d, d, 270, 90);
        p.AddLine(x + mw, y + hh, x, y + hh);
        p.CloseFigure();
        g.FillPath(&grad, &p);
    }
    FillRound(g, RectF(x + 1, y + hh - 1, mw - 2, 1), 0.5f, Color(180, 38, 43, 54));
    Text(g, L"DEADZONE MOD", RectF(x + 22, y + 6, 224, 50), TextC(), g_fontB);

    // Free open-source badge + GitHub Repo icon + Bug Report button (excluded from header drag)
    float freeX = x + 250.f, freeY = y + 17.f, freeW = 166.f, freeH = 28.f;
    {
        FillRound(g, RectF(freeX, freeY, freeW, freeH), 14.f, Color(235, 20, 38, 32));
        StrokeRound(g, RectF(freeX + 0.5f, freeY + 0.5f, freeW - 1.f, freeH - 1.f), 14.f, Color(150, 76, 195, 138), 1.f);
        Text(g, T(L"免费开源 · 严禁倒卖", L"免費開源 · 嚴禁倒賣", L"FREE · NO RESALE"),
             RectF(freeX + 4.f, freeY, freeW - 8.f, freeH), Color(255, 118, 214, 166), g_fontXS, true);
    }
    float ghX = freeX + freeW + 10.f, ghY = y + 13.f, ghW = 36.f, ghH = 36.f;
    {
        bool hov = MouseIn(ghX, ghY, ghW, ghH);
        FillRound(g, RectF(ghX, ghY, ghW, ghH), 9.f, hov ? Color(255, 40, 46, 58) : Color(255, 28, 32, 41));
        StrokeRound(g, RectF(ghX + 0.5f, ghY + 0.5f, ghW - 1.f, ghH - 1.f), 9.f,
                    hov ? Accent(190) : Color(145, 48, 54, 68), 1.f);
        DrawGitHubIcon(g, ghX + ghW * 0.5f, ghY + ghH * 0.5f, 9.5f, hov ? ValueC() : TextC());
        if (hov) { g_tooltipText = T(L"打开 GitHub 项目仓库", L"開啟 GitHub 專案倉庫", L"Open GitHub Repository"); g_tooltipX = ghX; g_tooltipY = ghY + ghH + 6.f; }
        if (Clicked(ghX, ghY, ghW, ghH)) OpenExternalUrl(L"https://github.com/cxk-web/deadzone-mod");
    }
    float bugX = ghX + ghW + 8.f, bugY = y + 13.f, bugW = 114.f, bugH = 36.f;
    {
        bool hov = MouseIn(bugX, bugY, bugW, bugH);
        FillRound(g, RectF(bugX, bugY, bugW, bugH), 9.f, hov ? Color(255, 50, 34, 40) : Color(255, 28, 32, 41));
        StrokeRound(g, RectF(bugX + 0.5f, bugY + 0.5f, bugW - 1.f, bugH - 1.f), 9.f,
                    hov ? Color(195, 224, 108, 117) : Color(145, 48, 54, 68), 1.f);
        DrawBugIcon(g, bugX + 18.f, bugY + bugH * 0.5f, 7.2f, hov ? Color(255, 232, 134, 142) : DimC());
        Text(g, T(L"反馈 Bug", L"回報 Bug", L"Report Bug"), RectF(bugX + 28.f, bugY, bugW - 34.f, bugH),
             hov ? Color(255, 240, 184, 190) : TextC(), g_fontXS, true);
        if (hov) { g_tooltipText = T(L"前往 GitHub 意见区提交 Bug 或建议", L"前往 GitHub 意見區提交 Bug 或建議", L"Submit a bug report or feedback on GitHub Issues"); g_tooltipX = bugX; g_tooltipY = bugY + bugH + 6.f; }
        if (Clicked(bugX, bugY, bugW, bugH)) OpenExternalUrl(L"https://github.com/cxk-web/deadzone-mod/issues");
    }

    // Top segmented language capsule: [ 简 | 繁 | EN ]
    float lw = 156.f, lh = 36.f;
    float lx = x + mw - 426.f, ly = y + (hh - lh) * 0.5f;
    {
        FillRound(g, RectF(lx, ly, lw, lh), 9.f, Color(255, 24, 28, 36));
        StrokeRound(g, RectF(lx + 0.5f, ly + 0.5f, lw - 1.f, lh - 1.f), 9.f, Color(145, 48, 54, 68), 1.f);
        static const wchar_t* kLangs[3] = { L"简", L"繁", L"EN" };
        float pad = 3.f, swSeg = (lw - pad * 2.f) / 3.f;
        for (int i = 0; i < 3; ++i) {
            float sxSeg = lx + pad + i * swSeg, sySeg = ly + pad, shSeg = lh - pad * 2.f;
            bool act = (C.uiLang == i), hov = MouseIn(sxSeg, sySeg, swSeg, shSeg);
            if (act)      FillRound(g, RectF(sxSeg, sySeg, swSeg, shSeg), 7.f, Color(255, 34, 52, 82));
            else if (hov) FillRound(g, RectF(sxSeg, sySeg, swSeg, shSeg), 7.f, Color(255, 36, 41, 52));
            Text(g, kLangs[i], RectF(sxSeg, sySeg, swSeg, shSeg),
                 act ? ValueC() : (hov ? TextC() : DimC()),
                 act ? g_fontSB : g_fontS, true);
            if (Clicked(sxSeg, sySeg, swSeg, shSeg)) {
                C.uiLang = i;
                g_uiLangRef = i;
            }
        }
    }

    WorldSnap ws;
    int liveEnemyCnt = 0;
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        ws = g_worldSnap;
        liveEnemyCnt = (int)g_enemySnap.size();
    }
    wchar_t vbuf[64];
    swprintf(vbuf, 64, T(L"v1.1.0 UE5  |  目标 %d", L"v1.1.0 UE5  |  目標 %d", L"v1.1.0 UE5  |  Targets %d"), liveEnemyCnt);
    Text(g, vbuf, RectF(x + mw - 262, y + 6, 238, 50), DimC(), g_fontSB, false, true);

    // Header drag trigger (explicitly excluding GitHub/Bug buttons & language capsule)
    {
        bool inLang = (g_clickX >= lx - 2.f && g_clickX <= lx + lw + 2.f && g_clickY >= ly - 2.f && g_clickY <= ly + lh + 2.f);
        bool inLinks = (g_clickX >= ghX - 2.f && g_clickX <= bugX + bugW + 2.f && g_clickY >= ghY - 2.f && g_clickY <= ghY + ghH + 2.f);
        if (!inLang && !inLinks && g_clickLatch && g_clickX >= x && g_clickX <= x + mw && g_clickY >= y && g_clickY <= y + hh) {
            g_clickLatch = false;
            g_menuDragging = true;
            g_menuDragOffX = (float)g_clickX - g_menuX;
            g_menuDragOffY = (float)g_clickY - g_menuY;
        }
    }

    // ---- 2-Level Navigation (6 Left Categories + 17 Secondary Sub-Tabs) ----
    struct SubDef { const wchar_t* sc; const wchar_t* tc; const wchar_t* en; int pageId; };
    struct CatDef { const wchar_t* sc; const wchar_t* tc; const wchar_t* en; int subCnt; SubDef subs[4]; };
    static const CatDef kNav[6] = {
        { L"透视战斗", L"透視戰鬥", L"Combat", 4, {
            { L"敌人 ESP", L"敵人 ESP", L"Enemy ESP",  PAGE_ESP_ENEMY  },
            { L"枪械 ESP", L"槍械 ESP", L"Weapon ESP", PAGE_ESP_WEAPON },
            { L"自瞄",     L"自瞄",     L"Aimbot",     PAGE_AIM        },
            { L"子弹追踪", L"子彈追蹤", L"Bullet Trk", PAGE_BT         }
        }},
        { L"武器装备", L"武器裝備", L"Loadout", 4, {
            { L"武器调校",     L"武器調校",     L"Weapon",        PAGE_WEAPON   },
            { L"伤害与元素",   L"傷害與元素",   L"Dmg & Element", PAGE_DMG_ELEM },
            { L"奖励系统",     L"獎勵系統",     L"Rewards",       PAGE_REWARDS  },
            { L"装备与枪械库", L"裝備與槍械庫", L"Armory",        PAGE_ARMORY   }
        }},
        { L"敌人管理", L"敵人管理", L"Enemies", 2, {
            { L"敌人属性", L"敵人屬性", L"Attributes", PAGE_ENEMY_ATTR },
            { L"敌人图鉴", L"敵人圖鑑", L"Bot List",   PAGE_ENEMY_SUMM },
            { L"", L"", L"", -1 }, { L"", L"", L"", -1 }
        }},
        { L"玩家状态", L"玩家狀態", L"Player", 2, {
            { L"生存与护盾", L"生存與護盾", L"Survival & Shield", PAGE_PLAYER_SHIELD },
            { L"移动控制",   L"移動控制",   L"Movement",          PAGE_MOVEMENT      },
            { L"", L"", L"", -1 }, { L"", L"", L"", -1 }
        }},
        { L"联机功能", L"連線功能", L"Co-op", 2, {
            { L"玩家列表",   L"玩家列表",   L"Players",      PAGE_COOP_PLAYERS },
            { L"整活与防护", L"整活與防護", L"Fun & Guards", PAGE_COOP_FUN     },
            { L"", L"", L"", -1 }, { L"", L"", L"", -1 }
        }},
        { L"配置颜色", L"設定顏色", L"Config", 2, {
            { L"配置管理", L"設定管理", L"Config",     PAGE_CONFIG },
            { L"ESP 颜色", L"ESP 顏色", L"ESP Colors", PAGE_COLORS },
            { L"", L"", L"", -1 }, { L"", L"", L"", -1 }
        }}
    };

    if (g_mainCat < 0 || g_mainCat >= 6) g_mainCat = 0;
    if (g_catSub[g_mainCat] < 0 || g_catSub[g_mainCat] >= kNav[g_mainCat].subCnt) g_catSub[g_mainCat] = 0;
    g_tab = kNav[g_mainCat].subs[g_catSub[g_mainCat]].pageId;

    // Left Primary Sidebar (158px)
    float sx = x, sy = y + hh, sw = 158.f, sh = mh - hh;
    SolidBrush sb(Color(255, 15, 17, 22));
    g.FillRectangle(&sb, (REAL)(sx + 1), (REAL)sy, (REAL)(sw - 1), (REAL)(sh - 12));
    FillRound(g, RectF(sx + 1, sy, sw - 1, sh - 1), 12, Color(255, 15, 17, 22));
    g.FillRectangle(&sb, (REAL)(sx + sw - 12), (REAL)sy, (REAL)12, (REAL)sh);
    SolidBrush div(Color(160, 35, 40, 51));
    g.FillRectangle(&div, (REAL)(sx + sw), (REAL)sy, (REAL)1, (REAL)sh);

    for (int i = 0; i < 6; ++i) {
        float iy = sy + 18.f + i * 52.f;
        bool act = (g_mainCat == i), hover = MouseIn(sx + 10.f, iy, sw - 20.f, 44.f);
        if (act) {
            FillRound(g, RectF(sx + 10.f, iy, sw - 20.f, 44.f), 8.f, Color(255, 29, 36, 51));
            FillRound(g, RectF(sx + sw - 4.f, iy + 8.f, 3.f, 28.f), 1.5f, Accent(255));
        } else if (hover) {
            FillRound(g, RectF(sx + 10.f, iy, sw - 20.f, 44.f), 8.f, Color(255, 24, 28, 36));
        }
        Text(g, T(kNav[i].sc, kNav[i].tc, kNav[i].en), RectF(sx + 14.f, iy, sw - 28.f, 44.f),
             act ? ValueC() : (hover ? TextC() : DimC()), act ? g_fontSB : g_font, true);
        if (Clicked(sx + 10.f, iy, sw - 20.f, 44.f)) {
            g_mainCat = i;
            g_tab = kNav[g_mainCat].subs[g_catSub[g_mainCat]].pageId;
            g_sel = -1; g_bindAimKey = g_bindBtKey = g_bindRefillKey = g_bindTpKey = false;
            g_colorDragMode = 0; CancelNumericEdit();
        }
    }

    // Sidebar keybind legend
    FillRound(g, RectF(sx + 14, sy + sh - 96, sw - 28, 1), 0.5f, Color(70, 255, 255, 255));
    Text(g, T(L"INSERT 开关", L"INSERT 開關", L"INS  Menu"),   RectF(sx + 14, sy + sh - 84, sw - 20, 22), Color(255, 235, 238, 255), g_fontS);
    Text(g, T(L"END    卸载", L"END    卸載", L"END  Unload"), RectF(sx + 14, sy + sh - 60, sw - 20, 22), Color(255, 235, 238, 255), g_fontS);
    Text(g, T(L"鼠标   点选", L"滑鼠   點選", L"Mouse Click"), RectF(sx + 14, sy + sh - 36, sw - 20, 22), Color(255, 196, 202, 228), g_fontS);

    // Top Horizontal Sub-Tab Bar (46px)
    float subX = x + sw + 1.f, subY = sy, subW = mw - sw - 2.f, subH = 46.f;
    SolidBrush subBg(Color(255, 20, 23, 29));
    g.FillRectangle(&subBg, (REAL)subX, (REAL)subY, (REAL)subW, (REAL)subH);
    FillRound(g, RectF(subX, subY + subH - 1.f, subW, 1.f), 0.5f, Color(160, 35, 40, 51));
    {
        const auto& cat = kNav[g_mainCat];
        float curX = subX + 18.f;
        for (int i = 0; i < cat.subCnt; ++i) {
            const wchar_t* lb = T(cat.subs[i].sc, cat.subs[i].tc, cat.subs[i].en);
            float tw = std::max(106.f, EstTextWidth(lb, 9.2f) + 28.f);
            bool act = (g_catSub[g_mainCat] == i), hov = MouseIn(curX, subY + 4.f, tw, subH - 8.f);
            if (hov && !act) FillRound(g, RectF(curX, subY + 6.f, tw, subH - 12.f), 6.f, Color(255, 30, 34, 43));
            Text(g, lb, RectF(curX, subY, tw, subH - 2.f), act ? TextC() : (hov ? TextC() : DimC()), act ? g_fontSB : g_fontS, true);
            if (act) FillRound(g, RectF(curX + 12.f, subY + subH - 3.f, tw - 24.f, 2.5f), 1.2f, Accent(255));
            if (Clicked(curX, subY, tw, subH)) {
                g_catSub[g_mainCat] = i;
                g_tab = cat.subs[i].pageId;
                g_sel = -1; g_colorDragMode = 0; CancelNumericEdit();
            }
            curX += tw + 10.f;
        }
    }

    // Content Area
    float contentX = subX + 16.f;
    float contentY = subY + subH + 14.f;
    float contentW = subW - 32.f;
    float contentH = mh - hh - subH - 24.f;
    DrawPageContent(g, g_tab, contentX, contentY, contentW, contentH, ws);

    // Floating Toast Banner
    if (g_toastUntil > GetTickCount64() && !g_toastMsg.empty()) {
        float tw = std::max(220.f, EstTextWidth(g_toastMsg, 9.f) + 40.f);
        float tx = x + (mw - tw) * 0.5f, ty = y + mh - 46.f;
        FillRound(g, RectF(tx, ty, tw, 34.f), 17.f, Color(245, 34, 30, 62));
        StrokeRound(g, RectF(tx + 0.5f, ty + 0.5f, tw - 1.f, 33.f), 17.f, ValueC(), 1.3f);
        Text(g, g_toastMsg.c_str(), RectF(tx, ty, tw, 34.f), TextC(), g_fontS, true);
    }

    // Tooltip Bubble
    if (g_tooltipText) {
        float tw = 270.f, th = 58.f;
        float tx = std::min((float)w - tw - 12.f, g_tooltipX);
        float ty = std::max(12.f, std::min((float)h - th - 12.f, g_tooltipY));
        FillRound(g, RectF(tx, ty, tw, th), 8.f, Color(250, 22, 24, 38));
        StrokeRound(g, RectF(tx + 0.5f, ty + 0.5f, tw - 1.f, th - 1.f), 8.f, Accent(220), 1.2f);
        TextWrap(g, g_tooltipText, RectF(tx + 10.f, ty + 8.f, tw - 20.f, th - 16.f), TextC(), g_fontS);
    }
}

// Offscreen pixel cache for zero-lag menu dragging (avoids full GDI+ redraw every drag frame)
static std::vector<uint32_t> g_dragCache;
static int  g_dragCacheW = 0, g_dragCacheH = 0;
static bool g_dragCacheValid = false;

static void RenderFrame() {
    if (!g_ov || !g_game) return;
    RECT cr{}; GetClientRect(g_game, &cr);
    POINT tl{ 0, 0 }; ClientToScreen(g_game, &tl);
    int w = cr.right - cr.left, h = cr.bottom - cr.top;
    if (w <= 0 || h <= 0) return;

    static int s_ovX = -99999, s_ovY = -99999, s_ovW = 0, s_ovH = 0;
    static ULONGLONG s_lastZTick = 0;
    ULONGLONG zNow = GetTickCount64();
    if (tl.x != s_ovX || tl.y != s_ovY || w != s_ovW || h != s_ovH || zNow - s_lastZTick >= 2000) {
        SetWindowPos(g_ov, HWND_TOPMOST, tl.x, tl.y, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
        s_ovX = tl.x; s_ovY = tl.y; s_ovW = w; s_ovH = h; s_lastZTick = zNow;
    }
    if (!EnsureSurface(w, h)) return;
    if (g_bits) memset(g_bits, 0, (size_t)w * (size_t)h * 4);

    Graphics g(g_mdc);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    g.SetCompositingMode(CompositingModeSourceOver);

    // Live camera read directly before ESP projection
    ue5::CamView cam{};
    uintptr_t localPC = g_localPCAtom.load(std::memory_order_relaxed);
    if (!localPC) {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        localPC = g_worldSnap.localPC;
    }
    if (localPC) cam = ReadCameraLive(localPC, w, h);
    if (!cam.valid) g_cam.Read(cam);

    // Render BOTH mutually independent ESP layers (each gated strictly by its own toggle!)
    DrawWeaponESP(g, w, h, cam);
    DrawEnemyESP(g, w, h, cam);

    g.SetSmoothingMode(SmoothingModeAntiAlias);
    DrawCombatVisuals(g, w, h);

    float mw = std::min(1040.f, (float)w - 60.f);
    float mh = std::min(900.f,  (float)h - 60.f);
    int cacheW = (int)mw + 16;
    int cacheH = (int)mh + 16;
    bool useDragBlit = (g_menuOpen && g_menuDragging && g_mdown && g_dragCacheValid &&
                        g_dragCacheW == cacheW && g_dragCacheH == cacheH);
    if (!g_menuOpen || !g_menuDragging || !g_mdown) {
        g_dragCacheValid = false;
    }

    if (g_menuOpen) {
        if (useDragBlit) {
            g_menuX = std::max(8.f, std::min((float)w - mw - 8.f, (float)g_mx - g_menuDragOffX));
            g_menuY = std::max(8.f, std::min((float)h - mh - 8.f, (float)g_my - g_menuDragOffY));
        } else {
            DrawMenu(g, w, h);
        }
    }

    // 64-bit vectorized DIB alpha normalization for UpdateLayeredWindow(ULW_ALPHA)
    if (g_bits) {
        uint64_t* p64 = (uint64_t*)g_bits;
        int totalPx = w * h, n64 = totalPx / 2;
        for (int i = 0; i < n64; ++i) {
            uint64_t v = p64[i];
            if (v == 0) continue;
            if (v & 0x00FFFFFFULL)         v |= 0xFF000000ULL;
            if (v & 0x00FFFFFF00000000ULL) v |= 0xFF00000000000000ULL;
            p64[i] = v;
        }
        if (totalPx & 1) {
            auto* p32 = (uint32_t*)g_bits;
            if (p32[totalPx - 1] & 0x00FFFFFFu) p32[totalPx - 1] |= 0xFF000000u;
        }

        // Capture menu pixels on drag start, or fast-blit cached menu while dragging
        if (g_menuOpen && g_menuDragging && g_mdown) {
            int bx = (int)g_menuX - 8;
            int by = (int)g_menuY - 8;
            int x0 = std::max(0, bx), y0 = std::max(0, by);
            int x1 = std::min(w, bx + cacheW), y1 = std::min(h, by + cacheH);
            auto* fb = reinterpret_cast<uint32_t*>(g_bits);
            if (!useDragBlit) {
                g_dragCache.assign((size_t)cacheW * (size_t)cacheH, 0u);
                g_dragCacheW = cacheW;
                g_dragCacheH = cacheH;
                for (int yy = y0; yy < y1; ++yy) {
                    memcpy(g_dragCache.data() + (size_t)(yy - by) * (size_t)cacheW + (size_t)(x0 - bx),
                           fb + (size_t)yy * (size_t)w + (size_t)x0,
                           (size_t)(x1 - x0) * sizeof(uint32_t));
                }
                g_dragCacheValid = true;
            } else if (x1 > x0 && y1 > y0) {
                for (int yy = y0; yy < y1; ++yy) {
                    const uint32_t* srcRow = g_dragCache.data() + (size_t)(yy - by) * (size_t)cacheW + (size_t)(x0 - bx);
                    uint32_t* dstRow = fb + (size_t)yy * (size_t)w + (size_t)x0;
                    int cnt = x1 - x0;
                    for (int xx = 0; xx < cnt; ++xx) {
                        uint32_t px = srcRow[xx];
                        if (px) dstRow[xx] = px;
                    }
                }
            }
        }
    }

    POINT dst{ tl.x, tl.y };
    SIZE  sz{ w, h };
    POINT src{ 0, 0 };
    BLENDFUNCTION bf{ AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    BOOL ulw = UpdateLayeredWindow(g_ov, nullptr, &dst, &sz, g_mdc, &src, 0, &bf, ULW_ALPHA);
    static bool s_loggedFirstFrame = false;
    if (!s_loggedFirstFrame) {
        s_loggedFirstFrame = true;
        LogMsg("First RenderFrame: game=%p ov=%p size=%dx%d pos=(%ld,%ld) ulw=%d err=%lu",
               (void*)g_game, (void*)g_ov, w, h, tl.x, tl.y, ulw ? 1 : 0, ulw ? 0UL : GetLastError());
    }
}

static DWORD WINAPI WorkerThread(LPVOID) {
    // Singleton guard & hot-reload support
    HANDLE hUnloadEv = CreateEventW(nullptr, TRUE, FALSE, L"Local\\DeadZoneMod_Unload");
    HANDLE hAliveMtx = CreateMutexW(nullptr, TRUE, L"Local\\DeadZoneMod_Alive");
    if (hAliveMtx && GetLastError() == ERROR_ALREADY_EXISTS) {
        if (hUnloadEv) SetEvent(hUnloadEv);
        WaitForSingleObject(hAliveMtx, 2500);
    }
    if (hUnloadEv) ResetEvent(hUnloadEv);

    LogInit();
    LogMsg("DeadZoneMod v1.0.5 starting...");

    // Per-Monitor-V2 DPI awareness on overlay thread
    {
        typedef HANDLE(WINAPI* pfnSetCtx)(HANDLE);
        auto setCtx = (pfnSetCtx)(void*)GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetThreadDpiAwarenessContext");
        if (setCtx) setCtx((HANDLE)-4);
    }

    if (!ue5::InitBase()) {
        LogMsg("InitBase failed");
        if (hAliveMtx) { ReleaseMutex(hAliveMtx); CloseHandle(hAliveMtx); }
        if (hUnloadEv) CloseHandle(hUnloadEv);
        return 0;
    }
    LogMsg("Module base=0x%llX size=0x%llX", (unsigned long long)ue5::g_base, (unsigned long long)ue5::g_imgSize);

    LoadConfig();
    g_uiLangRef = C.uiLang;

    GdiplusStartupInput gsi{};
    GdiplusStartup(&g_gdiplus, &gsi, nullptr);
    InitFonts();

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = OverlayProc;
    wc.hInstance = g_self;
    wc.lpszClassName = L"DeadZoneModOverlay";
    RegisterClassExW(&wc);
    g_ov = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT,
        L"DeadZoneModOverlay", L"", WS_POPUP, 0, 0, 100, 100, nullptr, nullptr, g_self, nullptr);
    ShowWindow(g_ov, SW_SHOWNOACTIVATE);

    bool pcOk  = InstallPCTickHook();
    bool btOk  = InstallBulletTrackHook();
    bool dmgOk = InstallDamageExecHook();
    LogMsg("Hooks installed: OakPCTick=%d BulletTrack=%d DamageExec=%d", pcOk ? 1 : 0, btOk ? 1 : 0, dmgOk ? 1 : 0);

    ULONGLONG lastScanEnemy = 0, lastScanStatic = 0, lastRender = 0, lastCombat = 0, lastStatLog = 0;
    while (g_running) {
        ULONGLONG now = GetTickCount64();

        if (g_ov) {
            MSG msg{};
            while (PeekMessageW(&msg, g_ov, 0, 0, PM_REMOVE)) {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
        }

        if (hUnloadEv && WaitForSingleObject(hUnloadEv, 0) == WAIT_OBJECT_0) {
            LogMsg("Unload event signaled — initiating safe unload");
            g_running = false;
            break;
        }
        SHORT sEnd = GetAsyncKeyState(VK_END);
        int kEnd = (sEnd & 0x8000) != 0;
        if ((kEnd && !g_hotkeyPrev[VK_END]) || ((sEnd & 1) && !kEnd && !g_hotkeyPrev[VK_END])) {
            LogMsg("END pressed — initiating safe unload");
            g_running = false;
            break;
        }
        g_hotkeyPrev[VK_END] = kEnd;

        g_game = FindDeadZoneWindow();
        if (!g_game) { Sleep(100); continue; }

        POINT pt{}; GetCursorPos(&pt);
        RECT wr{}; GetWindowRect(g_ov, &wr);
        g_mx = pt.x - wr.left; g_my = pt.y - wr.top;
        g_mprev = g_mdown;
        SHORT lbtn = GetAsyncKeyState(VK_LBUTTON);
        g_mdown = (lbtn & 0x8000) != 0;
        if (!g_mdown) { g_dragRow = -1; g_colorDragMode = 0; g_menuDragging = false; }

        // INSERT toggle menu
        SHORT sIns = GetAsyncKeyState(VK_INSERT);
        int kIns = (sIns & 0x8000) != 0;
        if ((kIns && !g_hotkeyPrev[VK_INSERT]) || ((sIns & 1) && !kIns && !g_hotkeyPrev[VK_INSERT])) {
            g_menuOpen = !g_menuOpen;
            if (!g_menuOpen) { CommitNumericEdit(); g_menuDragging = false; }
            g_clickLatch = false; g_dragRow = -1;
            memset(g_keyLatch, 0, sizeof(g_keyLatch));
        }
        g_hotkeyPrev[VK_INSERT] = kIns;

        // Global custom hotkeys
        if (C.refillKey > 0 && C.refillKey < 255 && !g_bindRefillKey && !g_bindTpKey && !g_bindAimKey && !g_bindBtKey && !g_editFloatPtr) {
            SHORT sr = GetAsyncKeyState(C.refillKey); int kr = (sr & 0x8000) != 0;
            if ((kr && !g_hotkeyPrev[C.refillKey]) || ((sr & 1) && !kr && !g_hotkeyPrev[C.refillKey])) QueueSimpleJob(JOB_REFILL_AMMO);
            g_hotkeyPrev[C.refillKey] = kr;
        }
        if (C.tpKey > 0 && C.tpKey < 255 && !g_bindTpKey && !g_bindRefillKey && !g_bindAimKey && !g_bindBtKey && !g_editFloatPtr) {
            SHORT st = GetAsyncKeyState(C.tpKey); int kt = (st & 0x8000) != 0;
            if ((kt && !g_hotkeyPrev[C.tpKey]) || ((st & 1) && !kt && !g_hotkeyPrev[C.tpKey])) C.thirdPerson = !C.thirdPerson;
            g_hotkeyPrev[C.tpKey] = kt;
        }

        bool forceRender = false;
        static int s_lastDragMx = -99999, s_lastDragMy = -99999;
        if (g_menuOpen) {
            if (g_colorDragMode != 0 && g_mdown) forceRender = true;
            if (g_menuDragging && g_mdown && (g_mx != s_lastDragMx || g_my != s_lastDragMy)) {
                s_lastDragMx = g_mx; s_lastDragMy = g_my;
                forceRender = true;
            }
            if ((g_bindAimKey || g_bindBtKey || g_bindRefillKey || g_bindTpKey) && !g_mdown) {
                for (int vk = 2; vk < 254; ++vk) {
                    if (vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU || vk == VK_LWIN || vk == VK_RWIN) continue;
                    if (GetAsyncKeyState(vk) & 0x8000) {
                        if (vk != VK_ESCAPE) {
                            int assign = (vk == VK_DELETE || vk == VK_BACK) ? 0 : vk;
                            if (g_bindAimKey && assign) C.aimKey = assign;
                            if (g_bindBtKey  && assign) C.btKey  = assign;
                            if (g_bindRefillKey) C.refillKey = assign;
                            if (g_bindTpKey)     C.tpKey     = assign;
                        }
                        g_bindAimKey = g_bindBtKey = g_bindRefillKey = g_bindTpKey = false;
                        g_hotkeyPrev[vk] = 1;
                        forceRender = true;
                        break;
                    }
                }
            }
            if ((g_mdown && !g_mprev) || ((lbtn & 1) && !g_mdown && !g_mprev)) {
                g_clickLatch = true; g_clickX = g_mx; g_clickY = g_my; forceRender = true;
            }
            if (g_editFloatPtr) {
                auto edge = [&](int vk) {
                    SHORT ks = GetAsyncKeyState(vk); bool nk = (ks & 0x8000) != 0;
                    bool fire = (nk && !g_keyPrev[vk]) || ((ks & 1) && !nk && !g_keyPrev[vk]);
                    g_keyPrev[vk] = nk; return fire;
                };
                for (int d = 0; d <= 9; ++d) {
                    if ((edge('0' + d) || edge(VK_NUMPAD0 + d)) && g_editBuf.size() < 12) { g_editBuf.push_back((char)('0' + d)); ApplyLiveNumericBuf(); forceRender = true; }
                }
                if ((edge(VK_OEM_PERIOD) || edge(VK_DECIMAL)) && g_editBuf.find('.') == std::string::npos && g_editBuf.size() < 12) { g_editBuf.push_back('.'); ApplyLiveNumericBuf(); forceRender = true; }
                if (edge(VK_BACK) && !g_editBuf.empty()) { g_editBuf.pop_back(); ApplyLiveNumericBuf(); forceRender = true; }
                if (edge(VK_RETURN) || edge(VK_ESCAPE)) { CommitNumericEdit(); forceRender = true; }
            }
        }

        // Throttled Actor scanning: Enemies every 50ms, Static Weapon/Coop spots every 300ms
        RECT cr{}; GetClientRect(g_game, &cr);
        int cw = cr.right - cr.left, ch = cr.bottom - cr.top;
        if (cw > 0 && ch > 0 && now - lastScanEnemy >= 50) {
            bool scanStatic = (now - lastScanStatic >= 300);
            lastScanEnemy = now;
            if (scanStatic) lastScanStatic = now;
            ScanWorldActors(cw, ch, scanStatic);
            if (now - lastStatLog >= 3000) {
                lastStatLog = now;
                int nE = 0, nW = 0, nCp = 0, nEq = 0, nAf = 0, nAu = 0, nIt = 0, nPk = 0, nSp = 0, nBt = 0;
                {
                    std::lock_guard<std::mutex> lk(g_snapMtx);
                    nE = (int)g_enemySnap.size(); nW = (int)g_weaponSpotSnap.size(); nCp = (int)g_coopSnap.size();
                    nEq = (int)g_catEquip.size(); nAf = (int)g_catAffixes.size();
                    nAu = (int)g_catAugments.size(); nIt = (int)g_catItems.size();
                    nPk = (int)g_catPerks.size(); nSp = (int)g_catSuperItems.size(); nBt = (int)g_catBots.size();
                }
                LogMsg("Live status: mtTicks=%llu enemies=%d wepSpots=%d coop=%d catalog[equip=%d affix=%d aug=%d item=%d perk=%d super=%d bot=%d]",
                       (unsigned long long)g_mtTickCount.load(), nE, nW, nCp, nEq, nAf, nAu, nIt, nPk, nSp, nBt);
            }
        }

        // Combat assist (~125Hz)
        if (now - lastCombat >= 8) {
            float combatDt = (lastCombat > 0) ? ((float)(now - lastCombat) * 0.001f) : 0.008f;
            lastCombat = now;
            ue5::CamView cam{};
            uintptr_t localPC = g_localPCAtom.load(std::memory_order_relaxed);
            if (localPC && cw > 0 && ch > 0) cam = ReadCameraLive(localPC, cw, ch);
            if (cam.valid || g_cam.Read(cam)) {
                TickAimAssist(cam, combatDt);
                TickBtIndicator(cam);
            }
        }

        ULONGLONG frameInterval = forceRender ? 8 : ((g_menuOpen || C.aimEnabled || C.btEnabled) ? 16 : 22);
        if (now - lastRender >= frameInterval) {
            lastRender = now;
            RenderFrame();
        }
        Sleep((C.aimEnabled && !g_menuOpen) ? 2 : 4);
    }

    // ---- Ordered Safe Unload Sequence ----
    C.espEnemy = C.espWeapon = C.aimEnabled = C.btEnabled = false;
    C.godMode = C.customMaxHpOn = C.customShieldOn = C.infShield = C.customDmgStats = false;
    C.infMag = C.noRecoil = C.noSpread = C.skillNoCD = false;
    C.freezeEnemies = C.oneHitKill = C.autoClearRoom = C.flyMode = C.noclipMode = C.thirdPerson = C.antiAim = false;
    g_wantUnloadRestore.store(true);
    for (int i = 0; i < 20 && !g_unloadRestoreDone.load(); ++i) Sleep(10);
    Sleep(120);

    ue5::RemoveInlineHook(g_pcTickHook);
    ue5::RemoveInlineHook(g_gataTraceHook);
    ue5::RemoveInlineHook(g_dmgExecHook);
    Sleep(120);
    ue5::FreeInlineHook(g_pcTickHook);
    ue5::FreeInlineHook(g_gataTraceHook);
    ue5::FreeInlineHook(g_dmgExecHook);

    if (g_ov) { DestroyWindow(g_ov); g_ov = nullptr; }
    UnregisterClassW(L"DeadZoneModOverlay", g_self);
    ShutdownGdi();
    if (g_gdiplus) { GdiplusShutdown(g_gdiplus); g_gdiplus = 0; }
    LogMsg("Clean unload complete.");
    if (g_logFile) { fclose(g_logFile); g_logFile = nullptr; }
    if (hAliveMtx) { ReleaseMutex(hAliveMtx); CloseHandle(hAliveMtx); }
    if (hUnloadEv) CloseHandle(hUnloadEv);

    FreeLibraryAndExitThread(g_self, 0);
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hMod, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = hMod;
        DisableThreadLibraryCalls(hMod);
        HANDLE th = CreateThread(nullptr, 0, WorkerThread, nullptr, 0, nullptr);
        if (th) CloseHandle(th);
    }
    return TRUE;
}
