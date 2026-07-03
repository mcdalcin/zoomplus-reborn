// MagnifierChrome.cpp - toolbar, status bar, context menus, highlight overlay.
#include "MagnifierWindow.h"
#include "resource.h"
#include "Theme.h"
#include <commctrl.h>

namespace {

// Render a Segoe MDL2 glyph into a 32-bit premultiplied-alpha bitmap and add it
// to the image list (alpha derived from the glyph's luminance -> crisp icons).
void AddGlyph(HIMAGELIST il, int size, wchar_t glyph, COLORREF rgb, HFONT font) {
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = size;
    bi.bmiHeader.biHeight = -size;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;

    HDC dc = CreateCompatibleDC(nullptr);
    void* drawBits = nullptr;
    HBITMAP draw = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &drawBits, nullptr, 0);
    HGDIOBJ ob = SelectObject(dc, draw);
    memset(drawBits, 0, (size_t)size * size * 4);         // black background
    HGDIOBJ of = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));                  // white glyph -> alpha
    RECT r = { 0, 0, size, size };
    DrawTextW(dc, &glyph, 1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOCLIP);
    GdiFlush();

    void* outBits = nullptr;
    HBITMAP out = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &outBits, nullptr, 0);
    auto* s = static_cast<BYTE*>(drawBits);
    auto* d = static_cast<BYTE*>(outBits);
    int R = GetRValue(rgb), G = GetGValue(rgb), B = GetBValue(rgb);
    for (int i = 0; i < size * size; ++i) {
        int a = s[i * 4 + 1];                              // green channel ~ luminance
        d[i * 4 + 0] = (BYTE)(B * a / 255);
        d[i * 4 + 1] = (BYTE)(G * a / 255);
        d[i * 4 + 2] = (BYTE)(R * a / 255);
        d[i * 4 + 3] = (BYTE)a;
    }
    ImageList_Add(il, out, nullptr);

    SelectObject(dc, of);
    SelectObject(dc, ob);
    DeleteObject(out);
    DeleteObject(draw);
    DeleteDC(dc);
}

LRESULT CALLBACK HighlightProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_PAINT) {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
        RECT rc; GetClientRect(h, &rc);
        HBRUSH key = CreateSolidBrush(RGB(1, 1, 1));
        FillRect(dc, &rc, key);
        DeleteObject(key);
        COLORREF accent = (COLORREF)(UINT_PTR)GetWindowLongPtrW(h, GWLP_USERDATA);
        HPEN pen = CreatePen(PS_SOLID, 3, accent);
        HGDIOBJ op = SelectObject(dc, pen);
        HGDIOBJ ob = SelectObject(dc, GetStockObject(NULL_BRUSH));
        Rectangle(dc, rc.left + 1, rc.top + 1, rc.right - 1, rc.bottom - 1);
        SelectObject(dc, ob); SelectObject(dc, op);
        DeleteObject(pen);
        EndPaint(h, &ps);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

LRESULT CALLBACK StatusSubProc(HWND h, UINT m, WPARAM w, LPARAM l,
                               UINT_PTR, DWORD_PTR ref) {
    if (m == WM_ERASEBKGND) {
        RECT rc; GetClientRect(h, &rc);
        HBRUSH b = CreateSolidBrush(theme::Surface(ref != 0));
        FillRect((HDC)w, &rc, b);
        DeleteObject(b);
        return 1;
    }
    if (m == WM_NCDESTROY) RemoveWindowSubclass(h, StatusSubProc, 1);
    return DefSubclassProc(h, m, w, l);
}

} // namespace

void MagnifierWindow::CreateChrome() {
    int px = dpi::Scale(20, m_dpi);          // glyph tile size
    COLORREF gc = m_dark ? RGB(228, 228, 232) : RGB(70, 70, 70);
    LOGFONTW lf = {};
    lf.lfHeight = -dpi::Scale(12, m_dpi);
    wcscpy(lf.lfFaceName, L"Segoe MDL2 Assets");
    HFONT font = CreateFontIndirectW(&lf);

    if (m_toolImages) { ImageList_Destroy(m_toolImages); m_toolImages = nullptr; }
    m_toolImages = ImageList_Create(px, px, ILC_COLOR32, 12, 4);
    const wchar_t glyphs[] = { 0xE738, 0xE710, 0xF0E2, 0xE7C9, 0xE769,
                               0xE7E6, 0xE8C8, 0xE74E, 0xE718, 0xE713 };
    for (wchar_t g : glyphs) AddGlyph(m_toolImages, px, g, gc, font);
    DeleteObject(font);

    if (!m_toolbar) {
        m_toolbar = CreateWindowExW(0, TOOLBARCLASSNAMEW, nullptr,
            WS_CHILD | TBSTYLE_FLAT | TBSTYLE_TOOLTIPS | CCS_NODIVIDER |
            (m_cfg.showToolbar ? WS_VISIBLE : 0),
            0, 0, 0, 0, m_hwnd, nullptr, m_hInst, nullptr);
        SendMessageW(m_toolbar, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);
        SendMessageW(m_toolbar, TB_SETEXTENDEDSTYLE, 0, TBSTYLE_EX_MIXEDBUTTONS);
    }
    theme::ThemeChild(m_toolbar, m_dark);       // follows live theme switches
    SendMessageW(m_toolbar, TB_SETIMAGELIST, 0, (LPARAM)m_toolImages);

    auto B = [](int img, int cmd, BYTE style, BYTE state) {
        TBBUTTON b = {}; b.iBitmap = img; b.idCommand = cmd;
        b.fsStyle = style; b.fsState = state | TBSTATE_ENABLED; return b;
    };
    const BYTE C = BTNS_CHECK, N = BTNS_BUTTON, S = BTNS_SEP;
    if (SendMessageW(m_toolbar, TB_BUTTONCOUNT, 0, 0) == 0) {   // add once only
        TBBUTTON buttons[] = {
            B(0, IDM_ZOOM_OUT, N, 0), B(1, IDM_ZOOM_IN, N, 0),
            B(0, 0, S, 0),
            B(2, IDM_GRID, C, 0), B(3, IDM_FOLLOW_MOUSE, C, 0),
            B(4, IDM_FREEZE, C, 0), B(5, IDM_HIGHLIGHT, C, 0),
            B(0, 0, S, 0),
            B(6, IDM_COPY_ZOOMED, N, 0), B(7, IDM_SAVE, N, 0),
            B(0, 0, S, 0),
            B(8, IDM_ALWAYS_ON_TOP, C, 0), B(9, IDM_OPTIONS, N, 0),
        };
        SendMessageW(m_toolbar, TB_ADDBUTTONS, ARRAYSIZE(buttons), (LPARAM)buttons);
    }
    SendMessageW(m_toolbar, TB_AUTOSIZE, 0, 0);

    if (!m_status) {
        m_status = CreateWindowExW(0, STATUSCLASSNAMEW, nullptr,
            WS_CHILD | SBARS_SIZEGRIP | (m_cfg.showStatusBar ? WS_VISIBLE : 0),
            0, 0, 0, 0, m_hwnd, nullptr, m_hInst, nullptr);
    }
    theme::ThemeChild(m_status, m_dark);
    SetWindowSubclass(m_status, StatusSubProc, 1, (DWORD_PTR)(m_dark ? 1 : 0)); // (re)sets theme ref
    UpdateToolbarStates();
}

void MagnifierWindow::LayoutChrome() {
    if (m_status) {
        int s = m_dpi ? m_dpi : 96;
        int e0 = MulDiv(150, s, 96), e1 = e0 + MulDiv(30, s, 96);
        int e2 = e1 + MulDiv(140, s, 96), e3 = e2 + MulDiv(90, s, 96);
        int parts[5] = { e0, e1, e2, e3, -1 };
        SendMessageW(m_status, SB_SETPARTS, 5, (LPARAM)parts);
        for (int p = 0; p < 5; ++p)
            SendMessageW(m_status, SB_SETTEXTW, p | SBT_OWNERDRAW, 0);
    }
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

RECT MagnifierWindow::ViewRect() const {
    RECT rc; GetClientRect(m_hwnd, &rc);
    if (m_toolbar && (GetWindowLongW(m_toolbar, GWL_STYLE) & WS_VISIBLE)) {
        RECT tb; GetWindowRect(m_toolbar, &tb);
        rc.top += (tb.bottom - tb.top);
    }
    if (m_status && (GetWindowLongW(m_status, GWL_STYLE) & WS_VISIBLE)) {
        RECT sb; GetWindowRect(m_status, &sb);
        rc.bottom -= (sb.bottom - sb.top);
    }
    if (rc.bottom < rc.top) rc.bottom = rc.top;
    return rc;
}

void MagnifierWindow::UpdateToolbarStates() {
    if (!m_toolbar) return;
    auto set = [&](int cmd, bool on) {
        SendMessageW(m_toolbar, TB_CHECKBUTTON, cmd, MAKELONG(on ? 1 : 0, 0));
    };
    set(IDM_GRID, m_cfg.showGrid);
    set(IDM_FOLLOW_MOUSE, m_cfg.followMouse);
    set(IDM_FREEZE, m_cfg.frozen);
    set(IDM_HIGHLIGHT, m_cfg.highlight);
    set(IDM_ALWAYS_ON_TOP, m_cfg.alwaysOnTop);
}

bool MagnifierWindow::DrawStatusPart(const DRAWITEMSTRUCT* dis) {
    if (!dis || dis->hwndItem != m_status) return false;
    HDC dc = dis->hDC;
    RECT rc = dis->rcItem;
    HBRUSH bg = CreateSolidBrush(theme::Surface(m_dark));
    FillRect(dc, &rc, bg);
    DeleteObject(bg);
    SetBkMode(dc, TRANSPARENT);

    if (dis->itemID == SB_PART_SWATCH) {
        RECT r = rc; InflateRect(&r, -4, -4);
        HBRUSH b = CreateSolidBrush(m_color);
        HPEN pen = CreatePen(PS_SOLID, 1, theme::Border(m_dark));
        HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, pen);
        RoundRect(dc, r.left, r.top, r.right, r.bottom, 5, 5);
        SelectObject(dc, op); SelectObject(dc, ob);
        DeleteObject(pen); DeleteObject(b);
        return true;
    }

    const std::wstring* text = nullptr;
    COLORREF col = theme::Text(m_dark);
    switch (dis->itemID) {
    case SB_PART_COLOR: text = &m_colText; break;
    case SB_PART_COORD: text = &m_coordText; break;
    case SB_PART_ZOOM:  text = &m_zoomText; break;
    case SB_PART_HINT:  text = &m_hintText; col = theme::Subtle(m_dark); break;
    default: return true;
    }
    if (text && !text->empty()) {
        RECT r = rc; r.left += 8; r.right -= 4;
        SetTextColor(dc, col);
        DrawTextW(dc, text->c_str(), -1, &r,
                  DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    }
    return true;
}

LRESULT MagnifierWindow::OnToolbarCustomDraw(LPNMTBCUSTOMDRAW nm) {
    switch (nm->nmcd.dwDrawStage) {
    case CDDS_PREPAINT: {
        HBRUSH b = CreateSolidBrush(theme::Surface(m_dark));
        FillRect(nm->nmcd.hdc, &nm->nmcd.rc, b);
        DeleteObject(b);
        return CDRF_NOTIFYITEMDRAW;
    }
    case CDDS_ITEMPREPAINT: {
        HDC dc = nm->nmcd.hdc;
        RECT rc = nm->nmcd.rc;
        TBBUTTONINFOW bi = { sizeof(bi) };
        bi.dwMask = TBIF_IMAGE | TBIF_STYLE;
        SendMessageW(m_toolbar, TB_GETBUTTONINFOW, nm->nmcd.dwItemSpec, (LPARAM)&bi);
        if (bi.fsStyle & BTNS_SEP) {
            int mx = (rc.left + rc.right) / 2;
            HPEN pen = CreatePen(PS_SOLID, 1, theme::Border(m_dark));
            HGDIOBJ op = SelectObject(dc, pen);
            MoveToEx(dc, mx, rc.top + 5, nullptr); LineTo(dc, mx, rc.bottom - 5);
            SelectObject(dc, op); DeleteObject(pen);
            return CDRF_SKIPDEFAULT;
        }
        bool checked = (nm->nmcd.uItemState & CDIS_CHECKED) != 0;
        bool hot = (nm->nmcd.uItemState & (CDIS_HOT | CDIS_SELECTED)) != 0;
        if (checked || hot) {
            RECT r = rc; InflateRect(&r, -2, -2);
            HBRUSH b = CreateSolidBrush(checked ? theme::Checked(m_dark) : theme::Hot(m_dark));
            HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, GetStockObject(NULL_PEN));
            RoundRect(dc, r.left, r.top, r.right, r.bottom, 7, 7);
            SelectObject(dc, op); SelectObject(dc, ob);
            DeleteObject(b);
        }
        int iw = 16, ih = 16;
        ImageList_GetIconSize(m_toolImages, &iw, &ih);
        int x = rc.left + ((rc.right - rc.left) - iw) / 2;
        int y = rc.top + ((rc.bottom - rc.top) - ih) / 2;
        if (bi.iImage >= 0) ImageList_Draw(m_toolImages, bi.iImage, dc, x, y, ILD_NORMAL);
        return CDRF_SKIPDEFAULT;
    }
    }
    return CDRF_DODEFAULT;
}

void MagnifierWindow::OnContextMenu(int x, int y) {
    if (x == -1 && y == -1) { POINT p; GetCursorPos(&p); x = p.x; y = p.y; }
    int which = m_hasSelection ? IDR_MENU_SELECTION : IDR_MENU_MAIN;
    HMENU top = LoadMenuW(m_hInst, MAKEINTRESOURCEW(which));
    if (!top) return;
    HMENU pop = GetSubMenu(top, 0);
    SyncMenu(pop);
    TrackPopupMenu(pop, TPM_RIGHTBUTTON, x, y, 0, m_hwnd, nullptr);
    DestroyMenu(top);
}

void MagnifierWindow::SyncMenu(HMENU m) {
    auto chk = [&](int id, bool on) {
        CheckMenuItem(m, id, MF_BYCOMMAND | (on ? MF_CHECKED : MF_UNCHECKED));
    };
    chk(IDM_ALWAYS_ON_TOP, m_cfg.alwaysOnTop);
    chk(IDM_FOLLOW_MOUSE, m_cfg.followMouse);
    chk(IDM_TRANSPARENT, m_cfg.transparent);
    chk(IDM_HIGHLIGHT, m_cfg.highlight);
    chk(IDM_GRID, m_cfg.showGrid);
    chk(IDM_SMOOTH, m_cfg.smooth);
    chk(IDM_FREEZE, m_cfg.frozen);
    chk(IDM_TOOLBAR, m_cfg.showToolbar);
    chk(IDM_STATUSBAR, m_cfg.showStatusBar);
    CheckMenuRadioItem(m, IDM_COLOR_RGB, IDM_COLOR_HSL,
        IDM_COLOR_RGB + (int)m_cfg.colorFormat, MF_BYCOMMAND);
    CheckMenuRadioItem(m, IDM_COORD_SCREEN, IDM_COORD_WINDOW,
        m_cfg.coordWindow ? IDM_COORD_WINDOW : IDM_COORD_SCREEN, MF_BYCOMMAND);
}

void MagnifierWindow::UpdateHighlight() {
    if (!m_cfg.highlight) { DestroyHighlight(); return; }
    if (!m_highlight) {
        static bool reg = false;
        if (!reg) {
            WNDCLASSW wc = {};
            wc.lpfnWndProc = HighlightProc;
            wc.hInstance = m_hInst;
            wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
            wc.lpszClassName = L"ZoomPlusHighlight";
            RegisterClassW(&wc);
            reg = true;
        }
        m_highlight = CreateWindowExW(
            WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST |
            WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
            L"ZoomPlusHighlight", L"", WS_POPUP, 0, 0, 10, 10,
            nullptr, nullptr, m_hInst, nullptr);
        SetWindowLongPtrW(m_highlight, GWLP_USERDATA, (LONG_PTR)theme::Accent());
        SetLayeredWindowAttributes(m_highlight, RGB(1, 1, 1), 0, LWA_COLORKEY);
    }
    RECT s = m_lastSrc;
    InflateRect(&s, 2, 2);
    if (EqualRect(&s, &m_highlightRect)) return;    // avoid per-frame SetWindowPos churn
    m_highlightRect = s;
    SetWindowPos(m_highlight, HWND_TOPMOST, s.left, s.top,
                 s.right - s.left, s.bottom - s.top,
                 SWP_NOACTIVATE | SWP_SHOWWINDOW);
    InvalidateRect(m_highlight, nullptr, TRUE);
}

void MagnifierWindow::DestroyHighlight() {
    if (m_highlight) { DestroyWindow(m_highlight); m_highlight = nullptr; }
    SetRectEmpty(&m_highlightRect);
}
