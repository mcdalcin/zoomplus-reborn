#include "Settings.h"

namespace {
constexpr wchar_t kKey[] = L"Software\\ZoomPlus Reborn";

bool ReadDword(HKEY k, const wchar_t* name, DWORD& out) {
    DWORD sz = sizeof(DWORD), type = 0;
    return RegQueryValueExW(k, name, nullptr, &type,
                            reinterpret_cast<BYTE*>(&out), &sz) == ERROR_SUCCESS
           && type == REG_DWORD;
}

std::wstring ReadString(HKEY k, const wchar_t* name) {
    DWORD sz = 0, type = 0;
    if (RegQueryValueExW(k, name, nullptr, &type, nullptr, &sz) != ERROR_SUCCESS
        || type != REG_SZ || sz == 0)
        return L"";
    std::wstring v(sz / sizeof(wchar_t), L'\0');
    if (RegQueryValueExW(k, name, nullptr, nullptr,
                         reinterpret_cast<BYTE*>(v.data()), &sz) != ERROR_SUCCESS)
        return L"";
    if (!v.empty() && v.back() == L'\0') v.pop_back();
    return v;
}

void WriteDword(HKEY k, const wchar_t* name, DWORD v) {
    RegSetValueExW(k, name, 0, REG_DWORD, reinterpret_cast<const BYTE*>(&v), sizeof(v));
}
void WriteString(HKEY k, const wchar_t* name, const std::wstring& v) {
    RegSetValueExW(k, name, 0, REG_SZ, reinterpret_cast<const BYTE*>(v.c_str()),
                   static_cast<DWORD>((v.size() + 1) * sizeof(wchar_t)));
}
} // namespace

void Settings::Load() {
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kKey, 0, KEY_READ, &k) != ERROR_SUCCESS)
        return;

    DWORD d;
    if (ReadDword(k, L"ZoomFactor", d))         zoomFactor = ClampZoom((int)d);
    if (ReadDword(k, L"FollowMouse", d))        followMouse = d != 0;
    if (ReadDword(k, L"Smooth", d))             smooth = d != 0;
    if (ReadDword(k, L"AlwaysOnTop", d))        alwaysOnTop = d != 0;
    if (ReadDword(k, L"Transparent", d))        transparent = d != 0;
    if (ReadDword(k, L"TransparencyAlpha", d))  transparencyAlpha = std::max<int>(30, std::min<int>(255, d));
    if (ReadDword(k, L"ShowCursor", d))         showCursor = d != 0;
    if (ReadDword(k, L"SingleInstance", d))     singleInstance = d != 0;
    if (ReadDword(k, L"Highlight", d))          highlight = d != 0;
    if (ReadDword(k, L"ShowGrid", d))           showGrid = d != 0;
    if (ReadDword(k, L"GridSize", d))           gridSize = std::max<int>(1, std::min<int>(128, d));
    if (ReadDword(k, L"GridColor", d))          gridColor = (COLORREF)d;
    if (ReadDword(k, L"ColorFormat", d))        colorFormat = (ColorFmt)std::min<DWORD>(2, d);
    if (ReadDword(k, L"CoordWindow", d))        coordWindow = d != 0;
    if (ReadDword(k, L"ShowToolbar", d))        showToolbar = d != 0;
    if (ReadDword(k, L"ShowStatusBar", d))      showStatusBar = d != 0;
    if (ReadDword(k, L"RefreshRate", d))        refreshRate = std::max<int>(1, std::min<int>(120, d));
    if (ReadDword(k, L"HotkeyColorMods", d))    hotkeyColorMods = d;
    if (ReadDword(k, L"HotkeyColorVK", d))      hotkeyColorVK = d;
    if (ReadDword(k, L"HotkeyBitmapMods", d))   hotkeyBitmapMods = d;
    if (ReadDword(k, L"HotkeyBitmapVK", d))     hotkeyBitmapVK = d;

    DWORD l, t, r, b;
    if (ReadDword(k, L"WinLeft", l) && ReadDword(k, L"WinTop", t)
        && ReadDword(k, L"WinRight", r) && ReadDword(k, L"WinBottom", b)) {
        windowRect = { (LONG)l, (LONG)t, (LONG)r, (LONG)b };
        hasPlacement = true;
    }
    lastSaveDir = ReadString(k, L"LastSaveDir");
    RegCloseKey(k);
}

void Settings::Save() const {
    HKEY k;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, kKey, 0, nullptr, 0, KEY_WRITE,
                        nullptr, &k, nullptr) != ERROR_SUCCESS)
        return;

    WriteDword(k, L"ZoomFactor", zoomFactor);
    WriteDword(k, L"FollowMouse", followMouse);
    WriteDword(k, L"Smooth", smooth);
    WriteDword(k, L"AlwaysOnTop", alwaysOnTop);
    WriteDword(k, L"Transparent", transparent);
    WriteDword(k, L"TransparencyAlpha", transparencyAlpha);
    WriteDword(k, L"ShowCursor", showCursor);
    WriteDword(k, L"SingleInstance", singleInstance);
    WriteDword(k, L"Highlight", highlight);
    WriteDword(k, L"ShowGrid", showGrid);
    WriteDword(k, L"GridSize", gridSize);
    WriteDword(k, L"GridColor", gridColor);
    WriteDword(k, L"ColorFormat", (DWORD)colorFormat);
    WriteDword(k, L"CoordWindow", coordWindow);
    WriteDword(k, L"ShowToolbar", showToolbar);
    WriteDword(k, L"ShowStatusBar", showStatusBar);
    WriteDword(k, L"RefreshRate", refreshRate);
    WriteDword(k, L"HotkeyColorMods", hotkeyColorMods);
    WriteDword(k, L"HotkeyColorVK", hotkeyColorVK);
    WriteDword(k, L"HotkeyBitmapMods", hotkeyBitmapMods);
    WriteDword(k, L"HotkeyBitmapVK", hotkeyBitmapVK);
    if (hasPlacement) {
        WriteDword(k, L"WinLeft", windowRect.left);
        WriteDword(k, L"WinTop", windowRect.top);
        WriteDword(k, L"WinRight", windowRect.right);
        WriteDword(k, L"WinBottom", windowRect.bottom);
    }
    if (!lastSaveDir.empty()) WriteString(k, L"LastSaveDir", lastSaveDir);
    RegCloseKey(k);
}
