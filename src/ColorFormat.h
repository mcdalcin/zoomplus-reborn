// ColorFormat.h - human-readable colour formatting.
#pragma once
#include "framework.h"
#include "Settings.h"

// Status-bar label, e.g. "RGB  255, 128, 0" or "#FF8000".
std::wstring FormatColorLabel(COLORREF c, ColorFmt fmt);

// Clipboard payload, e.g. "#FF8000" / "rgb(255, 128, 0)" / "hsl(30, 100%, 50%)".
std::wstring FormatColorClipboard(COLORREF c, ColorFmt fmt);
