#include "Theme.h"

// dpi:: helpers declared in framework.h ------------------------------------
namespace dpi {
UINT ForWindow(HWND hwnd) {
    using Fn = UINT(WINAPI*)(HWND);
    static Fn p = reinterpret_cast<Fn>(
        GetProcAddress(GetModuleHandleW(L"user32"), "GetDpiForWindow"));
    if (p) { UINT d = p(hwnd); if (d) return d; }
    HDC dc = GetDC(hwnd);
    UINT d = dc ? (UINT)GetDeviceCaps(dc, LOGPIXELSX) : 96;
    if (dc) ReleaseDC(hwnd, dc);
    return d ? d : 96;
}
int Scale(int value, UINT d) { return MulDiv(value, (int)d, 96); }
} // namespace dpi

namespace theme {

bool IsSystemDark() {
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        0, KEY_READ, &k) != ERROR_SUCCESS)
        return false;
    DWORD v = 1, sz = sizeof(v), type = 0;
    RegQueryValueExW(k, L"AppsUseLightTheme", nullptr, &type,
                     reinterpret_cast<BYTE*>(&v), &sz);
    RegCloseKey(k);
    return v == 0;
}

void EnableAppDarkMode(bool dark) {
    HMODULE ux = LoadLibraryExW(L"uxtheme.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!ux) return;                                     // kept loaded intentionally
    using SetPreferredAppModeFn = int(WINAPI*)(int);
    using FlushMenuThemesFn = void(WINAPI*)();
    auto setMode = reinterpret_cast<SetPreferredAppModeFn>(GetProcAddress(ux, MAKEINTRESOURCEA(135)));
    auto flush   = reinterpret_cast<FlushMenuThemesFn>(GetProcAddress(ux, MAKEINTRESOURCEA(136)));
    if (setMode) setMode(dark ? 2 : 3);                  // 2=ForceDark, 3=ForceLight
    if (flush) flush();
}

void ApplyWindowChrome(HWND hwnd, bool dark) {
    BOOL d = dark ? TRUE : FALSE;
    DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &d, sizeof(d));
    DWORD corner = DWMWCP_ROUND;
    DwmSetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE, &corner, sizeof(corner));
}

void ThemeChild(HWND hwnd, bool dark) {
    HMODULE ux = GetModuleHandleW(L"uxtheme.dll");
    if (ux) {
        using AllowDarkFn = BOOL(WINAPI*)(HWND, BOOL);
        auto allow = reinterpret_cast<AllowDarkFn>(GetProcAddress(ux, MAKEINTRESOURCEA(133)));
        if (allow) allow(hwnd, dark ? TRUE : FALSE);
    }
    SetWindowTheme(hwnd, dark ? L"DarkMode_Explorer" : nullptr, nullptr);
}

void InitDarkDialog(HWND dlg, bool dark) {
    ApplyWindowChrome(dlg, dark);
    if (!dark) return;
    for (HWND c = GetWindow(dlg, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) {
        wchar_t cls[48]; GetClassNameW(c, cls, 48);
        if (!lstrcmpiW(cls, L"Edit") || !lstrcmpiW(cls, L"ComboBox"))
            SetWindowTheme(c, L"DarkMode_CFD", nullptr);
        else
            SetWindowTheme(c, L"DarkMode_Explorer", nullptr);
    }
}

HBRUSH OnCtlColor(UINT msg, HDC hdc, bool dark) {
    if (!dark) return nullptr;
    static HBRUSH bg  = CreateSolidBrush(Surface(true));
    static HBRUSH alt = CreateSolidBrush(SurfaceAlt(true));
    bool edit = (msg == WM_CTLCOLOREDIT || msg == WM_CTLCOLORLISTBOX);
    SetBkColor(hdc, edit ? SurfaceAlt(true) : Surface(true));
    SetTextColor(hdc, Text(true));
    return edit ? alt : bg;
}

COLORREF Bg(bool d)         { return d ? RGB(28, 28, 30)    : RGB(243, 243, 243); }
COLORREF Surface(bool d)    { return d ? RGB(40, 40, 44)    : RGB(240, 240, 240); }
COLORREF SurfaceAlt(bool d) { return d ? RGB(52, 52, 57)    : RGB(255, 255, 255); }
COLORREF Text(bool d)       { return d ? RGB(233, 233, 235) : RGB(20, 20, 20); }
COLORREF Subtle(bool d)     { return d ? RGB(152, 152, 158) : RGB(96, 96, 96); }
COLORREF Border(bool d)     { return d ? RGB(62, 62, 68)    : RGB(200, 200, 200); }
COLORREF Hot(bool d)        { return d ? RGB(58, 58, 64)    : RGB(229, 229, 231); }
COLORREF Checked(bool d)    { return d ? RGB(0, 78, 135)    : RGB(205, 230, 255); }
COLORREF Accent()           { return RGB(72, 158, 255); }

} // namespace theme
