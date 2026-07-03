#include "ColorFormat.h"
#include <cstdio>

namespace {
void RgbToHsl(int r, int g, int b, int& h, int& s, int& l) {
    double rf = r / 255.0, gf = g / 255.0, bf = b / 255.0;
    double mx = std::max({ rf, gf, bf }), mn = std::min({ rf, gf, bf });
    double lf = (mx + mn) / 2.0, hf = 0, sf = 0;
    if (mx != mn) {
        double d = mx - mn;
        sf = lf > 0.5 ? d / (2.0 - mx - mn) : d / (mx + mn);
        if (mx == rf)      hf = (gf - bf) / d + (gf < bf ? 6.0 : 0.0);
        else if (mx == gf) hf = (bf - rf) / d + 2.0;
        else               hf = (rf - gf) / d + 4.0;
        hf /= 6.0;
    }
    h = (int)(hf * 360.0 + 0.5);
    s = (int)(sf * 100.0 + 0.5);
    l = (int)(lf * 100.0 + 0.5);
}
} // namespace

std::wstring FormatColorLabel(COLORREF c, ColorFmt fmt) {
    int r = GetRValue(c), g = GetGValue(c), b = GetBValue(c);
    wchar_t buf[64];
    switch (fmt) {
    case ColorFmt::Hex:
        swprintf(buf, 64, L"#%02X%02X%02X", r, g, b);
        break;
    case ColorFmt::HSL: {
        int h, s, l; RgbToHsl(r, g, b, h, s, l);
        swprintf(buf, 64, L"HSL  %d\u00B0 %d%% %d%%", h, s, l);
        break;
    }
    case ColorFmt::RGB:
    default:
        swprintf(buf, 64, L"RGB  %d, %d, %d", r, g, b);
        break;
    }
    return buf;
}

std::wstring FormatColorClipboard(COLORREF c, ColorFmt fmt) {
    int r = GetRValue(c), g = GetGValue(c), b = GetBValue(c);
    wchar_t buf[64];
    switch (fmt) {
    case ColorFmt::Hex:
        swprintf(buf, 64, L"#%02X%02X%02X", r, g, b);
        break;
    case ColorFmt::HSL: {
        int h, s, l; RgbToHsl(r, g, b, h, s, l);
        swprintf(buf, 64, L"hsl(%d, %d%%, %d%%)", h, s, l);
        break;
    }
    case ColorFmt::RGB:
    default:
        swprintf(buf, 64, L"rgb(%d, %d, %d)", r, g, b);
        break;
    }
    return buf;
}
