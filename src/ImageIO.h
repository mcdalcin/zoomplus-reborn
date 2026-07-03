// ImageIO.h - save a bitmap to disk (format chosen by file extension).
#pragma once
#include "framework.h"

namespace imageio {
// Supported: .png .bmp .jpg/.jpeg .tif/.tiff .gif  (defaults to PNG).
bool Save(HBITMAP bmp, const std::wstring& path);
} // namespace imageio
