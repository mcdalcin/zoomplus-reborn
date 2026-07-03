// Capture.h - screen capture primitives (all coordinates are virtual-desktop pixels).
#pragma once
#include "framework.h"

// RAII wrapper around the desktop device context.
struct ScreenDC {
    HDC dc;
    ScreenDC() : dc(GetDC(nullptr)) {}
    ~ScreenDC() { if (dc) ReleaseDC(nullptr, dc); }
    ScreenDC(const ScreenDC&) = delete;
    ScreenDC& operator=(const ScreenDC&) = delete;
    operator HDC() const { return dc; }
};

namespace capture {

// Full bounding rectangle of every monitor (virtual desktop).
RECT VirtualScreenRect();

// Colour of a single pixel on screen.
COLORREF SamplePixel(POINT ptVirtual);

// Capture a w x h region starting at (x,y) into a freshly allocated 32-bit
// top-down DIB section. Caller owns the returned HBITMAP (DeleteObject).
// Regions extending past the desktop are clamped and padded with black.
HBITMAP CaptureRegion(int x, int y, int w, int h);

} // namespace capture
