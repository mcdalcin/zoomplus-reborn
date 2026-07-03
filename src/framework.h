// framework.h - shared Win32 includes, modern-API fallbacks, small RAII helpers.
#pragma once

#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <shlwapi.h>

#include <cstdint>
#include <string>
#include <vector>
#include <algorithm>

// ---- Modern DWM attributes (may be absent in older mingw headers) ----------
#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif
#ifndef DWMWCP_ROUND
#define DWMWCP_DEFAULT   0
#define DWMWCP_DONOTROUND 1
#define DWMWCP_ROUND     2
#define DWMWCP_ROUNDSMALL 3
#endif
#ifndef DWMWA_BORDER_COLOR
#define DWMWA_BORDER_COLOR 34
#define DWMWA_CAPTION_COLOR 35
#define DWMWA_TEXT_COLOR 36
#endif

// ---- WDA_EXCLUDEFROMCAPTURE (Win10 2004+) ---------------------------------
#ifndef WDA_EXCLUDEFROMCAPTURE
#define WDA_EXCLUDEFROMCAPTURE 0x00000011
#endif

// ---- Per-monitor DPI helpers (dynamically resolved to stay portable) -------
namespace dpi {
    UINT ForWindow(HWND hwnd);          // GetDpiForWindow fallback -> 96
    int  Scale(int value, UINT dpi);    // MulDiv(value, dpi, 96)
}

// ---- Tiny RAII wrappers for GDI objects -----------------------------------
template <class T>
struct GdiHandle {
    T h = nullptr;
    GdiHandle() = default;
    explicit GdiHandle(T v) : h(v) {}
    ~GdiHandle() { if (h) DeleteObject(h); }
    GdiHandle(const GdiHandle&) = delete;
    GdiHandle& operator=(const GdiHandle&) = delete;
    GdiHandle(GdiHandle&& o) noexcept : h(o.h) { o.h = nullptr; }
    GdiHandle& operator=(GdiHandle&& o) noexcept {
        if (this != &o) { if (h) DeleteObject(h); h = o.h; o.h = nullptr; }
        return *this;
    }
    T get() const { return h; }
    T release() { T t = h; h = nullptr; return t; }
    void reset(T v = nullptr) { if (h) DeleteObject(h); h = v; }
    explicit operator bool() const { return h != nullptr; }
};

using ScopedBitmap = GdiHandle<HBITMAP>;
using ScopedBrush  = GdiHandle<HBRUSH>;
using ScopedPen    = GdiHandle<HPEN>;
using ScopedFont   = GdiHandle<HFONT>;

// Selects a GDI object into a DC and restores it on scope exit.
struct SelectScope {
    HDC dc;
    HGDIOBJ old;
    SelectScope(HDC d, HGDIOBJ obj) : dc(d), old(SelectObject(d, obj)) {}
    ~SelectScope() { SelectObject(dc, old); }
};

// A memory DC that owns nothing but the DC itself.
struct MemDC {
    HDC dc;
    explicit MemDC(HDC compatible) : dc(CreateCompatibleDC(compatible)) {}
    ~MemDC() { if (dc) DeleteDC(dc); }
    operator HDC() const { return dc; }
};
