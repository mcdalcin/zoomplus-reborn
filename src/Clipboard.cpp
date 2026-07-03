#include "Clipboard.h"
#include "Capture.h"

namespace clip {

bool CopyText(HWND owner, const std::wstring& text) {
    if (!OpenClipboard(owner)) return false;
    EmptyClipboard();
    size_t bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, bytes);
    bool ok = false;
    if (g) {
        void* p = GlobalLock(g);
        memcpy(p, text.c_str(), bytes);
        GlobalUnlock(g);
        ok = SetClipboardData(CF_UNICODETEXT, g) != nullptr;
        if (!ok) GlobalFree(g);
    }
    CloseClipboard();
    return ok;
}

bool CopyBitmap(HWND owner, HBITMAP bmp) {
    if (!bmp) return false;
    BITMAP bm;
    if (!GetObject(bmp, sizeof(bm), &bm)) return false;

    const int w = bm.bmWidth, h = bm.bmHeight;
    const int stride = ((w * 3 + 3) & ~3);      // 24-bit rows are DWORD aligned
    const DWORD imageBytes = (DWORD)stride * h;

    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = h;                  // bottom-up for CF_DIB
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 24;
    bi.bmiHeader.biCompression = BI_RGB;

    HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, sizeof(BITMAPINFOHEADER) + imageBytes);
    if (!g) return false;
    BYTE* p = (BYTE*)GlobalLock(g);
    memcpy(p, &bi.bmiHeader, sizeof(BITMAPINFOHEADER));

    ScreenDC dc;
    int scanned = GetDIBits(dc, bmp, 0, h, p + sizeof(BITMAPINFOHEADER),
                            &bi, DIB_RGB_COLORS);
    GlobalUnlock(g);
    if (scanned == 0) { GlobalFree(g); return false; }

    if (!OpenClipboard(owner)) { GlobalFree(g); return false; }
    EmptyClipboard();
    bool ok = SetClipboardData(CF_DIB, g) != nullptr;
    if (!ok) GlobalFree(g);
    CloseClipboard();
    return ok;
}

} // namespace clip
