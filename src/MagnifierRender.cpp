// MagnifierRender.cpp - capture, change detection, scaling, grid, cursor, read-out.
#include "MagnifierWindow.h"
#include "resource.h"
#include "Capture.h"
#include "ColorFormat.h"
#include "Theme.h"
#include <cstdio>
#include <cstring>

// gdiplus.h relies on min/max being available in the global namespace.
using std::min;
using std::max;
#include <objidl.h>
#include <gdiplus.h>

POINT MagnifierWindow::CurrentPOI() const {
    if (m_cfg.followMouse) { POINT p; GetCursorPos(&p); return p; }
    return m_cfg.poi;
}

void MagnifierWindow::SourceRectFor(int cw, int ch, RECT& out, int& sw, int& sh) const {
    int z = m_cfg.zoomFactor;
    sw = std::max(1, (cw + z - 1) / z);
    sh = std::max(1, (ch + z - 1) / z);
    POINT poi = CurrentPOI();
    out.left   = poi.x - sw / 2;
    out.top    = poi.y - sh / 2;
    out.right  = out.left + sw;
    out.bottom = out.top + sh;
}

void MagnifierWindow::EnsureBackBuffer(int w, int h) {
    if (m_backDC && w == m_backW && h == m_backH) return;
    ScreenDC screen;
    if (!m_backDC) m_backDC = CreateCompatibleDC(screen);
    HBITMAP bmp = CreateCompatibleBitmap(screen, w, h);
    if (!bmp) return;
    SelectObject(m_backDC, bmp);            // deselects the old bitmap ...
    if (m_backBmp) DeleteObject(m_backBmp); // ... so it can actually be deleted
    m_backBmp = bmp;
    m_backW = w; m_backH = h;
}

// 32-bit top-down DIB section so we can read pixels + memcmp for change detection.
void MagnifierWindow::EnsureSourceDIB(int w, int h) {
    if (m_srcDC && w == m_srcW && h == m_srcH && m_srcBmp) return;
    ScreenDC screen;
    if (!m_srcDC) m_srcDC = CreateCompatibleDC(screen);
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;                 // top-down
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!bmp) return;
    SelectObject(m_srcDC, bmp);                 // deselects the old bitmap ...
    if (m_srcBmp) DeleteObject(m_srcBmp);       // ... so it can actually be deleted
    m_srcBmp = bmp;
    m_srcBits = bits;
    m_srcW = w; m_srcH = h;
}

HBRUSH MagnifierWindow::BgBrush() {
    if (!m_bgBrush || m_bgBrushDark != m_dark) {
        if (m_bgBrush) DeleteObject(m_bgBrush);
        m_bgBrush = CreateSolidBrush(theme::Bg(m_dark));
        m_bgBrushDark = m_dark;
    }
    return m_bgBrush;
}

HPEN MagnifierWindow::GridPen() {
    if (!m_gridPen || m_gridPenColor != m_cfg.gridColor) {
        if (m_gridPen) DeleteObject(m_gridPen);
        m_gridPen = CreatePen(PS_SOLID, 1, m_cfg.gridColor);
        m_gridPenColor = m_cfg.gridColor;
    }
    return m_gridPen;
}

// Capture the region around the POI into the source DIB. Returns true when the
// pixels or the point of interest changed since the last capture.
bool MagnifierWindow::CaptureSource() {
    RECT view = ViewRect();
    int cw = view.right - view.left, ch = view.bottom - view.top;
    if (cw <= 0 || ch <= 0) return false;
    EnsureBackBuffer(cw, ch);

    int sw, sh; RECT src;
    SourceRectFor(cw, ch, src, sw, sh);
    bool sizeChanged = (sw != m_srcW || sh != m_srcH);
    EnsureSourceDIB(sw, sh);
    m_lastSrc = src;

    ScreenDC screen;
    RECT vs = capture::VirtualScreenRect(), inter;
    bool inside = IntersectRect(&inter, &src, &vs) &&
                  inter.left == src.left && inter.top == src.top &&
                  inter.right == src.right && inter.bottom == src.bottom;
    if (!inside) {                              // pad edges with black only off-screen
        RECT sr = { 0, 0, sw, sh };
        FillRect(m_srcDC, &sr, (HBRUSH)GetStockObject(BLACK_BRUSH));
    }
    if (inter.right > inter.left && inter.bottom > inter.top) {
        BitBlt(m_srcDC, inter.left - src.left, inter.top - src.top,
               inter.right - inter.left, inter.bottom - inter.top,
               screen, inter.left, inter.top, SRCCOPY | CAPTUREBLT);
    }
    GdiFlush();                                 // finish blit before reading bits

    const size_t bytes = (size_t)sw * sh * 4;
    if (m_srcBits) {                            // colour under the POI (region centre)
        size_t ci = ((size_t)(sh / 2) * sw + (sw / 2)) * 4;
        auto* b = static_cast<BYTE*>(m_srcBits);
        m_color = RGB(b[ci + 2], b[ci + 1], b[ci + 0]);
    }

    bool changed = sizeChanged || m_forceRender;
    if (!changed && m_srcBits && m_prevBits.size() == bytes)
        changed = memcmp(m_srcBits, m_prevBits.data(), bytes) != 0;
    else if (m_prevBits.size() != bytes)
        changed = true;
    POINT poi = CurrentPOI();
    if (poi.x != m_lastPOI.x || poi.y != m_lastPOI.y) changed = true;
    m_lastPOI = poi;

    if (changed && m_srcBits) {                // unchanged => prevBits already equal
        if (m_prevBits.size() != bytes) m_prevBits.resize(bytes);
        memcpy(m_prevBits.data(), m_srcBits, bytes);
    }
    return changed;
}

void MagnifierWindow::RenderToBack() {
    int cw = m_backW, ch = m_backH;
    int z = m_cfg.zoomFactor, sw = m_srcW, sh = m_srcH;
    RECT full = { 0, 0, cw, ch };
    FillRect(m_backDC, &full, BgBrush());

    // Both modes share the same centred integer-zoom geometry so the grid,
    // cursor overlay and selection mapping stay exact.
    int dstW = sw * z, dstH = sh * z;
    int offX = (cw - dstW) / 2, offY = (ch - dstH) / 2;
    if (m_cfg.smooth && m_srcBits) {
        // Real interpolation - GDI HALFTONE degenerates to pixel replication
        // at integer upscales. Wrap the capture DIB without copying.
        Gdiplus::Bitmap src(sw, sh, sw * 4, PixelFormat32bppRGB,
                            static_cast<BYTE*>(m_srcBits));
        Gdiplus::Graphics g(m_backDC);
        g.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
        g.SetInterpolationMode(Gdiplus::InterpolationModeBilinear);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
        Gdiplus::ImageAttributes ia;
        ia.SetWrapMode(Gdiplus::WrapModeTileFlipXY);   // no edge bleed
        g.DrawImage(&src, Gdiplus::Rect(offX, offY, dstW, dstH),
                    0, 0, sw, sh, Gdiplus::UnitPixel, &ia);
    } else {
        SetStretchBltMode(m_backDC, COLORONCOLOR);
        StretchBlt(m_backDC, offX, offY, dstW, dstH, m_srcDC, 0, 0, sw, sh, SRCCOPY);
    }

    if (m_cfg.showGrid) DrawGrid(m_backDC, cw, ch, sw, sh);
    if (m_cfg.showCursor && m_cfg.followMouse) DrawCursorOverlay(m_backDC, m_lastSrc, cw, ch);
    DrawSelection(m_backDC);
    m_forceRender = false;
}

void MagnifierWindow::Render() {
    CaptureSource();
    RenderToBack();
}

void MagnifierWindow::Present() {
    if (!m_backDC) return;
    RECT view = ViewRect();
    HDC dc = GetDC(m_hwnd);
    if (!dc) return;
    BitBlt(dc, view.left, view.top, m_backW, m_backH, m_backDC, 0, 0, SRCCOPY);
    ReleaseDC(m_hwnd, dc);
}

void MagnifierWindow::BlitFrozen() {
    RECT full = { 0, 0, m_backW, m_backH };
    FillRect(m_backDC, &full, BgBrush());
    HDC md = CreateCompatibleDC(m_backDC);
    HGDIOBJ ob = SelectObject(md, m_frozenBmp);
    BitBlt(m_backDC, 0, 0, m_frozenW, m_frozenH, md, 0, 0, SRCCOPY);
    SelectObject(md, ob);
    DeleteDC(md);
    DrawSelection(m_backDC);
}

// Timer path: only stretch + present when something actually changed (idle = cheap).
void MagnifierWindow::Tick() {
    if (m_cfg.frozen || IsIconic(m_hwnd)) return;
    if (CaptureSource()) {
        RenderToBack();
        Present();
        UpdateReadout();                 // read-out only changes when the frame does
        m_idleTicks = 0;
        if (m_idlePolling) {             // wake back to full frame rate
            m_idlePolling = false;
            SetTimer(m_hwnd, TIMER_REFRESH, m_cfg.RefreshIntervalMs(), nullptr);
        }
    } else if (!m_idlePolling && ++m_idleTicks >= 15) {
        m_idlePolling = true;            // static scene -> poll gently (~20fps)
        SetTimer(m_hwnd, TIMER_REFRESH, 50, nullptr);
    }
}

void MagnifierWindow::DrawGrid(HDC dc, int cw, int ch, int sw, int sh) {
    int z = m_cfg.zoomFactor;
    int step = z * std::max(1, m_cfg.gridSize);
    if (step < 4) return;                            // too dense to be useful
    int offX = (cw - sw * z) / 2, offY = (ch - sh * z) / 2;
    HGDIOBJ op = SelectObject(dc, GridPen());
    for (int x = offX; x <= cw; x += step) { MoveToEx(dc, x, 0, nullptr); LineTo(dc, x, ch); }
    for (int y = offY; y <= ch; y += step) { MoveToEx(dc, 0, y, nullptr); LineTo(dc, cw, y); }
    SelectObject(dc, op);
}

void MagnifierWindow::DrawCursorOverlay(HDC dc, const RECT& src, int cw, int ch) {
    CURSORINFO ci = { sizeof(ci) };
    if (!GetCursorInfo(&ci) || !(ci.flags & CURSOR_SHOWING) || !ci.hCursor) return;
    int z = m_cfg.zoomFactor;
    int sw = (cw + z - 1) / z, sh = (ch + z - 1) / z;
    int offX = (cw - sw * z) / 2, offY = (ch - sh * z) / 2;
    ICONINFO ii = {};
    if (!GetIconInfo(ci.hCursor, &ii)) return;
    int rx = ci.ptScreenPos.x - src.left, ry = ci.ptScreenPos.y - src.top;
    int dx = offX + rx * z - (int)ii.xHotspot;
    int dy = offY + ry * z - (int)ii.yHotspot;
    DrawIconEx(dc, dx, dy, ci.hCursor, 0, 0, 0, nullptr, DI_NORMAL);
    if (ii.hbmMask) DeleteObject(ii.hbmMask);
    if (ii.hbmColor) DeleteObject(ii.hbmColor);
}

void MagnifierWindow::DrawSelection(HDC dc) {
    if (m_capturing || (!m_selecting && !m_hasSelection)) return;
    RECT v = ViewRect();
    int x0 = std::min(m_selA.x, m_selB.x) - v.left, y0 = std::min(m_selA.y, m_selB.y) - v.top;
    int x1 = std::max(m_selA.x, m_selB.x) - v.left, y1 = std::max(m_selA.y, m_selB.y) - v.top;

    HPEN pen = CreatePen(PS_SOLID, 2, theme::Accent());
    HGDIOBJ op = SelectObject(dc, pen);
    HGDIOBJ ob = SelectObject(dc, GetStockObject(NULL_BRUSH));
    Rectangle(dc, x0, y0, x1, y1);
    SelectObject(dc, ob); SelectObject(dc, op);
    DeleteObject(pen);

    int z = std::max(1, m_cfg.zoomFactor);
    wchar_t lbl[48];
    swprintf(lbl, 48, L"%d x %d px", (x1 - x0) / z, (y1 - y0) / z);
    SetBkMode(dc, OPAQUE);
    SetBkColor(dc, theme::Accent());
    SetTextColor(dc, RGB(255, 255, 255));
    TextOutW(dc, x0 + 2, y0 > 18 ? y0 - 18 : y1 + 2, lbl, (int)wcslen(lbl));
}

void MagnifierWindow::OnPaint() {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(m_hwnd, &ps);
    RECT view = ViewRect();
    int cw = view.right - view.left, ch = view.bottom - view.top;
    if (cw > 0 && ch > 0) {
        EnsureBackBuffer(cw, ch);
        if (m_cfg.frozen && m_frozenBmp) BlitFrozen();
        else Render();
        BitBlt(dc, view.left, view.top, cw, ch, m_backDC, 0, 0, SRCCOPY);
    }
    EndPaint(m_hwnd, &ps);
}

void MagnifierWindow::UpdateReadout() {
    POINT p = CurrentPOI();
    if (m_cfg.highlight && m_highlight) UpdateHighlight();
    if (!m_status || !(GetWindowLongW(m_status, GWL_STYLE) & WS_VISIBLE)) return;

    std::wstring col = FormatColorLabel(m_color, m_cfg.colorFormat);
    long cx = p.x, cy = p.y;
    if (m_cfg.coordWindow) {
        HWND under = WindowFromPoint(p);
        if (under) { POINT c = p; ScreenToClient(under, &c); cx = c.x; cy = c.y; }
    }
    wchar_t buf[80];
    swprintf(buf, 80, m_cfg.coordWindow ? L"win  %ld, %ld" : L"scr  %ld, %ld", cx, cy);
    std::wstring coord = buf;
    swprintf(buf, 80, L"Zoom x%d", m_cfg.zoomFactor);
    std::wstring zoom = buf;
    const wchar_t* hint = m_cfg.frozen
        ? L"Frozen \u00B7 F5 to resume"
        : m_hasSelection
        ? L"Right-click selection for copy / save"
        : L"Scroll to zoom \u00B7 Drag to select \u00B7 Right-click menu";

    // Only repaint parts whose text actually changed (idle => no status churn).
    if (col != m_colText) {
        m_colText = col;
        SendMessageW(m_status, SB_SETTEXTW, SB_PART_COLOR | SBT_OWNERDRAW, 0);
        SendMessageW(m_status, SB_SETTEXTW, SB_PART_SWATCH | SBT_OWNERDRAW, 0);
    }
    if (coord != m_coordText) {
        m_coordText = coord;
        SendMessageW(m_status, SB_SETTEXTW, SB_PART_COORD | SBT_OWNERDRAW, 0);
    }
    if (zoom != m_zoomText) {
        m_zoomText = zoom;
        SendMessageW(m_status, SB_SETTEXTW, SB_PART_ZOOM | SBT_OWNERDRAW, 0);
    }
    if (hint != m_hintText) {
        m_hintText = hint;
        SendMessageW(m_status, SB_SETTEXTW, SB_PART_HINT | SBT_OWNERDRAW, 0);
    }
}

bool MagnifierWindow::SelectionRegions(RECT& screenRc, RECT& backRc) const {
    if (!m_hasSelection) return false;
    RECT view = ViewRect();
    int cw = view.right - view.left, ch = view.bottom - view.top;
    if (cw <= 0 || ch <= 0) return false;
    int z = std::max(1, m_cfg.zoomFactor);
    int sw = (cw + z - 1) / z, sh = (ch + z - 1) / z;
    int offX = (cw - sw * z) / 2, offY = (ch - sh * z) / 2;

    int bx0 = std::max(0, std::min(cw, (int)(std::min(m_selA.x, m_selB.x) - view.left)));
    int by0 = std::max(0, std::min(ch, (int)(std::min(m_selA.y, m_selB.y) - view.top)));
    int bx1 = std::max(0, std::min(cw, (int)(std::max(m_selA.x, m_selB.x) - view.left)));
    int by1 = std::max(0, std::min(ch, (int)(std::max(m_selA.y, m_selB.y) - view.top)));
    backRc = { bx0, by0, bx1, by1 };

    screenRc.left   = m_lastSrc.left + (bx0 - offX) / z;
    screenRc.top    = m_lastSrc.top  + (by0 - offY) / z;
    screenRc.right  = m_lastSrc.left + (bx1 - offX + z - 1) / z;
    screenRc.bottom = m_lastSrc.top  + (by1 - offY + z - 1) / z;
    return backRc.right > backRc.left && backRc.bottom > backRc.top;
}

HBITMAP MagnifierWindow::CaptureSourceBitmap() {
    RECT s = m_lastSrc, sel, bb;
    if (SelectionRegions(sel, bb)) s = sel;
    int w = s.right - s.left, h = s.bottom - s.top;
    if (w <= 0 || h <= 0) return nullptr;
    if (m_cfg.frozen && m_srcBmp) {            // copy the held frame, not the live screen
        ScreenDC screen;
        HBITMAP copy = CreateCompatibleBitmap(screen, w, h);
        if (!copy) return nullptr;
        MemDC md(screen);
        HGDIOBJ ob = SelectObject(md, copy);
        BitBlt(md, 0, 0, w, h, m_srcDC,
               s.left - m_lastSrc.left, s.top - m_lastSrc.top, SRCCOPY);
        SelectObject(md, ob);
        return copy;
    }
    return capture::CaptureRegion(s.left, s.top, w, h);
}

HBITMAP MagnifierWindow::CaptureZoomedBitmap() {
    RECT view = ViewRect();
    int cw = view.right - view.left, ch = view.bottom - view.top;
    if (cw <= 0 || ch <= 0) return nullptr;
    EnsureBackBuffer(cw, ch);
    m_capturing = true;                 // clean image without the selection border
    if (m_cfg.frozen && m_frozenBmp) BlitFrozen();
    else Render();
    m_capturing = false;

    int sx = 0, sy = 0, w = cw, h = ch;
    RECT sel, bb;
    if (SelectionRegions(sel, bb)) { sx = bb.left; sy = bb.top; w = bb.right - bb.left; h = bb.bottom - bb.top; }
    if (w <= 0 || h <= 0) return nullptr;
    ScreenDC screen;
    HBITMAP copy = CreateCompatibleBitmap(screen, w, h);
    HDC md = CreateCompatibleDC(screen);
    HGDIOBJ ob = SelectObject(md, copy);
    BitBlt(md, 0, 0, w, h, m_backDC, sx, sy, SRCCOPY);
    SelectObject(md, ob);
    DeleteDC(md);
    return copy;
}

void MagnifierWindow::CaptureFrozenFrame() {
    RECT view = ViewRect();
    int cw = view.right - view.left, ch = view.bottom - view.top;
    if (cw <= 0 || ch <= 0) return;
    m_capturing = true;
    Render();
    m_capturing = false;
    ReleaseFrozenFrame();
    ScreenDC screen;
    m_frozenBmp = CreateCompatibleBitmap(screen, cw, ch);
    m_frozenW = cw; m_frozenH = ch;
    HDC md = CreateCompatibleDC(screen);
    HGDIOBJ ob = SelectObject(md, m_frozenBmp);
    BitBlt(md, 0, 0, cw, ch, m_backDC, 0, 0, SRCCOPY);
    SelectObject(md, ob);
    DeleteDC(md);
}

void MagnifierWindow::ReleaseFrozenFrame() {
    if (m_frozenBmp) { DeleteObject(m_frozenBmp); m_frozenBmp = nullptr; }
    m_frozenW = m_frozenH = 0;
}
