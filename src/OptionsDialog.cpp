#include "OptionsDialog.h"
#include "resource.h"
#include <commctrl.h>
#include <commdlg.h>
#include "Theme.h"

namespace {
WORD ModToHKF(UINT m) {
    WORD f = 0;
    if (m & MOD_SHIFT)   f |= HOTKEYF_SHIFT;
    if (m & MOD_CONTROL) f |= HOTKEYF_CONTROL;
    if (m & MOD_ALT)     f |= HOTKEYF_ALT;
    return f;
}
UINT HKFToMod(WORD f) {
    UINT m = 0;
    if (f & HOTKEYF_SHIFT)   m |= MOD_SHIFT;
    if (f & HOTKEYF_CONTROL) m |= MOD_CONTROL;
    if (f & HOTKEYF_ALT)     m |= MOD_ALT;
    return m;
}
int ClampI(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

COLORREF s_gridColor;

INT_PTR CALLBACK Proc(HWND dlg, UINT msg, WPARAM w, LPARAM l) {
    static Settings* cfg = nullptr;
    static bool s_dark = false;
    switch (msg) {
    case WM_INITDIALOG:
        cfg = reinterpret_cast<Settings*>(l);
        s_gridColor = cfg->gridColor;
        CheckRadioButton(dlg, IDC_RGB, IDC_HSL, IDC_RGB + (int)cfg->colorFormat);
        SendDlgItemMessageW(dlg, IDC_REFRESH_SPIN, UDM_SETRANGE32, 1, 120);
        SetDlgItemInt(dlg, IDC_REFRESH, cfg->refreshRate, FALSE);
        SendDlgItemMessageW(dlg, IDC_GRID_SIZE_SPIN, UDM_SETRANGE32, 1, 128);
        SetDlgItemInt(dlg, IDC_GRID_SIZE, cfg->gridSize, FALSE);
        SendDlgItemMessageW(dlg, IDC_TRANSP_ALPHA_SPIN, UDM_SETRANGE32, 30, 255);
        SetDlgItemInt(dlg, IDC_TRANSP_ALPHA, cfg->transparencyAlpha, FALSE);
        CheckDlgButton(dlg, IDC_COORD_WINDOW, cfg->coordWindow);
        CheckDlgButton(dlg, IDC_SHOW_CURSOR, cfg->showCursor);
        CheckDlgButton(dlg, IDC_SINGLE_INSTANCE, cfg->singleInstance);
        CheckDlgButton(dlg, IDC_TRANSPARENT, cfg->transparent);
        CheckDlgButton(dlg, IDC_SMOOTH, cfg->smooth);
        SendDlgItemMessageW(dlg, IDC_HOTKEY_COLOR, HKM_SETHOTKEY,
            MAKEWORD(cfg->hotkeyColorVK, ModToHKF(cfg->hotkeyColorMods)), 0);
        SendDlgItemMessageW(dlg, IDC_HOTKEY_BITMAP, HKM_SETHOTKEY,
            MAKEWORD(cfg->hotkeyBitmapVK, ModToHKF(cfg->hotkeyBitmapMods)), 0);
        s_dark = theme::IsSystemDark();
        theme::InitDarkDialog(dlg, s_dark);
        return TRUE;

    case WM_CTLCOLORDLG:
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX: {
        HBRUSH b = theme::OnCtlColor(msg, (HDC)w, s_dark);
        if (b) return (INT_PTR)b;
        break;
    }

    case WM_COMMAND:
        switch (LOWORD(w)) {
        case IDC_GRID_COLOR: {
            static COLORREF cust[16] = {};
            CHOOSECOLORW cc = { sizeof(cc) };
            cc.hwndOwner = dlg; cc.rgbResult = s_gridColor;
            cc.lpCustColors = cust; cc.Flags = CC_FULLOPEN | CC_RGBINIT;
            if (ChooseColorW(&cc)) s_gridColor = cc.rgbResult;
            return TRUE;
        }
        case IDOK: {
            cfg->colorFormat = IsDlgButtonChecked(dlg, IDC_RGB) ? ColorFmt::RGB
                             : IsDlgButtonChecked(dlg, IDC_HEX) ? ColorFmt::Hex
                                                                : ColorFmt::HSL;
            BOOL ok;
            int v = GetDlgItemInt(dlg, IDC_REFRESH, &ok, FALSE);
            if (ok) cfg->refreshRate = ClampI(v, 1, 120);
            v = GetDlgItemInt(dlg, IDC_GRID_SIZE, &ok, FALSE);
            if (ok) cfg->gridSize = ClampI(v, 1, 128);
            v = GetDlgItemInt(dlg, IDC_TRANSP_ALPHA, &ok, FALSE);
            if (ok) cfg->transparencyAlpha = ClampI(v, 30, 255);
            cfg->gridColor      = s_gridColor;
            cfg->coordWindow    = IsDlgButtonChecked(dlg, IDC_COORD_WINDOW);
            cfg->showCursor     = IsDlgButtonChecked(dlg, IDC_SHOW_CURSOR);
            cfg->singleInstance = IsDlgButtonChecked(dlg, IDC_SINGLE_INSTANCE);
            cfg->transparent    = IsDlgButtonChecked(dlg, IDC_TRANSPARENT);
            cfg->smooth         = IsDlgButtonChecked(dlg, IDC_SMOOTH);
            WORD hc = (WORD)SendDlgItemMessageW(dlg, IDC_HOTKEY_COLOR, HKM_GETHOTKEY, 0, 0);
            if (LOBYTE(hc)) { cfg->hotkeyColorVK = LOBYTE(hc); cfg->hotkeyColorMods = HKFToMod(HIBYTE(hc)); }
            WORD hb = (WORD)SendDlgItemMessageW(dlg, IDC_HOTKEY_BITMAP, HKM_GETHOTKEY, 0, 0);
            if (LOBYTE(hb)) { cfg->hotkeyBitmapVK = LOBYTE(hb); cfg->hotkeyBitmapMods = HKFToMod(HIBYTE(hb)); }
            cfg->Save();
            EndDialog(dlg, IDOK);
            return TRUE;
        }
        case IDCANCEL:
            EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        break;
    }
    return FALSE;
}
} // namespace

bool ShowOptions(HWND parent, Settings& cfg) {
    return DialogBoxParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDD_OPTIONS),
                           parent, Proc, reinterpret_cast<LPARAM>(&cfg)) == IDOK;
}
