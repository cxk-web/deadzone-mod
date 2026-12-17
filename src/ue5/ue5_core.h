#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include <atomic>
#include "deadzone_offsets.h"

namespace ue5 {

struct Vec3 {
    double x = 0, y = 0, z = 0;
    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(double s) const { return {x * s, y * s, z * s}; }
    double Length() const { return std::sqrt(x * x + y * y + z * z); }
    Vec3 Normalized() const { double l = Length(); return l > 1e-6 ? Vec3{x / l, y / l, z / l} : Vec3{0, 0, 0}; }
};

struct Vec2 { double x = 0, y = 0; };
struct Rotator { double pitch = 0, yaw = 0, roll = 0; };
struct Quat { double x = 0, y = 0, z = 0, w = 1; };

struct Transform {
    Quat rot;
    Vec3 trans;
    double _pad0 = 0;
    Vec3 scale{1, 1, 1};
    double _pad1 = 0;
};

struct FName {
    int32_t compIdx = 0;
    int32_t number = 0;
};

struct FGameplayTag {
    FName tagName{};
};

struct FPrimaryAssetId {
    FName assetType{};
    FName assetName{};
};

template <typename T>
struct TArray {
    T* data = nullptr;
    int32_t count = 0;
    int32_t max = 0;
};

struct FString {
    wchar_t* data = nullptr;
    int32_t count = 0;
    int32_t max = 0;
};

struct FGameplayTagContainer {
    TArray<FGameplayTag> tags;
    TArray<FGameplayTag> parentTags;
};

// Safe memory probe
inline bool IsValidPtr(uintptr_t p) {
    return p >= 0x10000000ULL && p <= 0x7FFFFFFFFFFFULL && (p & 1) == 0;
}
inline bool CanRead(uintptr_t p, size_t sz = 8) {
    if (!IsValidPtr(p)) return false;
    return !IsBadReadPtr((const void*)p, sz);
}
template <typename T>
inline T SafeRead(uintptr_t addr, T fallback = T{}) {
    if (!CanRead(addr, sizeof(T))) return fallback;
    T out{};
    std::memcpy(&out, (const void*)addr, sizeof(T));
    return out;
}
template <typename T>
inline bool SafeWrite(uintptr_t addr, const T& val) {
    if (!IsValidPtr(addr) || IsBadWritePtr((void*)addr, sizeof(T))) return false;
    std::memcpy((void*)addr, &val, sizeof(T));
    return true;
}

inline uintptr_t g_base = 0;
inline size_t    g_imgSize = 0;

inline bool InitBase() {
    HMODULE hm = GetModuleHandleW(nullptr);
    if (!hm) return false;
    g_base = (uintptr_t)hm;
    auto* dos = (const IMAGE_DOS_HEADER*)g_base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
    auto* nt = (const IMAGE_NT_HEADERS64*)(g_base + dos->e_lfanew);
    g_imgSize = nt->OptionalHeader.SizeOfImage;
    return true;
}

inline std::string GetFName(int32_t compIdx) {
    if (compIdx <= 0 || !g_base) return "None";
    uint32_t blk = (uint32_t)compIdx >> 16;
    uint32_t off = ((uint32_t)compIdx & 0xFFFFu) * 2u;
    if (blk >= 8192) return "";
    uintptr_t blkPtr = SafeRead<uintptr_t>(g_base + dz::kRvaGNamesBlocks + (uintptr_t)blk * 8);
    if (!CanRead(blkPtr + off, 4)) return "";
    uint16_t hdr = SafeRead<uint16_t>(blkPtr + off);
    uint32_t len = hdr >> 6;
    if (len == 0 || len > 256) return "";
    if (hdr & 1) {
        if (!CanRead(blkPtr + off + 2, len * 2)) return "";
        const wchar_t* ws = (const wchar_t*)(blkPtr + off + 2);
        int need = WideCharToMultiByte(CP_UTF8, 0, ws, (int)len, nullptr, 0, nullptr, nullptr);
        if (need <= 0) return "";
        std::string s(need, '\0');
        WideCharToMultiByte(CP_UTF8, 0, ws, (int)len, &s[0], need, nullptr, nullptr);
        return s;
    }
    if (!CanRead(blkPtr + off + 2, len)) return "";
    return std::string((const char*)(blkPtr + off + 2), len);
}

inline FName FindFNameByText(const char* needle) {
    FName out{};
    if (!needle || !needle[0] || !g_base) return out;
    size_t nlen = std::strlen(needle);
    for (uint32_t blk = 0; blk < 256; ++blk) {
        uintptr_t blkPtr = SafeRead<uintptr_t>(g_base + dz::kRvaGNamesBlocks + (uintptr_t)blk * 8);
        if (!CanRead(blkPtr, 64)) break;
        uint32_t off = 0;
        while (off + 2 < 0x20000u) {
            if (!CanRead(blkPtr + off, 2)) break;
            uint16_t hdr = SafeRead<uint16_t>(blkPtr + off);
            uint32_t len = hdr >> 6;
            if (len == 0) break;
            uint32_t byteLen = (hdr & 1) ? (len * 2) : len;
            if (!(hdr & 1) && len == nlen && CanRead(blkPtr + off + 2, len)) {
                if (_strnicmp((const char*)(blkPtr + off + 2), needle, len) == 0) {
                    out.compIdx = (int32_t)((blk << 16) | (off >> 1));
                    out.number = 0;
                    return out;
                }
            }
            off += ((2u + byteLen + 1u) & ~1u);
        }
    }
    return out;
}

inline std::string GetObjName(uintptr_t uobj) {
    if (!CanRead(uobj, 0x28)) return "None";
    return GetFName(SafeRead<int32_t>(uobj + dz::kUObjNameOff));
}

inline uintptr_t GetObjClass(uintptr_t uobj) {
    return CanRead(uobj, 0x28) ? SafeRead<uintptr_t>(uobj + dz::kUObjClassOff) : 0;
}

inline std::string GetClassName(uintptr_t uobj) {
    uintptr_t cls = GetObjClass(uobj);
    return cls ? GetObjName(cls) : "";
}

inline bool IsA(uintptr_t uobj, uintptr_t targetClass) {
    if (!uobj || !targetClass) return false;
    uintptr_t cur = GetObjClass(uobj);
    for (int d = 0; d < 16 && cur; ++d) {
        if (cur == targetClass) return true;
        cur = SafeRead<uintptr_t>(cur + dz::kUStructSuperOff);
    }
    return false;
}

inline std::wstring ReadFStringW(uintptr_t addr) {
    if (!CanRead(addr, 16)) return L"";
    uintptr_t p = SafeRead<uintptr_t>(addr);
    int32_t cnt = SafeRead<int32_t>(addr + 8);
    if (!p || cnt <= 0 || cnt > 512 || !CanRead(p, (size_t)cnt * 2)) return L"";
    std::wstring s((const wchar_t*)p, (size_t)cnt);
    while (!s.empty() && s.back() == L'\0') s.pop_back();
    return s;
}

inline std::string WideToUtf8(const std::wstring& ws) {
    if (ws.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), (int)ws.size(), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return "";
    std::string out(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), (int)ws.size(), &out[0], n, nullptr, nullptr);
    return out;
}

inline std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    if (n <= 0) return L"";
    std::wstring out(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &out[0], n);
    return out;
}

inline std::vector<std::string> ReadTagContainer(uintptr_t addr) {
    std::vector<std::string> out;
    if (!CanRead(addr, 16)) return out;
    uintptr_t p = SafeRead<uintptr_t>(addr);
    int32_t cnt = SafeRead<int32_t>(addr + 8);
    if (!p || cnt <= 0 || cnt > 64 || !CanRead(p, (size_t)cnt * 8)) return out;
    out.reserve(cnt);
    for (int32_t i = 0; i < cnt; ++i) {
        out.push_back(GetFName(SafeRead<int32_t>(p + (uintptr_t)i * 8)));
    }
    return out;
}

// Validate UObject is still live in GUObjectArray (Deadzone Rogue 2: Object* at +0x00)
inline bool IsLiveUObject(uintptr_t uobj) {
    if (!g_base || !CanRead(uobj, 0x28)) return false;
    uintptr_t vt = SafeRead<uintptr_t>(uobj);
    if (vt < g_base || vt >= g_base + g_imgSize) return false;
    int32_t idx = SafeRead<int32_t>(uobj + dz::kUObjIndexOff);
    int32_t numEl = SafeRead<int32_t>(g_base + dz::kRvaGObjects + dz::kGObjectsNumElemsOff);
    if (idx < 0 || idx >= numEl) return false;
    uintptr_t chunks = SafeRead<uintptr_t>(g_base + dz::kRvaGObjects);
    if (!CanRead(chunks, 8)) return false;
    uintptr_t ch = SafeRead<uintptr_t>(chunks + (uintptr_t)(idx >> 16) * 8);
    if (!CanRead(ch, 24)) return false;
    uintptr_t slotObj = SafeRead<uintptr_t>(ch + (uintptr_t)(idx & 0xFFFF) * dz::kFUObjectItemStride + dz::kFUObjectItemObjOff);
    return slotObj == uobj;
}

inline uintptr_t GetGWorld() {
    if (!g_base) return 0;
    uintptr_t w = SafeRead<uintptr_t>(g_base + dz::kRvaGWorld);
    return IsLiveUObject(w) ? w : 0;
}

inline uintptr_t FindObjectByName(const char* name, const char* reqClass = nullptr) {
    if (!g_base || !name) return 0;
    uintptr_t chunks = SafeRead<uintptr_t>(g_base + dz::kRvaGObjects);
    int32_t numEl = SafeRead<int32_t>(g_base + dz::kRvaGObjects + dz::kGObjectsNumElemsOff);
    int32_t numCh = SafeRead<int32_t>(g_base + dz::kRvaGObjects + dz::kGObjectsNumChunksOff);
    if (!chunks || numEl <= 0 || numCh <= 0 || numCh > 128) return 0;
    for (int ci = 0; ci < numCh; ++ci) {
        uintptr_t ch = SafeRead<uintptr_t>(chunks + (uintptr_t)ci * 8);
        if (!CanRead(ch, 24)) continue;
        int cnt = numEl - ci * 65536;
        if (cnt > 65536) cnt = 65536;
        for (int i = 0; i < cnt; ++i) {
            uintptr_t u = SafeRead<uintptr_t>(ch + (uintptr_t)i * dz::kFUObjectItemStride + dz::kFUObjectItemObjOff);
            if (!u || !CanRead(u, 0x28)) continue;
            if (GetObjName(u) == name) {
                if (!reqClass || GetClassName(u) == reqClass) return u;
            }
        }
    }
    return 0;
}

inline uintptr_t FindFunctionOnClass(uintptr_t uclass, const char* funcName) {
    if (!uclass || !funcName) return 0;
    for (uintptr_t cur = uclass; cur && CanRead(cur, 0x60); cur = SafeRead<uintptr_t>(cur + dz::kUStructSuperOff)) {
        uintptr_t child = SafeRead<uintptr_t>(cur + dz::kUStructChildrenOff);
        for (int guard = 0; child && guard < 512 && CanRead(child, 0x30); ++guard) {
            if (GetObjName(child) == funcName) return child;
            child = SafeRead<uintptr_t>(child + dz::kUFieldNextOff);
        }
    }
    return 0;
}

// Runtime FField property offset lookup (verified FField::Name @ +0x20, Next @ +0x18, Offset_Internal @ +0x44)
inline uint32_t FindPropertyOffset(uintptr_t uclass, const char* propName) {
    if (!uclass || !propName) return 0;
    for (uintptr_t cur = uclass; cur && CanRead(cur, 0x60); cur = SafeRead<uintptr_t>(cur + dz::kUStructSuperOff)) {
        uintptr_t prop = SafeRead<uintptr_t>(cur + dz::kUStructChildPropsOff);
        for (int guard = 0; prop && guard < 512 && CanRead(prop, 0x48); ++guard) {
            if (GetFName(SafeRead<int32_t>(prop + 0x20)) == propName) {
                return SafeRead<uint32_t>(prop + 0x44);
            }
            prop = SafeRead<uintptr_t>(prop + 0x18);
        }
    }
    return 0;
}

// Build valid UE5 FWeakObjectPtr { ObjectIndex, SerialNumber } (verified from WeakPtrIsValid @ 0x160C470)
inline bool MakeWeakObjectPtr(uintptr_t uobj, uint32_t& outIdx, uint32_t& outSer) {
    if (!IsLiveUObject(uobj) || !g_base) return false;
    int32_t idx = SafeRead<int32_t>(uobj + dz::kUObjIndexOff);
    uintptr_t chunks = SafeRead<uintptr_t>(g_base + dz::kRvaGObjects);
    if (!chunks || idx < 0) return false;
    uintptr_t ch = SafeRead<uintptr_t>(chunks + (uintptr_t)(idx >> 16) * 8);
    if (!ch) return false;
    uintptr_t item = ch + (uintptr_t)(idx & 0xFFFF) * dz::kFUObjectItemStride;
    if (!CanRead(item, dz::kFUObjectItemStride)) return false;
    uint32_t ser = SafeRead<uint32_t>(item + 0x10);
    if (ser == 0) {
        ser = 1;
        SafeWrite<uint32_t>(item + 0x10, ser);
    }
    outIdx = (uint32_t)idx;
    outSer = ser;
    return true;
}

// Call virtual UObject::ProcessEvent (MUST be invoked on the UE5 Game Thread!)
using ProcessEventFn = void(__fastcall*)(void* obj, void* fn, void* params);
inline void CallProcessEvent(uintptr_t obj, uintptr_t fn, void* params) {
    if (!obj || !fn || !CanRead(obj, 8)) return;
    uintptr_t vt = SafeRead<uintptr_t>(obj);
    uintptr_t pe = CanRead(vt + dz::kVOffProcessEvent, 8) ? SafeRead<uintptr_t>(vt + dz::kVOffProcessEvent) : (g_base + dz::kRvaProcessEventUObj);
    if (pe) ((ProcessEventFn)pe)((void*)obj, (void*)fn, params);
}

// ---- Pure C++ UE5 Camera Projection (Seqlock lock-free snapshot + auto-calibrated aspect) ----
struct CamView {
    Vec3 loc;
    Vec3 forward;
    Vec3 right;
    Vec3 up;
    double tanHalfFov = 1.0;
    double aspectCorrX = 1.0;
    double aspectCorrY = 1.0;
    int screenW = 1920;
    int screenH = 1080;
    bool valid = false;
};

inline std::atomic<double> g_projCorrX{1.0};
inline std::atomic<double> g_projCorrY{1.0};

struct SeqCam {
    std::atomic<uint32_t> seq{0};
    CamView data{};

    void Publish(const CamView& v) {
        uint32_t s = seq.load(std::memory_order_relaxed);
        seq.store(s + 1, std::memory_order_release);
        data = v;
        seq.store(s + 2, std::memory_order_release);
    }
    bool Read(CamView& out) const {
        for (int tries = 0; tries < 8; ++tries) {
            uint32_t s1 = seq.load(std::memory_order_acquire);
            if (s1 & 1) continue;
            CamView tmp = data;
            uint32_t s2 = seq.load(std::memory_order_acquire);
            if (s1 == s2) { out = tmp; return tmp.valid; }
        }
        return false;
    }
};

inline CamView BuildCamView(const Vec3& loc, const Rotator& rot, float fovDeg, int sw, int sh) {
    CamView c{};
    c.loc = loc;
    c.screenW = sw;
    c.screenH = sh;
    constexpr double kDeg2Rad = 3.14159265358979323846 / 180.0;
    double sp = std::sin(rot.pitch * kDeg2Rad), cp = std::cos(rot.pitch * kDeg2Rad);
    double sy = std::sin(rot.yaw   * kDeg2Rad), cy = std::cos(rot.yaw   * kDeg2Rad);
    double sr = std::sin(rot.roll  * kDeg2Rad), cr = std::cos(rot.roll  * kDeg2Rad);

    c.forward = { cp * cy, cp * sy, sp };
    c.right   = { sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp };
    c.up      = { -(cr * sp * cy + sr * sy), cy * sr - cr * sp * sy, cr * cp };
    if (fovDeg < 10.f || fovDeg > 170.f) fovDeg = 90.f;
    c.tanHalfFov = std::tan((double)fovDeg * 0.5 * kDeg2Rad);
    c.aspectCorrX = g_projCorrX.load(std::memory_order_relaxed);
    c.aspectCorrY = g_projCorrY.load(std::memory_order_relaxed);
    c.valid = (sw > 0 && sh > 0);
    return c;
}

inline bool ProjectW2S(const CamView& c, const Vec3& world, float& sx, float& sy, float* outDepth = nullptr) {
    if (!c.valid) return false;
    Vec3 d = world - c.loc;
    double tx = d.x * c.right.x   + d.y * c.right.y   + d.z * c.right.z;
    double ty = d.x * c.up.x      + d.y * c.up.y      + d.z * c.up.z;
    double tz = d.x * c.forward.x + d.y * c.forward.y + d.z * c.forward.z;
    if (outDepth) *outDepth = (float)tz;
    if (tz < 1.0) return false;
    double halfW = c.screenW * 0.5;
    double halfH = c.screenH * 0.5;
    double baseScale = halfW / (tz * c.tanHalfFov);
    sx = (float)(halfW + tx * baseScale * c.aspectCorrX);
    sy = (float)(halfH - ty * baseScale * c.aspectCorrY);
    return true;
}

inline Vec3 RotateByQuat(const Quat& q, const Vec3& v) {
    double tx = 2.0 * (q.y * v.z - q.z * v.y);
    double ty = 2.0 * (q.z * v.x - q.x * v.z);
    double tz = 2.0 * (q.x * v.y - q.y * v.x);
    return {
        v.x + q.w * tx + (q.y * tz - q.z * ty),
        v.y + q.w * ty + (q.z * tx - q.x * tz),
        v.z + q.w * tz + (q.x * ty - q.y * tx)
    };
}

inline bool GetActorLocation(uintptr_t actor, Vec3& out) {
    uintptr_t root = SafeRead<uintptr_t>(actor + dz::kActorRootComp);
    if (!CanRead(root, 0x220)) return false;
    out = SafeRead<Vec3>(root + dz::kSceneCompToWorld + 0x20);
    if (out.x == 0 && out.y == 0 && out.z == 0) {
        out = SafeRead<Vec3>(root + dz::kSceneRelLocation);
    }
    return std::isfinite(out.x) && std::isfinite(out.y) && std::isfinite(out.z);
}

// ---- Direct Native UE5 Helpers (Game Thread Only) ----
inline bool ProjectWorldToScreenNative(uintptr_t pc, const Vec3& world, Vec2& outScreen) {
    if (!g_base || !pc) return false;
    using Fn = uint8_t(__fastcall*)(void*, const Vec3*, Vec2*, uint8_t);
    return ((Fn)(g_base + dz::kRvaProjectWorldToScreen))((void*)pc, &world, &outScreen, 0) != 0;
}

inline void SetActorCollisionNative(uintptr_t actor, bool bEnable) {
    if (!g_base || !actor) return;
    using Fn = void(__fastcall*)(void*, uint8_t);
    ((Fn)(g_base + dz::kRvaActorSetEnableCol))((void*)actor, bEnable ? 1 : 0);
}

inline bool GetActorBoundsNative(uintptr_t actor, bool bOnlyColliding, Vec3& outOrigin, Vec3& outExtent, bool bIncludeChild = true) {
    if (!CanRead(actor, 8)) return false;
    uintptr_t vt = SafeRead<uintptr_t>(actor);
    if (!CanRead(vt + dz::kVOffActorGetBounds, 8)) return false;
    uintptr_t fnAddr = SafeRead<uintptr_t>(vt + dz::kVOffActorGetBounds);
    if (!fnAddr) return false;
    using Fn = void(__fastcall*)(void*, uint8_t, Vec3*, Vec3*, uint8_t);
    ((Fn)fnAddr)((void*)actor, bOnlyColliding ? 1 : 0, &outOrigin, &outExtent, bIncludeChild ? 1 : 0);
    return std::isfinite(outOrigin.x) && std::isfinite(outExtent.x) && std::isfinite(outExtent.z);
}

inline void SetMovementModeNative(uintptr_t mv, uint8_t newMode, uint8_t customMode = 0) {
    if (!CanRead(mv, 8)) return;
    uintptr_t vt = SafeRead<uintptr_t>(mv);
    if (!CanRead(vt + dz::kVOffMoveSetMode, 8)) return;
    uintptr_t fnAddr = SafeRead<uintptr_t>(vt + dz::kVOffMoveSetMode);
    if (!fnAddr) return;
    using Fn = void(__fastcall*)(void*, uint8_t, uint8_t);
    ((Fn)fnAddr)((void*)mv, newMode, customMode);
}

inline bool GetSocketLocationNative(uintptr_t sceneComp, FName socketName, Vec3& outLoc) {
    if (!CanRead(sceneComp, 8)) return false;
    uintptr_t vt = SafeRead<uintptr_t>(sceneComp);
    if (!CanRead(vt + dz::kVOffSceneGetSocketLoc, 8)) return false;
    uintptr_t fnAddr = SafeRead<uintptr_t>(vt + dz::kVOffSceneGetSocketLoc);
    if (!fnAddr) return false;
    // MSVC x64 sret for FVector (24 bytes): Vec3* fn(void* this, Vec3* sret, FName name)
    using Fn = Vec3*(__fastcall*)(void*, Vec3*, FName);
    Vec3 res{};
    ((Fn)fnAddr)((void*)sceneComp, &res, socketName);
    if (!std::isfinite(res.x) || !std::isfinite(res.y) || !std::isfinite(res.z)) return false;
    outLoc = res;
    return true;
}

// ---- Minimal ±1.5GB CodeCave & Safe Inline Hook Manager ----
struct InlineHook {
    uintptr_t target = 0;
    uintptr_t tramp = 0;
    uint8_t   origBytes[32]{};
    size_t    stealLen = 0;
    bool      active = false;
};

inline uintptr_t AllocNearCave(uintptr_t nearAddr, size_t size = 4096) {
    uintptr_t step = 0x10000;
    for (int i = 1; i < 4096; ++i) {
        for (int dir : {1, -1}) {
            uintptr_t cand = (nearAddr & ~0xFFFFULL) + (int64_t)dir * (int64_t)i * (int64_t)step;
            if (cand < 0x10000000ULL) continue;
            void* p = VirtualAlloc((void*)cand, size, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
            if (p) return (uintptr_t)p;
        }
    }
    return 0;
}

inline bool InstallInlineHook(InlineHook& hk, uintptr_t target, void* detour, size_t stealLen,
                              const uint8_t* expectBytes = nullptr, size_t expectLen = 0) {
    if (hk.active || !target || !detour || stealLen < 5 || stealLen > 24) return false;
    if (!CanRead(target, stealLen)) return false;
    uint8_t b0 = *(const uint8_t*)target;
    if (b0 == 0xE9 || b0 == 0xEB || b0 == 0xFF) return false;
    if (expectBytes && expectLen > 0 && std::memcmp((const void*)target, expectBytes, expectLen) != 0) {
        return false;
    }
    uintptr_t cave = AllocNearCave(target, 4096);
    if (!cave) return false;

    std::memcpy(hk.origBytes, (void*)target, stealLen);
    hk.target = target;
    hk.stealLen = stealLen;
    hk.tramp = cave;

    uint8_t* t = (uint8_t*)cave;
    std::memcpy(t, hk.origBytes, stealLen);
    t[stealLen + 0] = 0xFF; t[stealLen + 1] = 0x25;
    *(int32_t*)(t + stealLen + 2) = 0;
    *(uint64_t*)(t + stealLen + 6) = (uint64_t)(target + stealLen);

    uint8_t* r = (uint8_t*)(cave + 0x40);
    r[0] = 0xFF; r[1] = 0x25;
    *(int32_t*)(r + 2) = 0;
    *(uint64_t*)(r + 6) = (uint64_t)detour;

    int64_t rel = (int64_t)(cave + 0x40) - (int64_t)(target + 5);
    if (rel < INT32_MIN || rel > INT32_MAX) {
        VirtualFree((void*)cave, 0, MEM_RELEASE);
        return false;
    }

    DWORD oldProt = 0;
    if (!VirtualProtect((void*)target, stealLen, PAGE_EXECUTE_READWRITE, &oldProt)) {
        VirtualFree((void*)cave, 0, MEM_RELEASE);
        return false;
    }
    uint8_t patch[32];
    std::memset(patch, 0x90, stealLen);
    patch[0] = 0xE9;
    *(int32_t*)(patch + 1) = (int32_t)rel;
    std::memcpy((void*)target, patch, stealLen);
    VirtualProtect((void*)target, stealLen, oldProt, &oldProt);
    FlushInstructionCache(GetCurrentProcess(), (void*)target, stealLen);
    hk.active = true;
    return true;
}

inline void RemoveInlineHook(InlineHook& hk) {
    if (!hk.active || !hk.target) return;
    DWORD oldProt = 0;
    if (VirtualProtect((void*)hk.target, hk.stealLen, PAGE_EXECUTE_READWRITE, &oldProt)) {
        std::memcpy((void*)hk.target, hk.origBytes, hk.stealLen);
        VirtualProtect((void*)hk.target, hk.stealLen, oldProt, &oldProt);
        FlushInstructionCache(GetCurrentProcess(), (void*)hk.target, hk.stealLen);
    }
    hk.active = false;
}

inline void FreeInlineHook(InlineHook& hk) {
    if (hk.tramp) {
        VirtualFree((void*)hk.tramp, 0, MEM_RELEASE);
        hk.tramp = 0;
    }
}

} // namespace ue5
