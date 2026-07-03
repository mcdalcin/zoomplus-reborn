#include "MagnifierWindow.h"
#include "resource.h"
#include "Capture.h"
#include "Clipboard.h"
#include "ImageIO.h"
#include "ColorFormat.h"
#include "Theme.h"
#include "OptionsDialog.h"
#include "AboutDialog.h"
#include <shellapi.h>
#include <commdlg.h>

constexpr wchar_t kClassName[] = L"ZoomPlusRebornWnd";
constexpr wchar_t kHomepage[]  = L"https://www.gipsysoft.com";

namespace {
const wchar_t* ToolbarTip(int cmd) {
    switch (cmd) {
    case IDM_ZOOM_OUT:      return L"Zoom out (-)";
    case IDM_ZOOM_IN:       return L"Zoom in (+)";
    case IDM_GRID:          return L"Pixel grid (Ctrl+G)";
    case IDM_FOLLOW_MOUSE:  return L"Follow mouse (Ctrl+M)";
    case IDM_FREEZE:        return L"Freeze view (F5)";
    case IDM_HIGHLIGHT:     return L"Highlight source on screen (Ctrl+H)";
    case IDM_COPY_ZOOMED:   return L"Copy zoomed view (Ctrl+C)";
    case IDM_SAVE:          return L"Save image... (Ctrl+S)";
    case IDM_ALWAYS_ON_TOP: return L"Always on top (Ctrl+T)";
    case IDM_OPTIONS:       return L"Options... (Ctrl+O)";
    default:                return nullptr;
    }
}
} // namespace

ATOM MagnifierWindow::Register(HINSTANCE hInst) {
    WNDCLASSEXW wc = { sizeof(wc) };
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(IDI_APPICON));
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;                 // fully owner-painted
    wc.lpszClassName = kClassName;
    wc.hIconSm = wc.hIcon;
    return RegisterClassExW(&wc);
}

bool MagnifierWindow::Create(HINSTANCE hInst) {
    m_hInst = hInst;
    m_cfg.Load();
    m_dark = theme::IsSystemDark();

    int x = CW_USEDEFAULT, y = CW_USEDEFAULT, w = 680, h = 460;
    if (m_cfg.hasPlacement) {
        RECT& r = m_cfg.windowRect;
        x = r.left; y = r.top;
        w = std::max<LONG>(320, r.right - r.left);
        h = std::max<LONG>(240, r.bottom - r.top);
    }
    m_hwnd = CreateWindowExW(0, kClassName, L"ZoomPlus Reborn",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        x, y, w, h, nullptr, nullptr, hInst, this);
    if (!m_hwnd) return false;

    m_accel = LoadAcceleratorsW(hInst, MAKEINTRESOURCEW(IDR_ACCEL));
    ShowWindow(m_hwnd, SW_SHOW);
    UpdateWindow(m_hwnd);
    return true;
}

LRESULT CALLBACK MagnifierWindow::WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    MagnifierWindow* self = nullptr;
    if (m == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(l);
        self = static_cast<MagnifierWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->m_hwnd = h;
    } else {
        self = reinterpret_cast<MagnifierWindow*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    }
    return self ? self->Dispatch(m, w, l) : DefWindowProcW(h, m, w, l);
}

LRESULT MagnifierWindow::Dispatch(UINT msg, WPARAM w, LPARAM l) {
    switch (msg) {
    case WM_CREATE:        OnCreate(); return 0;
    case WM_DESTROY:       OnDestroy(); return 0;
    case WM_SIZE:          OnSize(); return 0;
    case WM_ERASEBKGND:    return 1;
    case WM_PAINT:         OnPaint(); return 0;
    case WM_TIMER:
        if (w == TIMER_REFRESH) Tick();
        return 0;
    case WM_MOUSEWHEEL:
        OnMouseWheel(GET_WHEEL_DELTA_WPARAM(w),
                     POINT{ GET_X_LPARAM(l), GET_Y_LPARAM(l) });
        return 0;
    case WM_LBUTTONDOWN:   OnLButtonDown(POINT{ GET_X_LPARAM(l), GET_Y_LPARAM(l) }); return 0;
    case WM_MOUSEMOVE:     OnMouseMove(POINT{ GET_X_LPARAM(l), GET_Y_LPARAM(l) }); return 0;
    case WM_LBUTTONUP:     OnLButtonUp(POINT{ GET_X_LPARAM(l), GET_Y_LPARAM(l) }); return 0;
    case WM_CONTEXTMENU:   OnContextMenu(GET_X_LPARAM(l), GET_Y_LPARAM(l)); return 0;
    case WM_COMMAND:       OnCommand(LOWORD(w)); return 0;
    case WM_HOTKEY:        OnHotkey((int)w); return 0;
    case WM_DPICHANGED:    OnDpiChanged(HIWORD(w), reinterpret_cast<RECT*>(l)); return 0;
    case WM_DRAWITEM:      return DrawStatusPart(reinterpret_cast<DRAWITEMSTRUCT*>(l)) ? TRUE
                                 : DefWindowProcW(m_hwnd, msg, w, l);
    case WM_NOTIFY: {
        auto* nm = reinterpret_cast<LPNMHDR>(l);
        if (nm->code == TTN_GETDISPINFOW) {
            auto* di = reinterpret_cast<LPNMTTDISPINFOW>(l);
            di->lpszText = const_cast<wchar_t*>(ToolbarTip((int)nm->idFrom));
            return 0;
        }
        if (nm->hwndFrom == m_toolbar && nm->code == NM_CUSTOMDRAW)
            return OnToolbarCustomDraw(reinterpret_cast<LPNMTBCUSTOMDRAW>(l));
        if (nm->hwndFrom == m_status && nm->code == NM_RCLICK) {
            int part = (int)reinterpret_cast<LPNMMOUSE>(l)->dwItemSpec;
            if (part == SB_PART_COLOR || part == SB_PART_SWATCH)
                SetColorFormat((ColorFmt)(((int)m_cfg.colorFormat + 1) % 3));
            else if (part == SB_PART_COORD)
                SetCoordMode(!m_cfg.coordWindow);
            return TRUE;
        }
        break;
    }
    case WM_SETTINGCHANGE:
        if (l && lstrcmpiW(reinterpret_cast<const wchar_t*>(l), L"ImmersiveColorSet") == 0) {
            bool dark = theme::IsSystemDark();
            if (dark != m_dark) {
                m_dark = dark;
                theme::EnableAppDarkMode(dark);
                theme::ApplyWindowChrome(m_hwnd, dark);
                CreateChrome();              // rebuild glyphs + re-theme children
                LayoutChrome();
                InvalidateRect(m_hwnd, nullptr, TRUE);
            }
        }
        return 0;
    case WM_KEYDOWN:
        if (w == VK_ESCAPE) { CancelSelection(); }
        else if (!m_cfg.followMouse &&
                 (w == VK_LEFT || w == VK_RIGHT || w == VK_UP || w == VK_DOWN)) {
            int step = (GetKeyState(VK_CONTROL) & 0x8000) ? 20 : std::max(1, 8 / m_cfg.zoomFactor);
            if (w == VK_LEFT)  m_cfg.poi.x -= step;
            if (w == VK_RIGHT) m_cfg.poi.x += step;
            if (w == VK_UP)    m_cfg.poi.y -= step;
            if (w == VK_DOWN)  m_cfg.poi.y += step;
            RECT vs = capture::VirtualScreenRect();
            m_cfg.poi.x = std::max(vs.left, std::min(vs.right - 1, m_cfg.poi.x));
            m_cfg.poi.y = std::max(vs.top,  std::min(vs.bottom - 1, m_cfg.poi.y));
            InvalidateRect(m_hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_GETMINMAXINFO: {
        auto* mmi = reinterpret_cast<MINMAXINFO*>(l);
        mmi->ptMinTrackSize.x = 320; mmi->ptMinTrackSize.y = 240;
        return 0;
    }
    }
    return DefWindowProcW(m_hwnd, msg, w, l);
}

void MagnifierWindow::OnCreate() {
    m_dpi = dpi::ForWindow(m_hwnd);
    theme::ApplyWindowChrome(m_hwnd, m_dark);
    CreateChrome();
    ApplyAlwaysOnTop();
    ApplyTransparency();
    LayoutChrome();
    RegisterHotkeys();
    if (m_cfg.highlight) UpdateHighlight();
    SetTimer(m_hwnd, TIMER_REFRESH, m_cfg.RefreshIntervalMs(), nullptr);
}

void MagnifierWindow::OnDestroy() {
    KillTimer(m_hwnd, TIMER_REFRESH);
    UnregisterHotkeys();
    DestroyHighlight();

    RECT rc; GetWindowRect(m_hwnd, &rc);
    m_cfg.windowRect = rc; m_cfg.hasPlacement = true;
    m_cfg.frozen = false;
    m_cfg.Save();

    if (m_backDC)  DeleteDC(m_backDC);      // deselect before deleting bitmaps
    if (m_backBmp) DeleteObject(m_backBmp);
    if (m_srcDC)   DeleteDC(m_srcDC);
    if (m_srcBmp)  DeleteObject(m_srcBmp);
    if (m_toolImages) ImageList_Destroy(m_toolImages);
    ReleaseFrozenFrame();
    if (m_bgBrush) DeleteObject(m_bgBrush);
    if (m_gridPen) DeleteObject(m_gridPen);
    PostQuitMessage(0);
}

void MagnifierWindow::OnSize() {
    if (m_toolbar) SendMessageW(m_toolbar, TB_AUTOSIZE, 0, 0);
    if (m_status)  SendMessageW(m_status, WM_SIZE, 0, 0);
    LayoutChrome();
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

void MagnifierWindow::OnDpiChanged(UINT newDpi, const RECT* r) {
    m_dpi = newDpi;
    if (r) SetWindowPos(m_hwnd, nullptr, r->left, r->top,
                        r->right - r->left, r->bottom - r->top,
                        SWP_NOZORDER | SWP_NOACTIVATE);
    CreateChrome();          // rebuild DPI-scaled toolbar image list
    LayoutChrome();
    InvalidateRect(m_hwnd, nullptr, TRUE);
}

// ---- input ----------------------------------------------------------------
void MagnifierWindow::OnMouseWheel(int delta, POINT) {
    m_wheelAccum += delta;                      // touchpads send partial deltas
    int steps = m_wheelAccum / WHEEL_DELTA;
    if (steps == 0) return;
    m_wheelAccum -= steps * WHEEL_DELTA;
    bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
    SetZoom(m_cfg.zoomFactor + steps * (ctrl ? 4 : 1));
}

void MagnifierWindow::OnLButtonDown(POINT pt) {
    RECT v = ViewRect();
    if (!PtInRect(&v, pt)) return;
    m_selecting = true; m_hasSelection = false;
    m_selA = m_selB = pt;
    SetCapture(m_hwnd);
}

void MagnifierWindow::OnMouseMove(POINT pt) {
    if (m_selecting) { m_selB = pt; InvalidateRect(m_hwnd, nullptr, FALSE); }
}

void MagnifierWindow::OnLButtonUp(POINT pt) {
    if (!m_selecting) return;
    m_selecting = false;
    ReleaseCapture();
    m_selB = pt;
    int dx = abs(m_selB.x - m_selA.x), dy = abs(m_selB.y - m_selA.y);
    m_hasSelection = (dx > 4 && dy > 4);
    if (m_hasSelection) OnContextMenu(-1, -1);      // offer selection actions
    else InvalidateRect(m_hwnd, nullptr, FALSE);
}

void MagnifierWindow::CancelSelection() {
    if (m_selecting || m_hasSelection) {
        m_selecting = m_hasSelection = false;
        ReleaseCapture();
        InvalidateRect(m_hwnd, nullptr, FALSE);
    }
}

void MagnifierWindow::OnHotkey(int which) {
    if (which == 1) CopyColorText();
    else if (which == 2) CopyScreen();
}

// ---- commands -------------------------------------------------------------
void MagnifierWindow::OnCommand(int id) {
    switch (id) {
    case IDM_EXIT:          DestroyWindow(m_hwnd); return;
    case IDM_ZOOM_IN:       SetZoom(m_cfg.zoomFactor + 1); break;
    case IDM_ZOOM_OUT:      SetZoom(m_cfg.zoomFactor - 1); break;
    case IDM_ZOOM_2X:       SetZoom(2); break;
    case IDM_ZOOM_4X:       SetZoom(4); break;
    case IDM_ZOOM_8X:       SetZoom(8); break;
    case IDM_ALWAYS_ON_TOP: m_cfg.alwaysOnTop = !m_cfg.alwaysOnTop; ApplyAlwaysOnTop(); break;
    case IDM_FOLLOW_MOUSE:  m_cfg.followMouse = !m_cfg.followMouse;
                            if (!m_cfg.followMouse) { GetCursorPos(&m_cfg.poi); } break;
    case IDM_FREEZE:        m_cfg.frozen = !m_cfg.frozen;
                            if (m_cfg.frozen) CaptureFrozenFrame();
                            else { ReleaseFrozenFrame(); m_forceRender = true; }
                            InvalidateRect(m_hwnd, nullptr, FALSE); break;
    case IDM_TRANSPARENT:   m_cfg.transparent = !m_cfg.transparent; ApplyTransparency(); break;
    case IDM_HIGHLIGHT:     m_cfg.highlight = !m_cfg.highlight; UpdateHighlight(); break;
    case IDM_GRID:          m_cfg.showGrid = !m_cfg.showGrid; break;
    case IDM_SMOOTH:        m_cfg.smooth = !m_cfg.smooth; break;
    case IDM_GRID_COLOR:    ChooseGridColor(); break;
    case IDM_TOOLBAR:       m_cfg.showToolbar = !m_cfg.showToolbar;
                            ShowWindow(m_toolbar, m_cfg.showToolbar ? SW_SHOW : SW_HIDE);
                            LayoutChrome(); break;
    case IDM_STATUSBAR:     m_cfg.showStatusBar = !m_cfg.showStatusBar;
                            ShowWindow(m_status, m_cfg.showStatusBar ? SW_SHOW : SW_HIDE);
                            LayoutChrome(); break;
    case IDM_COLOR_RGB:     SetColorFormat(ColorFmt::RGB); break;
    case IDM_COLOR_HEX:     SetColorFormat(ColorFmt::Hex); break;
    case IDM_COLOR_HSL:     SetColorFormat(ColorFmt::HSL); break;
    case IDM_COORD_SCREEN:  SetCoordMode(false); break;
    case IDM_COORD_WINDOW:  SetCoordMode(true); break;
    case IDM_COPY_ZOOMED: case IDM_SEL_COPY_ZOOM: CopyZoomed(); break;
    case IDM_COPY_SCREEN: case IDM_SEL_COPY_ORIG: CopyScreen(); break;
    case IDM_COPY_COLOR:    CopyColorText(); break;
    case IDM_SAVE: case IDM_SEL_SAVE: SaveImage(); break;
    case IDM_SEL_ZOOMTO: {
        RECT sel, bb;
        if (SelectionRegions(sel, bb)) {
            m_cfg.followMouse = false;
            m_cfg.poi.x = (sel.left + sel.right) / 2;
            m_cfg.poi.y = (sel.top + sel.bottom) / 2;
            RECT view = ViewRect();
            int selW = std::max<LONG>(1, sel.right - sel.left);
            int selH = std::max<LONG>(1, sel.bottom - sel.top);
            SetZoom(std::min<int>((view.right - view.left) / selW,
                                  (view.bottom - view.top) / selH));
        }
        CancelSelection();
        break;
    }
    case IDM_SEL_CANCEL:    CancelSelection(); break;
    case IDM_OPTIONS:
        if (ShowOptions(m_hwnd, m_cfg)) {
            KillTimer(m_hwnd, TIMER_REFRESH);
            SetTimer(m_hwnd, TIMER_REFRESH, m_cfg.RefreshIntervalMs(), nullptr);
            UnregisterHotkeys(); RegisterHotkeys();
            ApplyTransparency(); ApplyAlwaysOnTop(); UpdateHighlight();
            LayoutChrome(); InvalidateRect(m_hwnd, nullptr, TRUE);
        }
        break;
    case IDM_ABOUT:         ShowAbout(m_hwnd); break;
    case IDM_HOMEPAGE:      ShellExecuteW(m_hwnd, L"open", kHomepage, nullptr, nullptr, SW_SHOWNORMAL); break;
    default: break;
    }
    UpdateToolbarStates();
    UpdateReadout();
}

// ---- actions --------------------------------------------------------------
void MagnifierWindow::SetZoom(int z) {
    z = m_cfg.ClampZoom(z);
    if (z == m_cfg.zoomFactor) return;
    m_cfg.zoomFactor = z;
    InvalidateRect(m_hwnd, nullptr, FALSE);
    UpdateReadout();
}

void MagnifierWindow::ApplyAlwaysOnTop() {
    SetWindowPos(m_hwnd, m_cfg.alwaysOnTop ? HWND_TOPMOST : HWND_NOTOPMOST,
                 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

void MagnifierWindow::ApplyTransparency() {
    LONG ex = GetWindowLongW(m_hwnd, GWL_EXSTYLE);
    if (m_cfg.transparent) {
        SetWindowLongW(m_hwnd, GWL_EXSTYLE, ex | WS_EX_LAYERED);
        SetLayeredWindowAttributes(m_hwnd, 0, (BYTE)m_cfg.transparencyAlpha, LWA_ALPHA);
    } else if (ex & WS_EX_LAYERED) {
        SetWindowLongW(m_hwnd, GWL_EXSTYLE, ex & ~WS_EX_LAYERED);
        RedrawWindow(m_hwnd, nullptr, nullptr, RDW_ERASE | RDW_INVALIDATE | RDW_FRAME | RDW_ALLCHILDREN);
    }
}

void MagnifierWindow::CopyZoomed() {
    HBITMAP bmp = CaptureZoomedBitmap();
    if (bmp) { clip::CopyBitmap(m_hwnd, bmp); DeleteObject(bmp); }
}

void MagnifierWindow::CopyScreen() {
    HBITMAP bmp = CaptureSourceBitmap();
    if (bmp) { clip::CopyBitmap(m_hwnd, bmp); DeleteObject(bmp); }
}

void MagnifierWindow::CopyColorText() {
    clip::CopyText(m_hwnd, FormatColorClipboard(m_color, m_cfg.colorFormat));
}

void MagnifierWindow::ChooseGridColor() {
    static COLORREF custom[16] = {};
    CHOOSECOLORW cc = { sizeof(cc) };
    cc.hwndOwner = m_hwnd;
    cc.rgbResult = m_cfg.gridColor;
    cc.lpCustColors = custom;
    cc.Flags = CC_FULLOPEN | CC_RGBINIT;
    if (ChooseColorW(&cc)) { m_cfg.gridColor = cc.rgbResult; InvalidateRect(m_hwnd, nullptr, FALSE); }
}

void MagnifierWindow::SetColorFormat(ColorFmt f) { m_cfg.colorFormat = f; UpdateReadout(); }
void MagnifierWindow::SetCoordMode(bool window) { m_cfg.coordWindow = window; UpdateReadout(); }

void MagnifierWindow::SaveImage() {
    wchar_t path[MAX_PATH] = L"ZoomPlus-capture.png";
    OPENFILENAMEW ofn = { sizeof(ofn) };
    ofn.hwndOwner = m_hwnd;
    ofn.lpstrFilter = L"PNG Image (*.png)\0*.png\0Bitmap (*.bmp)\0*.bmp\0"
                      L"JPEG (*.jpg)\0*.jpg\0All Files\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = L"png";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!m_cfg.lastSaveDir.empty()) ofn.lpstrInitialDir = m_cfg.lastSaveDir.c_str();
    if (!GetSaveFileNameW(&ofn)) return;

    HBITMAP bmp = CaptureZoomedBitmap();
    if (bmp) {
        if (!imageio::Save(bmp, path))
            MessageBoxW(m_hwnd, L"Failed to write the image to the file specified.",
                        L"ZoomPlus Reborn", MB_ICONERROR);
        DeleteObject(bmp);
        std::wstring p = path; size_t s = p.find_last_of(L"\\/");
        if (s != std::wstring::npos) m_cfg.lastSaveDir = p.substr(0, s);
    }
}

void MagnifierWindow::RegisterHotkeys() {
    if (m_hotkeys) return;
    RegisterHotKey(m_hwnd, 1, m_cfg.hotkeyColorMods | MOD_NOREPEAT, m_cfg.hotkeyColorVK);
    RegisterHotKey(m_hwnd, 2, m_cfg.hotkeyBitmapMods | MOD_NOREPEAT, m_cfg.hotkeyBitmapVK);
    m_hotkeys = true;
}
void MagnifierWindow::UnregisterHotkeys() {
    if (!m_hotkeys) return;
    UnregisterHotKey(m_hwnd, 1);
    UnregisterHotKey(m_hwnd, 2);
    m_hotkeys = false;
}
