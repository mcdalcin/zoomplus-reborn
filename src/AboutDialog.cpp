#include "AboutDialog.h"
#include "resource.h"
#include <commctrl.h>
#include <shellapi.h>
#include "Theme.h"

namespace {
INT_PTR CALLBACK Proc(HWND dlg, UINT msg, WPARAM w, LPARAM l) {
    static bool s_dark = false;
    switch (msg) {
    case WM_INITDIALOG: {
        HICON ic = LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_APPICON));
        SendDlgItemMessageW(dlg, IDC_ABOUT_ICON, STM_SETICON, (WPARAM)ic, 0);
        s_dark = theme::IsSystemDark();
        theme::InitDarkDialog(dlg, s_dark);
        return TRUE;
    }
    case WM_NOTIFY: {
        auto* nm = reinterpret_cast<NMHDR*>(l);
        if ((nm->code == NM_CLICK || nm->code == NM_RETURN) && nm->idFrom == IDC_ABOUT_LINK) {
            auto* link = reinterpret_cast<NMLINK*>(l);
            ShellExecuteW(dlg, L"open", link->item.szUrl, nullptr, nullptr, SW_SHOWNORMAL);
            return TRUE;
        }
        break;
    }
    case WM_CTLCOLORDLG:
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN: {
        HBRUSH b = theme::OnCtlColor(msg, (HDC)w, s_dark);
        if (b) return (INT_PTR)b;
        break;
    }

    case WM_COMMAND:
        if (LOWORD(w) == IDOK || LOWORD(w) == IDCANCEL) {
            EndDialog(dlg, LOWORD(w));
            return TRUE;
        }
        break;
    }
    return FALSE;
}
} // namespace

void ShowAbout(HWND parent) {
    DialogBoxW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDD_ABOUT), parent, Proc);
}
