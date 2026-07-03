// Clipboard.h - text and image clipboard helpers.
#pragma once
#include "framework.h"

namespace clip {
bool CopyText(HWND owner, const std::wstring& text);
bool CopyBitmap(HWND owner, HBITMAP bmp);   // publishes CF_DIB (24-bit)
} // namespace clip
