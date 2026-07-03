#include "Capture.h"

namespace capture {

RECT VirtualScreenRect() {
    return RECT{
        GetSystemMetrics(SM_XVIRTUALSCREEN),
        GetSystemMetrics(SM_YVIRTUALSCREEN),
        GetSystemMetrics(SM_XVIRTUALSCREEN) + GetSystemMetrics(SM_CXVIRTUALSCREEN),
        GetSystemMetrics(SM_YVIRTUALSCREEN) + GetSystemMetrics(SM_CYVIRTUALSCREEN)
    };
}

COLORREF SamplePixel(POINT p) {
    ScreenDC dc;
    return GetPixel(dc, p.x, p.y);
}

HBITMAP CaptureRegion(int x, int y, int w, int h) {
    if (w <= 0 || h <= 0) return nullptr;

    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;          // top-down
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;

    ScreenDC screen;
    void* bits = nullptr;
    HBITMAP dib = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!dib) return nullptr;

    MemDC mem(screen);
    HGDIOBJ oldBmp = SelectObject(mem, dib);

    // Fill with black first so out-of-bounds areas are defined.
    RECT full = { 0, 0, w, h };
    FillRect(mem, &full, (HBRUSH)GetStockObject(BLACK_BRUSH));

    // CAPTUREBLT so layered/alpha windows are included.
    BitBlt(mem, 0, 0, w, h, screen, x, y, SRCCOPY | CAPTUREBLT);

    SelectObject(mem, oldBmp);
    return dib;
}

} // namespace capture
