// MagnifierWindow.h - the main Zoom+ window (class "ZoomPlusRebornWnd").
#pragma once
#include "framework.h"
#include "Settings.h"

class MagnifierWindow {
public:
    static ATOM Register(HINSTANCE hInst);
    bool Create(HINSTANCE hInst);
    HWND Handle() const { return m_hwnd; }
    HACCEL Accel() const { return m_accel; }

private:
    static LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
    LRESULT Dispatch(UINT msg, WPARAM w, LPARAM l);

    // lifecycle / layout
    void OnCreate();
    void OnDestroy();
    void OnSize();
    void OnDpiChanged(UINT dpi, const RECT* suggested);
    void CreateChrome();
    void LayoutChrome();
    RECT ViewRect() const;              // client area available for the zoomed view
    LRESULT OnToolbarCustomDraw(LPNMTBCUSTOMDRAW nm);

    // rendering (MagnifierRender.cpp)
    void OnPaint();
    void Tick();                        // timer: capture -> change-detect -> present
    void Render();                      // full capture + stretch into back buffer
    bool CaptureSource();               // grab source DIB; true if content/POI changed
    void RenderToBack();                // stretch + overlays (no capture)
    void Present();                     // blit back buffer to the window
    void BlitFrozen();                  // draw the held frame into the back buffer
    HBRUSH BgBrush();                   // cached background brush
    HPEN GridPen();                     // cached grid pen
    void EnsureBackBuffer(int w, int h);
    void EnsureSourceDIB(int w, int h);
    void DrawGrid(HDC dc, int cw, int ch, int srcW, int srcH);
    void DrawCursorOverlay(HDC dc, const RECT& src, int cw, int ch);
    void DrawSelection(HDC dc);
    void UpdateReadout();
    POINT CurrentPOI() const;
    void SourceRectFor(int cw, int ch, RECT& out, int& sw, int& sh) const;
    HBITMAP CaptureSourceBitmap();      // source region, original size
    HBITMAP CaptureZoomedBitmap();      // source region scaled to view size
    bool SelectionRegions(RECT& screenRc, RECT& backRc) const;
    void CaptureFrozenFrame();          // snapshot current view for freeze
    void ReleaseFrozenFrame();

    // input
    void OnMouseWheel(int delta, POINT ptScreen);
    void OnLButtonDown(POINT pt);
    void OnMouseMove(POINT pt);
    void OnLButtonUp(POINT pt);
    void OnContextMenu(int x, int y);
    void OnCommand(int id);
    void OnHotkey(int which);

    // actions
    void SetZoom(int z);
    bool DrawStatusPart(const DRAWITEMSTRUCT* dis);
    void ApplyAlwaysOnTop();
    void ApplyTransparency();
    void CopyZoomed();
    void CopyScreen();
    void CopyColorText();
    void SaveImage();
    void ChooseGridColor();
    void SetColorFormat(ColorFmt f);
    void SetCoordMode(bool window);
    void RegisterHotkeys();
    void UnregisterHotkeys();
    void UpdateHighlight();
    void DestroyHighlight();
    void SyncMenu(HMENU m);
    void UpdateToolbarStates();
    void CancelSelection();

    HWND      m_hwnd = nullptr;
    HINSTANCE m_hInst = nullptr;
    HWND      m_toolbar = nullptr;
    HWND      m_status = nullptr;
    HWND      m_highlight = nullptr;    // topmost overlay showing the source rect
    HACCEL    m_accel = nullptr;
    HIMAGELIST m_toolImages = nullptr;

    Settings  m_cfg;
    bool      m_dark = false;
    UINT      m_dpi = 96;
    bool      m_hotkeys = false;

    // back buffer (view-sized) and reusable capture buffer (source-sized)
    HDC       m_backDC = nullptr;
    HBITMAP   m_backBmp = nullptr;
    int       m_backW = 0, m_backH = 0;
    HDC       m_srcDC = nullptr;
    HBITMAP   m_srcBmp = nullptr;
    int       m_srcW = 0, m_srcH = 0;
    void*     m_srcBits = nullptr;      // 32bpp DIB bits: colour sample + change detect
    std::vector<BYTE> m_prevBits;       // previous frame for memcmp
    POINT     m_lastPOI = { 0, 0 };
    bool      m_forceRender = true;
    bool      m_idlePolling = false;    // gentle poll rate when nothing changes
    int       m_idleTicks = 0;
    HBRUSH    m_bgBrush = nullptr;       // cached view background brush
    bool      m_bgBrushDark = false;
    HPEN      m_gridPen = nullptr;       // cached grid pen
    COLORREF  m_gridPenColor = CLR_INVALID;
    HBITMAP   m_frozenBmp = nullptr;    // held view while frozen
    int       m_frozenW = 0, m_frozenH = 0;

    // read-out state
    COLORREF  m_color = 0;
    RECT      m_lastSrc = { 0, 0, 0, 0 };
    RECT      m_highlightRect = { 0, 0, 0, 0 };
    std::wstring m_colText, m_coordText, m_zoomText, m_hintText;

    // selection (client coordinates within the view)
    bool      m_selecting = false;
    bool      m_hasSelection = false;
    POINT     m_selA = { 0, 0 }, m_selB = { 0, 0 };
    int       m_wheelAccum = 0;        // accumulates WM_MOUSEWHEEL deltas (touchpads)
    bool      m_capturing = false;      // suppress selection overlay in copies
};
