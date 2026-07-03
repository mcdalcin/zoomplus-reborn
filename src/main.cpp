// main.cpp - entry point, single-instance guard, GDI+ / common-controls init.
#include "framework.h"
#include "MagnifierWindow.h"
#include "Settings.h"
#include "resource.h"
#include "Theme.h"

#include <algorithm>
using std::min;
using std::max;
#include <objidl.h>
#include <gdiplus.h>

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int) {
    Settings probe;
    probe.Load();

    HANDLE mutex = CreateMutexW(nullptr, FALSE, L"ZoomPlusReborn.SingleInstance");
    if (probe.singleInstance && GetLastError() == ERROR_ALREADY_EXISTS) {
        if (HWND existing = FindWindowW(L"ZoomPlusRebornWnd", nullptr)) {
            if (IsIconic(existing)) ShowWindow(existing, SW_RESTORE);
            SetForegroundWindow(existing);
        }
        if (mutex) CloseHandle(mutex);
        return 0;
    }

    Gdiplus::GdiplusStartupInput gsi;
    ULONG_PTR gdiplusToken = 0;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gsi, nullptr);

    INITCOMMONCONTROLSEX icc = { sizeof(icc),
        ICC_BAR_CLASSES | ICC_STANDARD_CLASSES | ICC_UPDOWN_CLASS |
        ICC_HOTKEY_CLASS | ICC_LINK_CLASS | ICC_WIN95_CLASSES };
    InitCommonControlsEx(&icc);

    theme::EnableAppDarkMode(theme::IsSystemDark());

    MagnifierWindow::Register(hInst);
    MagnifierWindow window;
    if (!window.Create(hInst)) {
        Gdiplus::GdiplusShutdown(gdiplusToken);
        if (mutex) CloseHandle(mutex);
        return 1;
    }

    HACCEL accel = window.Accel();
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!accel || !TranslateAcceleratorW(window.Handle(), accel, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    Gdiplus::GdiplusShutdown(gdiplusToken);
    if (mutex) CloseHandle(mutex);
    return (int)msg.wParam;
}
