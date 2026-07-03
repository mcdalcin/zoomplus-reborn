// Theme.h - cohesive dark palette + modern window chrome (DWM + uxtheme).
#pragma once
#include "framework.h"

namespace theme {

bool IsSystemDark();

// Call once at startup so context menus / dialog scrollbars adopt dark mode.
void EnableAppDarkMode(bool dark);

// Immersive dark title bar + Win11 rounded corners.
void ApplyWindowChrome(HWND hwnd, bool dark);

// Opt a child control (toolbar, status bar, edits) into the dark theme.
void ThemeChild(HWND hwnd, bool dark);

// Dark-theme a modal dialog: title bar + control themes.
void InitDarkDialog(HWND dlg, bool dark);
// Background brush for WM_CTLCOLOR* messages (nullptr => default handling).
HBRUSH OnCtlColor(UINT msg, HDC hdc, bool dark);

// ---- Palette --------------------------------------------------------------
COLORREF Bg(bool dark);         // magnifier view backdrop
COLORREF Surface(bool dark);    // toolbar / status / dialog chrome
COLORREF SurfaceAlt(bool dark); // insets, edit fields
COLORREF Text(bool dark);
COLORREF Subtle(bool dark);     // secondary text
COLORREF Border(bool dark);
COLORREF Hot(bool dark);        // hover background
COLORREF Checked(bool dark);    // toggled/active background
COLORREF Accent();

inline COLORREF Fg(bool dark) { return Text(dark); }   // back-compat alias

} // namespace theme
