#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <cstdio>
#include <cmath>
#include <string>
#include <vector>
#include <algorithm>
#include "combat_assist.h"

namespace dz_mod {

using namespace Gdiplus;

// ---- Shared UI & Input State ----
inline ULONG_PTR g_gdiplus = 0;
inline HDC       g_mdc = nullptr;
inline HBITMAP   g_dib = nullptr;
inline void*     g_bits = nullptr;
inline int       g_bw = 0, g_bh = 0;

inline FontFamily* g_ff     = nullptr;
inline Font*       g_fontB  = nullptr; // 23.5px Bold
inline Font*       g_font   = nullptr; // 16.5px Bold
inline Font*       g_fontSB = nullptr; // 15.5px Bold
inline Font*       g_fontS  = nullptr; // 14.5px Bold
inline Font*       g_fontXS = nullptr; // 13.0px Bold (ESP tags & compact badges)

inline Bitmap* g_colorSvBmp  = nullptr;
inline float   g_colorSvHue  = -999.f;
inline Bitmap* g_colorHueBmp = nullptr;
inline int     g_colorSelIdx = 0;
inline int     g_colorDragMode = 0; // 0=none, 1=SV, 2=Hue

inline int   g_mx = 0, g_my = 0;
inline bool  g_mdown = false, g_mprev = false;
inline bool  g_clickLatch = false;
inline int   g_clickX = 0, g_clickY = 0;
inline int   g_dragRow = -1;
inline bool  g_keyLatch[256]{};
inline bool  g_keyPrev[256]{};
inline int   g_hotkeyPrev[256]{};

inline bool  g_menuOpen = true;
inline float g_menuX = -1.f, g_menuY = -1.f;
inline bool  g_menuDragging = false;
inline float g_menuDragOffX = 0.f, g_menuDragOffY = 0.f;

inline int   g_mainCat = 0;
inline int   g_catSub[6]{};
inline int   g_tab = 0;
inline int   g_sel = -1;

inline bool  g_bindAimKey = false;
inline bool  g_bindBtKey = false;
inline bool  g_bindRefillKey = false;
inline bool  g_bindTpKey = false;

inline float*      g_editFloatPtr = nullptr;
inline float       g_editLo = 0.f, g_editHi = 9999999.f;
inline std::string g_editBuf;

inline const wchar_t* g_tooltipText = nullptr;
inline float          g_tooltipX = 0.f, g_tooltipY = 0.f;

inline std::wstring g_toastMsg;
inline ULONGLONG    g_toastUntil = 0;

inline void ShowToast(const wchar_t* msg, DWORD ms = 2500) {
    g_toastMsg = msg ? msg : L"";
    g_toastUntil = GetTickCount64() + ms;
}

// ---- Soft Charcoal & Low-Saturation Ice-Slate Palette (Linear / Raycast Eye-Comfort) ----
inline Color Accent(int a = 255) { return Color(a, 0x5B, 0x8D, 0xEF); }
inline Color Panel(int a = 250)  { return Color(a, 0x11, 0x13, 0x18); }
inline Color CardBg(int a = 255) { return Color(a, 0x17, 0x1A, 0x21); }
inline Color TextC(int a = 255)  { return Color(a, 0xE6, 0xEA, 0xF2); }
inline Color DimC(int a = 255)   { return Color(a, 0x9A, 0xA3, 0xB5); }
inline Color ValueC(int a = 255) { return Color(a, 0x8A, 0xB8, 0xF8); }
inline Color SecC(int a = 255)   { return Color(a, 0xA8, 0xB3, 0xC7); }
inline Color RgbColor(int rgb, BYTE a = 255) {
    return Color(a, (BYTE)((rgb >> 16) & 0xFF), (BYTE)((rgb >> 8) & 0xFF), (BYTE)(rgb & 0xFF));
}

inline void DestroySurface() {
    if (g_mdc && g_dib) { SelectObject(g_mdc, GetStockObject(NULL_BRUSH)); DeleteObject(g_dib); }
    if (g_mdc) DeleteDC(g_mdc);
    g_mdc = nullptr; g_dib = nullptr; g_bits = nullptr; g_bw = g_bh = 0;
}

inline bool EnsureSurface(int w, int h) {
    if (w <= 0 || h <= 0) return false;
    if (g_mdc && g_bw == w && g_bh == h) return true;
    DestroySurface();
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    g_mdc = CreateCompatibleDC(nullptr);
    g_dib = CreateDIBSection(g_mdc, &bi, DIB_RGB_COLORS, &g_bits, nullptr, 0);
    if (!g_dib) { DestroySurface(); return false; }
    SelectObject(g_mdc, g_dib);
    g_bw = w; g_bh = h;
    return true;
}

inline void InitFonts() {
    if (g_ff) return;
    g_ff = new FontFamily(L"Microsoft YaHei");
    if (!g_ff->IsAvailable()) { delete g_ff; g_ff = new FontFamily(L"Segoe UI"); }
    g_fontB  = new Font(g_ff, 23.5f, FontStyleBold, UnitPixel);
    g_font   = new Font(g_ff, 16.5f, FontStyleBold, UnitPixel);
    g_fontSB = new Font(g_ff, 15.5f, FontStyleBold, UnitPixel);
    g_fontS  = new Font(g_ff, 14.5f, FontStyleBold, UnitPixel);
    g_fontXS = new Font(g_ff, 13.0f, FontStyleBold, UnitPixel);
}

inline void ShutdownGdi() {
    DestroySurface();
    delete g_colorSvBmp;  g_colorSvBmp = nullptr;
    delete g_colorHueBmp; g_colorHueBmp = nullptr;
    delete g_fontB;  g_fontB = nullptr;
    delete g_font;   g_font = nullptr;
    delete g_fontSB; g_fontSB = nullptr;
    delete g_fontS;  g_fontS = nullptr;
    delete g_fontXS; g_fontXS = nullptr;
    delete g_ff;     g_ff = nullptr;
}

// ---- Drawing Primitives ----
inline void FillRound(Graphics& g, RectF r, float rad, Color c) {
    GraphicsPath p;
    float d = rad * 2.f;
    if (d > r.Width) d = r.Width;
    if (d > r.Height) d = r.Height;
    if (d < 1.f) { SolidBrush b(c); g.FillRectangle(&b, r); return; }
    p.AddArc(r.X, r.Y, d, d, 180, 90);
    p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
    p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
    p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
    p.CloseFigure();
    SolidBrush b(c);
    g.FillPath(&b, &p);
}

inline void StrokeRound(Graphics& g, RectF r, float rad, Color c, float w = 1.f) {
    GraphicsPath p;
    float d = rad * 2.f;
    if (d > r.Width) d = r.Width;
    if (d > r.Height) d = r.Height;
    if (d < 1.f) { Pen pen(c, w); g.DrawRectangle(&pen, r); return; }
    p.AddArc(r.X, r.Y, d, d, 180, 90);
    p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
    p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
    p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
    p.CloseFigure();
    Pen pen(c, w);
    g.DrawPath(&pen, &p);
}

inline void Text(Graphics& g, const wchar_t* s, RectF r, Color c, Font* f, bool center = false, bool right = false) {
    StringFormat sf;
    sf.SetLineAlignment(StringAlignmentCenter);
    sf.SetAlignment(center ? StringAlignmentCenter : (right ? StringAlignmentFar : StringAlignmentNear));
    sf.SetTrimming(StringTrimmingEllipsisCharacter);
    sf.SetFormatFlags(StringFormatFlagsNoWrap);
    SolidBrush b(c);
    g.DrawString(s, -1, f, r, &sf, &b);
}

inline void TextWrap(Graphics& g, const wchar_t* s, RectF r, Color c, Font* f) {
    StringFormat sf;
    sf.SetLineAlignment(StringAlignmentNear);
    sf.SetAlignment(StringAlignmentNear);
    sf.SetTrimming(StringTrimmingEllipsisWord);
    SolidBrush b(c);
    g.DrawString(s, -1, f, r, &sf, &b);
}

inline void TextOutlined(Graphics& g, const wchar_t* s, RectF r, Color c, Font* f, bool center = false, bool right = false) {
    Text(g, s, RectF(r.X + 1.f, r.Y + 1.f, r.Width, r.Height), Color(220, 0, 0, 0), f, center, right);
    Text(g, s, r, c, f, center, right);
}

inline float EstTextWidth(const std::wstring& s, float charPx = 8.2f) {
    float w = 0.f;
    for (wchar_t ch : s) w += (ch > 127) ? (charPx * 1.75f) : charPx;
    return w;
}

// ---- Immediate-mode Widgets ----
struct RowRef { int kind; bool* b; float* f; float lo, hi; };
inline std::vector<RowRef> g_rows;

inline bool MouseIn(float x, float y, float w, float h) {
    return g_mx >= x && g_mx <= x + w && g_my >= y && g_my <= y + h;
}
inline bool Clicked(float x, float y, float w, float h) {
    if (g_clickLatch && g_clickX >= x && g_clickX <= x + w && g_clickY >= y && g_clickY <= y + h) {
        g_clickLatch = false;
        return true;
    }
    return false;
}
inline int RegisterRow(int kind, bool* b, float* f, float lo, float hi) {
    int idx = (int)g_rows.size();
    g_rows.push_back({ kind, b, f, lo, hi });
    return idx;
}

inline void ApplyLiveNumericBuf() {
    if (!g_editFloatPtr || g_editBuf.empty()) return;
    char* endp = nullptr;
    float nv = strtof(g_editBuf.c_str(), &endp);
    if (endp != g_editBuf.c_str() && std::isfinite(nv)) {
        if (nv < g_editLo) nv = g_editLo;
        if (nv > g_editHi) nv = g_editHi;
        *g_editFloatPtr = nv;
    }
}
inline void CommitNumericEdit() {
    ApplyLiveNumericBuf();
    g_editFloatPtr = nullptr;
    g_editBuf.clear();
}
inline void CancelNumericEdit() { g_editFloatPtr = nullptr; g_editBuf.clear(); }

inline std::wstring VkDisplayName(int vk) {
    if (vk <= 0) return T(L"未绑定", L"未綁定", L"None");
    switch (vk) {
        case VK_LBUTTON: return L"LMB";
        case VK_RBUTTON: return L"RMB";
        case VK_MBUTTON: return L"MMB";
        case VK_XBUTTON1: return L"X1";
        case VK_XBUTTON2: return L"X2";
        case VK_SPACE: return L"SPACE";
        case VK_TAB: return L"TAB";
        case VK_CAPITAL: return L"CAPS";
        default: break;
    }
    if (vk >= '0' && vk <= '9') return std::wstring(1, (wchar_t)vk);
    if (vk >= 'A' && vk <= 'Z') return std::wstring(1, (wchar_t)vk);
    if (vk >= VK_F1 && vk <= VK_F12) { wchar_t b[8]; swprintf(b, 8, L"F%d", vk - VK_F1 + 1); return b; }
    wchar_t b[16]; swprintf(b, 16, L"VK_%d", vk); return b;
}

inline void SectionTitle(Graphics& g, float x, float y, float w, const wchar_t* title) {
    Text(g, title, RectF(x + 2.f, y, w - 4.f, 22.f), SecC(), g_fontSB);
    FillRound(g, RectF(x, y + 22.f, w, 1.f), 0.5f, Color(55, 198, 178, 255));
}

inline void Toggle(Graphics& g, float x, float y, float w, const wchar_t* label, bool* v, float h = 36.f) {
    RegisterRow(1, v, nullptr, 0.f, 0.f);
    bool hover = MouseIn(x, y, w, h);
    FillRound(g, RectF(x, y, w, h), 8, hover ? Color(255, 38, 43, 54) : Color(255, 30, 34, 43));
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1, h - 1), 8, hover ? Accent(150) : Color(140, 45, 51, 64), 1.f);
    Text(g, label, RectF(x + 12, y, w - 82, h), TextC(), h >= 35.f ? g_font : g_fontS);
    float sx = x + w - 62.f, sy = y + (h - 22.f) * 0.5f;
    RectF track(sx, sy, 48, 22);
    FillRound(g, track, 11, *v ? Accent(255) : Color(255, 51, 58, 72));
    if (!*v) StrokeRound(g, track, 11, Color(140, 72, 80, 98), 1.f);
    float knob = *v ? sx + 29.f : sx + 3.f;
    SolidBrush kb(Color(255, 238, 242, 248));
    g.FillEllipse(&kb, (REAL)knob, (REAL)(sy + 3), (REAL)16, (REAL)16);
    if (Clicked(x, y, w, h)) { *v = !*v; }
}

inline void Slider(Graphics& g, float x, float y, float w, const wchar_t* label, float* v, float lo, float hi, const wchar_t* fmt, float h = 44.f) {
    int row = RegisterRow(2, nullptr, v, lo, hi);
    bool hover = MouseIn(x, y, w, h);
    FillRound(g, RectF(x, y, w, h), 8, hover ? Color(255, 38, 43, 54) : Color(255, 30, 34, 43));
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1, h - 1), 8, hover ? Accent(150) : Color(140, 45, 51, 64), 1.f);
    Text(g, label, RectF(x + 12, y + 3, w - 110, 20), TextC(), g_fontS);
    wchar_t val[64]; swprintf(val, 64, fmt, *v);
    Text(g, val, RectF(x, y + 3, w - 12, 20), ValueC(), g_fontSB, false, true);
    float ty = y + h - 14.f;
    RectF track(x + 12, ty, w - 24, 6);
    FillRound(g, track, 3.f, Color(255, 51, 58, 72));
    float t = (hi > lo) ? ((*v - lo) / (hi - lo)) : 0.f;
    t = std::max(0.f, std::min(1.f, t));
    if (t > 0.01f) FillRound(g, RectF(x + 12, ty, (w - 24) * t, 6), 3.f, Accent(255));
    SolidBrush kb(Color(255, 238, 242, 248));
    g.FillEllipse(&kb, (REAL)(x + 12 + (w - 24) * t - 6.f), (REAL)(ty - 3.f), (REAL)12, (REAL)12);
    if (Clicked(x, y, w, h) || (MouseIn(x, y, w, h) && g_mdown)) { g_dragRow = row; }
    if (g_dragRow == row && g_mdown) {
        float nt = std::max(0.f, std::min(1.f, (g_mx - (x + 12)) / (w - 24)));
        *v = lo + nt * (hi - lo);
    }
}

inline void SliderReset(Graphics& g, float x, float y, float w, const wchar_t* label, float* v, float lo, float hi, const wchar_t* fmt, float resetVal = 1.f, float h = 44.f) {
    const float bw = 58.f;
    Slider(g, x, y, w - bw - 6.f, label, v, lo, hi, fmt, h);
    float rx = x + w - bw;
    bool hov = MouseIn(rx, y, bw, h);
    FillRound(g, RectF(rx, y, bw, h), 8, hov ? Accent(255) : Color(255, 40, 44, 64));
    StrokeRound(g, RectF(rx + 0.5f, y + 0.5f, bw - 1.f, h - 1.f), 8, hov ? Color(255, 236, 232, 255) : Color(120, 155, 136, 255), hov ? 1.5f : 1.f);
    Text(g, T(L"重置", L"重置", L"Reset"), RectF(rx, y, bw, h), TextC(), g_fontS, true);
    if (Clicked(rx, y, bw, h) && v) { if (g_editFloatPtr == v) CancelNumericEdit(); *v = resetVal; }
}

inline void NumericInputReset(Graphics& g, float x, float y, float w, const wchar_t* label, float* v, float editLo, float editHi, float resetVal = 1.f, const wchar_t* prefix = L"x", float h = 44.f) {
    const float bw = 58.f, cardW = w - bw - 6.f;
    RegisterRow(2, nullptr, v, editLo, std::min(editHi, 100.f));
    bool editing = (g_editFloatPtr == v), hover = MouseIn(x, y, cardW, h);
    FillRound(g, RectF(x, y, cardW, h), 8, editing ? Color(255, 52, 42, 92) : (hover ? Color(255, 40, 44, 62) : Color(255, 30, 33, 46)));
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, cardW - 1.f, h - 1.f), 8, editing ? Color(255, 180, 158, 255) : Color(70, 255, 255, 255), editing ? 1.5f : 1.f);
    Text(g, label, RectF(x + 12.f, y, cardW - 146.f, h), TextC(), g_fontS);
    const float iw = 124.f;
    float ix = x + cardW - iw - 8.f, iy = y + 6.f, ih = h - 12.f;
    bool ihov = MouseIn(ix, iy, iw, ih);
    FillRound(g, RectF(ix, iy, iw, ih), 7.f, editing ? Color(255, 44, 36, 82) : (ihov ? Color(255, 36, 40, 58) : Color(255, 20, 22, 34)));
    StrokeRound(g, RectF(ix + 0.5f, iy + 0.5f, iw - 1.f, ih - 1.f), 7.f, editing ? Accent(255) : (ihov ? ValueC() : Color(120, 150, 175, 210)), editing ? 1.8f : 1.1f);
    wchar_t disp[64];
    if (editing) swprintf(disp, 64, L"%ls%ls_", prefix, ue5::Utf8ToWide(g_editBuf).c_str());
    else if (*v >= 100.f || prefix[0] == 0) swprintf(disp, 64, L"%ls%.0f", prefix, *v);
    else swprintf(disp, 64, L"%ls%.2f", prefix, *v);
    Text(g, disp, RectF(ix + 4.f, iy, iw - 8.f, ih), editing ? TextC() : ValueC(), g_fontSB, true);
    if (Clicked(x, y, cardW, h)) {
        if (editing) CommitNumericEdit();
        else {
            CommitNumericEdit();
            g_editFloatPtr = v; g_editLo = editLo; g_editHi = editHi;
            char tmp[32];
            if (*v >= 100.f || prefix[0] == 0) snprintf(tmp, sizeof(tmp), "%.0f", *v);
            else snprintf(tmp, sizeof(tmp), "%.2f", *v);
            g_editBuf = tmp;
        }
    }
    float bx = x + w - bw;
    bool bhov = MouseIn(bx, y, bw, h);
    FillRound(g, RectF(bx, y, bw, h), 8, bhov ? Accent(255) : Color(255, 40, 44, 64));
    StrokeRound(g, RectF(bx + 0.5f, y + 0.5f, bw - 1.f, h - 1.f), 8, bhov ? Color(255, 236, 232, 255) : Color(120, 155, 136, 255), bhov ? 1.5f : 1.f);
    Text(g, T(L"重置", L"重置", L"Reset"), RectF(bx, y, bw, h), TextC(), g_fontS, true);
    if (Clicked(bx, y, bw, h) && v) { if (g_editFloatPtr == v) CancelNumericEdit(); *v = resetVal; }
}

inline bool Button(Graphics& g, float x, float y, float w, const wchar_t* label, float h = 36.f, bool accent = false) {
    bool fire = false;
    RegisterRow(3, nullptr, nullptr, 0.f, 0.f);
    bool hover = MouseIn(x, y, w, h);
    Color bg = accent ? (hover ? Color(255, 110, 156, 245) : Accent(235)) : (hover ? Color(255, 46, 54, 68) : Color(255, 33, 38, 49));
    FillRound(g, RectF(x, y, w, h), 8, bg);
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1, h - 1), 8, hover ? Accent(190) : Color(145, 52, 59, 74), hover ? 1.2f : 1.f);
    Text(g, label, RectF(x + 6, y, w - 12, h), TextC(), g_fontSB, true);
    if (Clicked(x, y, w, h)) { fire = true; }
    return fire;
}

inline void DisabledButton(Graphics& g, float x, float y, float w, const wchar_t* label, const wchar_t* tip, float h = 36.f) {
    FillRound(g, RectF(x, y, w, h), 8, Color(255, 26, 28, 38));
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1, h - 1), 8, Color(70, 140, 144, 170), 1.f);
    Text(g, label, RectF(x + 8, y, w - 38, h), Color(255, 130, 136, 158), g_fontS, true);
    float bx = x + w - 30.f, by = y + (h - 24.f) * 0.5f;
    bool hov = MouseIn(bx, by, 24.f, 24.f);
    FillRound(g, RectF(bx, by, 24.f, 24.f), 12.f, hov ? Accent(255) : Color(255, 46, 50, 74));
    Text(g, L"?", RectF(bx, by, 24.f, 24.f), TextC(), g_fontS, true);
    if ((hov || MouseIn(x, y, w, h)) && tip) { g_tooltipText = tip; g_tooltipX = bx + 28.f; g_tooltipY = by - 4.f; }
}

inline bool SelectButton(Graphics& g, float x, float y, float w, const wchar_t* label, bool selected, float h = 32.f, Color* badgeCol = nullptr) {
    bool hover = MouseIn(x, y, w, h);
    Color bg = selected ? Color(255, 32, 46, 70) : (hover ? Color(255, 38, 43, 54) : Color(255, 28, 32, 41));
    Color bd = selected ? Accent(190) : (hover ? Color(165, 68, 76, 94) : Color(130, 44, 50, 62));
    FillRound(g, RectF(x, y, w, h), 7, bg);
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1, h - 1), 7, bd, selected ? 1.3f : 1.f);
    if (badgeCol) {
        FillRound(g, RectF(x + 4.f, y + 5.f, 4.f, h - 10.f), 2.f, *badgeCol);
    } else if (selected) {
        FillRound(g, RectF(x + 4.f, y + 5.f, 4.f, h - 10.f), 2.f, Accent(255));
    }
    Text(g, label, RectF(x + 14.f, y, w - 18.f, h), selected ? TextC() : DimC(), selected ? g_fontSB : g_fontS, false);
    return Clicked(x, y, w, h);
}

inline bool ChipButton(Graphics& g, float x, float y, float w, const wchar_t* label, bool active, float h = 28.f) {
    bool hov = MouseIn(x, y, w, h);
    FillRound(g, RectF(x, y, w, h), 6.f, active ? Color(255, 34, 52, 82) : (hov ? Color(255, 38, 43, 54) : Color(255, 28, 32, 41)));
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1.f, h - 1.f), 6.f, active ? Accent(190) : Color(130, 48, 54, 68), active ? 1.2f : 1.f);
    Text(g, label, RectF(x + 2.f, y, w - 4.f, h), active ? ValueC() : DimC(), g_fontXS, true);
    return Clicked(x, y, w, h);
}

inline void SegmentedRow(Graphics& g, float x, float y, float w, const wchar_t* const* items, int count, int* sel, float h = 32.f) {
    float gap = 5.f;
    float bw = (w - gap * (float)(count - 1)) / (float)count;
    for (int i = 0; i < count; ++i) {
        float bx = x + i * (bw + gap);
        bool act = (*sel == i), hov = MouseIn(bx, y, bw, h);
        FillRound(g, RectF(bx, y, bw, h), 7, act ? Color(255, 34, 52, 82) : (hov ? Color(255, 38, 43, 54) : Color(255, 28, 32, 41)));
        StrokeRound(g, RectF(bx + 0.5f, y + 0.5f, bw - 1.f, h - 1.f), 7, act ? Accent(190) : Color(130, 48, 54, 68), act ? 1.2f : 1.f);
        Text(g, items[i], RectF(bx + 2.f, y, bw - 4.f, h), act ? ValueC() : DimC(), g_fontS, true);
        if (Clicked(bx, y, bw, h)) *sel = i;
    }
}

inline void StepperInt(Graphics& g, float x, float y, float w, const wchar_t* label, int* v, int lo, int hi, const wchar_t* fmt = L"%d", float h = 34.f) {
    FillRound(g, RectF(x, y, w, h), 7, Color(255, 30, 33, 46));
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1, h - 1), 7, Color(70, 255, 255, 255), 1.f);
    Text(g, label, RectF(x + 10.f, y, w - 126.f, h), TextC(), g_fontS);
    float b1x = x + w - 114.f, b2x = x + w - 34.f, by = y + 3.f, bh = h - 6.f;
    bool h1 = MouseIn(b1x, by, 28.f, bh), h2 = MouseIn(b2x, by, 28.f, bh);
    FillRound(g, RectF(b1x, by, 28.f, bh), 6, h1 ? Accent(255) : Color(255, 44, 48, 70));
    Text(g, L"-", RectF(b1x, by, 28.f, bh), TextC(), g_fontSB, true);
    if (Clicked(b1x, by, 28.f, bh) && *v > lo) --(*v);
    wchar_t vb[32]; swprintf(vb, 32, fmt, *v);
    Text(g, vb, RectF(b1x + 28.f, y, 52.f, h), ValueC(), g_fontSB, true);
    FillRound(g, RectF(b2x, by, 28.f, bh), 6, h2 ? Accent(255) : Color(255, 44, 48, 70));
    Text(g, L"+", RectF(b2x, by, 28.f, bh), TextC(), g_fontSB, true);
    if (Clicked(b2x, by, 28.f, bh) && *v < hi) ++(*v);
}

inline void DrawHelpBadge(Graphics& g, float bx, float by, const wchar_t* tip) {
    bool hov = MouseIn(bx, by, 24.f, 24.f);
    FillRound(g, RectF(bx, by, 24.f, 24.f), 12.f, hov ? Accent(255) : Color(255, 46, 50, 74));
    StrokeRound(g, RectF(bx + 0.5f, by + 0.5f, 23.f, 23.f), 12.f, hov ? TextC(240) : Color(160, 178, 160, 255), 1.2f);
    Text(g, L"?", RectF(bx, by, 24.f, 24.f), TextC(), g_fontS, true);
    if (hov && tip) { g_tooltipText = tip; g_tooltipX = bx + 28.f; g_tooltipY = by - 4.f; }
}

inline void HotkeyBar(Graphics& g, float x, float y, float w, const wchar_t* label, int vk, bool* binding, float h = 36.f) {
    bool hov = MouseIn(x, y, w, h);
    FillRound(g, RectF(x, y, w, h), 8, *binding ? Color(255, 64, 46, 118) : (hov ? Color(255, 42, 46, 66) : Color(255, 30, 33, 46)));
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1, h - 1), 8, *binding ? Accent(255) : Color(80, 255, 255, 255), *binding ? 1.6f : 1.f);
    Text(g, label, RectF(x + 12.f, y, w - 140.f, h), TextC(), g_fontS);
    std::wstring val = *binding ? T(L"请按键 (DEL清除)...", L"請按鍵 (DEL清除)...", L"Press key...") : VkDisplayName(vk);
    Text(g, val.c_str(), RectF(x + 12.f, y, w - 24.f, h), *binding ? Color(255, 255, 220, 110) : ValueC(), g_fontSB, false, true);
    if (Clicked(x, y, w, h)) *binding = !*binding;
}

// ---- HSV Color Picker Helpers ----
inline void RgbToHsv(int rgb, float& h, float& s, float& v) {
    float r = ((rgb >> 16) & 0xFF) / 255.f, g = ((rgb >> 8) & 0xFF) / 255.f, b = (rgb & 0xFF) / 255.f;
    float mx = std::max(r, std::max(g, b)), mn = std::min(r, std::min(g, b)), d = mx - mn;
    v = mx; s = (mx > 1e-5f) ? (d / mx) : 0.f;
    if (d < 1e-5f) { h = 0.f; return; }
    if (mx == r)      h = 60.f * fmodf((g - b) / d + 6.f, 6.f);
    else if (mx == g) h = 60.f * ((b - r) / d + 2.f);
    else              h = 60.f * ((r - g) / d + 4.f);
    if (h < 0.f) h += 360.f;
    if (h >= 360.f) h -= 360.f;
}

inline int HsvToRgb(float h, float s, float v) {
    h = fmodf(h, 360.f); if (h < 0.f) h += 360.f;
    s = std::max(0.f, std::min(1.f, s)); v = std::max(0.f, std::min(1.f, v));
    float c = v * s, x = c * (1.f - fabsf(fmodf(h / 60.f, 2.f) - 1.f)), m = v - c;
    float r = 0, g = 0, b = 0;
    if (h < 60.f)       { r = c; g = x; }
    else if (h < 120.f) { r = x; g = c; }
    else if (h < 180.f) { g = c; b = x; }
    else if (h < 240.f) { g = x; b = c; }
    else if (h < 300.f) { r = x; b = c; }
    else                { r = c; b = x; }
    int ri = std::max(0, std::min(255, (int)roundf((r + m) * 255.f)));
    int gi = std::max(0, std::min(255, (int)roundf((g + m) * 255.f)));
    int bi = std::max(0, std::min(255, (int)roundf((b + m) * 255.f)));
    return (ri << 16) | (gi << 8) | bi;
}

inline void EnsureColorPickerBitmaps(float hue) {
    if (!g_colorHueBmp) {
        g_colorHueBmp = new Bitmap(180, 1, PixelFormat32bppARGB);
        for (int i = 0; i < 180; ++i) g_colorHueBmp->SetPixel(i, 0, RgbColor(HsvToRgb((float)i * 2.f, 1.f, 1.f), 255));
    }
    if (!g_colorSvBmp) { g_colorSvBmp = new Bitmap(140, 100, PixelFormat32bppARGB); g_colorSvHue = -999.f; }
    if (fabsf(hue - g_colorSvHue) > 0.25f) {
        g_colorSvHue = hue;
        BitmapData bd{}; Rect rc(0, 0, 140, 100);
        if (g_colorSvBmp->LockBits(&rc, ImageLockModeWrite, PixelFormat32bppARGB, &bd) == Ok) {
            for (int yy = 0; yy < 100; ++yy) {
                float vv = 1.f - (float)yy / 99.f;
                UINT* row = (UINT*)((BYTE*)bd.Scan0 + yy * bd.Stride);
                for (int xx = 0; xx < 140; ++xx) row[xx] = 0xFF000000u | (UINT)HsvToRgb(hue, (float)xx / 139.f, vv);
            }
            g_colorSvBmp->UnlockBits(&bd);
        }
    }
}

// =========================================================================
// 2 MUTUALLY INDEPENDENT ESP RENDERERS (Zero per-entity GDI+ allocations!)
// =========================================================================

// ---- 1. Enemy ESP (Strictly gated by C.espEnemy; independent of Weapon ESP) ----
inline void DrawEnemyESP(Graphics& g, int w, int h, const ue5::CamView& cam) {
    if (!C.espEnemy) return;
    std::vector<EnemySnap> snap;
    if (cam.valid) {
        RefreshEnemiesForFrame(snap, cam.loc);
    } else {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        snap = g_enemySnap;
    }

    // Dynamic Island (top center)
    if (C.espIsland) {
        int liveCnt = (int)snap.size();
        wchar_t txt[64];
        swprintf(txt, 64, T(L"场上敌人 %d", L"場上敵人 %d", L"Enemies %d"), liveCnt);
        float iw = std::max(190.f, EstTextWidth(txt, 9.5f) + 60.f), ih = 42.f;
        float ix = (w - iw) * 0.5f, iy = 14.f;
        FillRound(g, RectF(ix - 3, iy - 3, iw + 6, ih + 6), 22, Color(140, 0, 0, 0));
        FillRound(g, RectF(ix, iy, iw, ih), 20, Color(248, 14, 15, 22));
        StrokeRound(g, RectF(ix + 0.5f, iy + 0.5f, iw - 1, ih - 1), 20, Accent(210), 1.4f);
        SolidBrush dot(ValueC());
        g.FillEllipse(&dot, (REAL)(ix + 16), (REAL)(iy + ih * 0.5f - 4.5f), (REAL)9, (REAL)9);
        TextOutlined(g, txt, RectF(ix + 16.f, iy, iw - 24.f, ih), TextC(), g_fontB, true);
    }

    if (!cam.valid || snap.empty()) return;
    g.SetSmoothingMode(SmoothingModeHighSpeed);

    // Pre-allocated GDI+ objects (zero per-entity heap churn)
    Pen penBox(RgbColor(C.colEnemyBox, 240), 1.7f);
    Pen penVis(RgbColor(C.colEnemyVis, 240), 1.7f);
    Pen penOcc(RgbColor(C.colEnemyOcc, 240), 1.7f);
    Pen penOutline(Color(210, 0, 0, 0), 3.2f);
    Pen penRay(RgbColor(C.colEnemyRays, 200), 1.5f);
    SolidBrush brHead(RgbColor(C.colEnemyHead, 255));
    SolidBrush brHeadOut(Color(230, 0, 0, 0));
    SolidBrush brName(RgbColor(C.colEnemyName, 255));
    SolidBrush brBoss(Color(255, 255, 196, 72));
    SolidBrush brShadow(Color(220, 0, 0, 0));
    SolidBrush brBarBg(Color(205, 12, 14, 20));
    SolidBrush brHpFill(RgbColor(C.colEnemyHpBar, 255));
    SolidBrush brHpLow(Color(255, 255, 85, 85));
    SolidBrush brShFill(RgbColor(C.colEnemyShBar, 255));

    StringFormat sfCenter;
    sfCenter.SetAlignment(StringAlignmentCenter);
    sfCenter.SetLineAlignment(StringAlignmentCenter);
    sfCenter.SetFormatFlags(StringFormatFlagsNoWrap);

    float rayOx = w * 0.5f;
    float rayOy = C.espIsland ? 56.f : 10.f;

    static const int kEdges[12][2] = {
        {0,1},{1,3},{3,2},{2,0}, {4,5},{5,7},{7,6},{6,4}, {0,4},{1,5},{2,6},{3,7}
    };

    for (const auto& e : snap) {
        if (e.distM > C.espEnemyMaxDist) continue;

        PointF c2d[8];
        bool cOk[8];
        int okCnt = 0;
        float minX = 1e9f, minY = 1e9f, maxX = -1e9f, maxY = -1e9f;

        for (int ci = 0; ci < 8; ++ci) {
            ue5::Vec3 local{
                (ci & 1) ? e.boxExtent.x : -e.boxExtent.x,
                (ci & 2) ? e.boxExtent.y : -e.boxExtent.y,
                (ci & 4) ? e.boxExtent.z : -e.boxExtent.z
            };
            ue5::Vec3 wp = e.boxCenter + ue5::RotateByQuat(e.boxRot, local);
            float sx = 0.f, sy = 0.f;
            cOk[ci] = ue5::ProjectW2S(cam, wp, sx, sy);
            c2d[ci] = PointF(sx, sy);
            if (cOk[ci]) {
                ++okCnt;
                if (sx < minX) minX = sx;
                if (sx > maxX) maxX = sx;
                if (sy < minY) minY = sy;
                if (sy > maxY) maxY = sy;
            }
        }

        float hx = 0.f, hy = 0.f;
        bool headOk = ue5::ProjectW2S(cam, e.headPos, hx, hy);
        if (headOk) {
            float hPad = std::max(4.f, std::min(16.f, 200.f / std::max(3.f, e.distM)));
            if (hx - hPad < minX) minX = hx - hPad;
            if (hx + hPad > maxX) maxX = hx + hPad;
            if (hy - hPad < minY) minY = hy - hPad;
            if (hy + hPad > maxY) maxY = hy + hPad;
        }
        if (okCnt < 2 && !headOk) continue;
        if (maxX < -60.f || minX > (float)w + 60.f || maxY < -60.f || minY > (float)h + 60.f) continue;

        float bw = std::max(8.f, maxX - minX);
        float bh = std::max(8.f, maxY - minY);
        Pen* usePen = C.espVisCheck ? (e.visible ? &penVis : &penOcc) : &penBox;

        if (C.espRays && headOk) {
            g.DrawLine(&penRay, (REAL)rayOx, (REAL)rayOy, (REAL)hx, (REAL)hy);
        }

        if (C.espBox3D && okCnt == 8) {
            for (int ei = 0; ei < 12; ++ei) {
                const PointF& a = c2d[kEdges[ei][0]];
                const PointF& b = c2d[kEdges[ei][1]];
                g.DrawLine(&penOutline, a, b);
                g.DrawLine(usePen, a, b);
            }
        }

        if (C.espBox2D) {
            g.DrawRectangle(&penOutline, minX, minY, bw, bh);
            g.DrawRectangle(usePen, minX, minY, bw, bh);
        }

        if (C.espHeadDot && headOk) {
            float hr = std::max(2.5f, std::min(6.5f, 90.f / std::max(4.f, e.distM)));
            g.FillEllipse(&brHeadOut, hx - hr - 1.f, hy - hr - 1.f, (hr + 1.f) * 2.f, (hr + 1.f) * 2.f);
            g.FillEllipse(&brHead, hx - hr, hy - hr, hr * 2.f, hr * 2.f);
        }

        // Adaptive HP Bar + Shield Bar
        float hpFrac = (e.maxHp > 0.01f) ? std::max(0.f, std::min(1.f, e.hp / e.maxHp)) : 0.f;
        float shFrac = (e.maxShield > 0.5f) ? std::max(0.f, std::min(1.f, e.shield / e.maxShield)) : 0.f;
        bool drawSh = C.espShieldBar && (e.maxShield > 0.5f);
        float extraBotY = 0.f;

        if (C.espHpBar || drawSh) {
            if (C.espBox3D) {
                float barW = std::max(30.f, std::min(94.f, bw));
                float barX = (minX + maxX - barW) * 0.5f;
                float barY = maxY + 4.f;
                if (C.espHpBar) {
                    g.FillRectangle(&brBarBg, barX - 1.f, barY - 1.f, barW + 2.f, 6.f);
                    if (hpFrac > 0.005f) g.FillRectangle(hpFrac > 0.35f ? &brHpFill : &brHpLow, barX, barY, barW * hpFrac, 4.f);
                    barY += 7.f; extraBotY += 8.f;
                }
                if (drawSh) {
                    g.FillRectangle(&brBarBg, barX - 1.f, barY - 1.f, barW + 2.f, 5.f);
                    if (shFrac > 0.005f) g.FillRectangle(&brShFill, barX, barY, barW * shFrac, 3.f);
                    extraBotY += 7.f;
                }
            } else {
                float barH = std::max(14.f, bh);
                float barX = minX - 7.f;
                if (C.espHpBar) {
                    g.FillRectangle(&brBarBg, barX - 1.f, minY - 1.f, 6.f, barH + 2.f);
                    float fh = barH * hpFrac;
                    if (fh > 0.5f) g.FillRectangle(hpFrac > 0.35f ? &brHpFill : &brHpLow, barX, minY + (barH - fh), 4.f, fh);
                    barX -= 6.f;
                }
                if (drawSh) {
                    g.FillRectangle(&brBarBg, barX - 1.f, minY - 1.f, 5.f, barH + 2.f);
                    float fh = barH * shFrac;
                    if (fh > 0.5f) g.FillRectangle(&brShFill, barX, minY + (barH - fh), 3.f, fh);
                }
            }
        }

        float cx = (minX + maxX) * 0.5f;
        if (C.espName) {
            RectF tr(cx - 105.f, minY - 18.f, 210.f, 16.f);
            g.DrawString(e.label.c_str(), -1, g_fontXS, RectF(tr.X + 1.f, tr.Y + 1.f, tr.Width, tr.Height), &sfCenter, &brShadow);
            g.DrawString(e.label.c_str(), -1, g_fontXS, tr, &sfCenter, e.isBoss ? &brBoss : &brName);
        }

        if (C.espHpText || C.espDist) {
            wchar_t bot[96]{};
            if (C.espHpText && C.espDist) {
                if (e.maxShield > 0.5f)
                    swprintf(bot, 96, L"%.0f+%.0f  %.0fm", e.hp, e.shield, e.distM);
                else
                    swprintf(bot, 96, L"%.0f/%.0f  %.0fm", e.hp, e.maxHp, e.distM);
            } else if (C.espHpText) {
                if (e.maxShield > 0.5f)
                    swprintf(bot, 96, L"HP %.0f | SH %.0f", e.hp, e.shield);
                else
                    swprintf(bot, 96, L"%.0f/%.0f HP", e.hp, e.maxHp);
            } else {
                swprintf(bot, 96, L"%.0fm", e.distM);
            }
            float botY = maxY + 3.f + extraBotY;
            RectF tr(cx - 105.f, botY, 210.f, 16.f);
            g.DrawString(bot, -1, g_fontXS, RectF(tr.X + 1.f, tr.Y + 1.f, tr.Width, tr.Height), &sfCenter, &brShadow);
            g.DrawString(bot, -1, g_fontXS, tr, &sfCenter, &brName);
        }
    }
}

// ---- 2. Weapon ESP (Strictly gated by C.espWeapon; 100% independent of Enemy ESP!) ----
inline void DrawWeaponESP(Graphics& g, int w, int h, const ue5::CamView& cam) {
    if (!C.espWeapon || !cam.valid) return;
    std::vector<WeaponSpotSnap> snap;
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        snap = g_weaponSpotSnap;
    }
    if (snap.empty()) return;

    g.SetSmoothingMode(SmoothingModeHighSpeed);
    SolidBrush brPill(Color(198, 14, 16, 24));
    SolidBrush brShadow(Color(220, 0, 0, 0));
    SolidBrush brText(RgbColor(C.colWepText, 255));
    SolidBrush brBox(RgbColor(C.colWepBox, 255));
    SolidBrush brFab(RgbColor(C.colWepFab, 255));
    Pen penBox(RgbColor(C.colWepBox, 235), 1.5f);
    Pen penFab(RgbColor(C.colWepFab, 235), 1.5f);
    Pen penRay(RgbColor(C.colWepRays, 185), 1.3f);

    // Pre-allocated 6-rarity brushes & pens (zero per-item allocation)
    SolidBrush brRar[7] = {
        SolidBrush(RgbColor(DefaultRarityRgb(0), 255)), SolidBrush(RgbColor(DefaultRarityRgb(1), 255)),
        SolidBrush(RgbColor(DefaultRarityRgb(2), 255)), SolidBrush(RgbColor(DefaultRarityRgb(3), 255)),
        SolidBrush(RgbColor(DefaultRarityRgb(4), 255)), SolidBrush(RgbColor(DefaultRarityRgb(5), 255)),
        SolidBrush(RgbColor(DefaultRarityRgb(6), 255))
    };
    Pen penRar[7] = {
        Pen(RgbColor(DefaultRarityRgb(0), 235), 1.5f), Pen(RgbColor(DefaultRarityRgb(1), 235), 1.5f),
        Pen(RgbColor(DefaultRarityRgb(2), 235), 1.5f), Pen(RgbColor(DefaultRarityRgb(3), 235), 1.5f),
        Pen(RgbColor(DefaultRarityRgb(4), 235), 1.5f), Pen(RgbColor(DefaultRarityRgb(5), 235), 1.5f),
        Pen(RgbColor(DefaultRarityRgb(6), 235), 1.5f)
    };

    StringFormat sfCenter;
    sfCenter.SetAlignment(StringAlignmentCenter);
    sfCenter.SetLineAlignment(StringAlignmentCenter);
    sfCenter.SetFormatFlags(StringFormatFlagsNoWrap);

    float rayOx = w * 0.5f, rayOy = (float)h - 14.f;

    for (const auto& s : snap) {
        if (s.distM > C.espWepMaxDist) continue;
        if (s.kind == WSK_DROP) {
            if (!C.espWepShowDrops) continue;
            if (s.rarity < C.espWepMinRarity) continue;
            if (s.gunCat >= 0 && s.gunCat < GCAT_COUNT && !C.espWepCat[s.gunCat]) continue;
        } else if (s.kind == WSK_BUNDLE     && !C.espWepShowBundle) continue;
          else if (s.kind == WSK_FABRICATOR && !C.espWepShowFab)    continue;
          else if (s.kind == WSK_CRATE      && !C.espWepShowCrate)  continue;

        float sx = 0.f, sy = 0.f;
        if (!ue5::ProjectW2S(cam, s.pos, sx, sy)) continue;
        if (sx < -80.f || sx > (float)w + 80.f || sy < -40.f || sy > (float)h + 40.f) continue;

        int rIdx = std::max(1, std::min(6, s.rarity));
        SolidBrush* dotBr = &brBox;
        Pen* rimPen = &penBox;
        if (s.kind == WSK_DROP) { dotBr = &brRar[rIdx]; rimPen = &penRar[rIdx]; }
        else if (s.kind == WSK_FABRICATOR) { dotBr = &brFab; rimPen = &penFab; }

        if (C.espWepRays) {
            g.DrawLine(&penRay, (REAL)rayOx, (REAL)rayOy, (REAL)sx, (REAL)sy);
        }

        if (C.espWepBox) {
            PointF dia[4] = { {sx, sy - 6.f}, {sx + 6.f, sy}, {sx, sy + 6.f}, {sx - 6.f, sy} };
            g.FillPolygon(dotBr, dia, 4);
            g.DrawRectangle(rimPen, sx - 12.f, sy - 12.f, 24.f, 24.f);
        } else {
            PointF dia[4] = { {sx, sy - 5.f}, {sx + 5.f, sy}, {sx, sy + 5.f}, {sx - 5.f, sy} };
            g.FillPolygon(dotBr, dia, 4);
        }

        std::wstring line;
        if (C.espWepName) line += s.label;
        if (C.espWepStats && !s.detail.empty()) {
            if (!line.empty()) line += L" ";
            line += s.detail;
        }
        if (C.espWepDist) {
            wchar_t db[24]; swprintf(db, 24, L" %.0fm", s.distM);
            line += db;
        }
        if (line.empty()) continue;

        float pw = std::max(78.f, EstTextWidth(line, 7.6f) + 16.f);
        float px = sx - pw * 0.5f, py = sy - 30.f;
        g.FillRectangle(&brPill, px, py, pw, 20.f);
        g.DrawRectangle(rimPen, px, py, pw, 20.f);
        RectF tr(px, py, pw, 20.f);
        g.DrawString(line.c_str(), -1, g_fontXS, RectF(tr.X + 1.f, tr.Y + 1.f, tr.Width, tr.Height), &sfCenter, &brShadow);
        g.DrawString(line.c_str(), -1, g_fontXS, tr, &sfCenter, s.kind == WSK_DROP ? dotBr : &brText);
    }
}

// ---- Aim & Silent Bullet Tracking Visuals ----
inline void DrawCombatVisuals(Graphics& g, int w, int h) {
    float cx = w * 0.5f, cy = h * 0.5f;
    if (C.aimEnabled) {
        if (C.aimDrawFov) {
            Pen p(RgbColor(C.colAimFov, 185), 1.4f);
            g.DrawEllipse(&p, cx - C.aimFov, cy - C.aimFov, C.aimFov * 2.f, C.aimFov * 2.f);
        }
        if (C.aimDrawLine && g_aimHasLock) {
            Pen p(RgbColor(C.colAimLine, 225), 1.6f);
            g.DrawLine(&p, cx, cy, g_aimLockX, g_aimLockY);
            SolidBrush dot(RgbColor(C.colAimLine, 255));
            g.FillEllipse(&dot, g_aimLockX - 3.5f, g_aimLockY - 3.5f, 7.f, 7.f);
        }
    }
    if (C.btEnabled) {
        if (C.btDrawFov) {
            Pen p(RgbColor(C.colBtFov, 185), 1.4f);
            g.DrawEllipse(&p, cx - C.btFov, cy - C.btFov, C.btFov * 2.f, C.btFov * 2.f);
        }
        if (C.btDrawLine && g_btHasLock) {
            Pen p(RgbColor(C.colBtLine, 225), 1.6f);
            g.DrawLine(&p, cx, cy, g_btLockX, g_btLockY);
            SolidBrush dot(RgbColor(C.colBtLine, 255));
            g.FillEllipse(&dot, g_btLockX - 3.5f, g_btLockY - 3.5f, 7.f, 7.f);
        }
    }
}

} // namespace dz_mod
