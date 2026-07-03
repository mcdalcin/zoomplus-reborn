// Settings.h - persisted configuration (registry-backed).
#pragma once
#include "framework.h"

enum class ColorFmt : int { RGB = 0, Hex = 1, HSL = 2 };

struct Settings {
    // Magnification
    int      zoomFactor    = 4;          // 2..64
    bool     followMouse   = true;
    bool     smooth        = false;      // false = crisp pixels, true = interpolated
    bool     frozen        = false;      // pause capturing (not persisted)
    POINT    poi           = { 0, 0 };   // fixed point of interest (when !followMouse)

    // Window behaviour
    bool     alwaysOnTop   = true;
    bool     transparent   = false;
    int      transparencyAlpha = 220;    // 30..255
    bool     showCursor    = true;       // draw the mouse cursor in the zoomed view
    bool     singleInstance = true;
    bool     highlight     = false;      // draw source rectangle on screen

    // Grid overlay
    bool     showGrid      = false;
    int      gridSize      = 1;          // grid line every N source pixels (1..128)
    COLORREF gridColor     = RGB(90, 90, 90);

    // Read-outs
    ColorFmt colorFormat   = ColorFmt::Hex;
    bool     coordWindow   = false;      // false = screen coords, true = window-relative

    // Chrome
    bool     showToolbar   = true;
    bool     showStatusBar = true;
    int      refreshRate   = 60;         // updates per second (1..120)

    // Global hot-keys (modifiers use MOD_*; vk is a virtual key)
    UINT     hotkeyColorMods  = MOD_CONTROL | MOD_SHIFT;
    UINT     hotkeyColorVK    = 'X';
    UINT     hotkeyBitmapMods = MOD_CONTROL | MOD_SHIFT;
    UINT     hotkeyBitmapVK   = 'Z';

    // Placement
    RECT     windowRect    = { 0, 0, 0, 0 };
    bool     hasPlacement  = false;

    // Last save directory
    std::wstring lastSaveDir;

    void Load();
    void Save() const;
    int  RefreshIntervalMs() const { return 1000 / std::max(1, std::min(120, refreshRate)); }
    int  ClampZoom(int z) const { return std::max(2, std::min(64, z)); }
};
