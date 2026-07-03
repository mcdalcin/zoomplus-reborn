#include "ImageIO.h"

// gdiplus.h relies on min/max being available in the global namespace.
#include <algorithm>
using std::min;
using std::max;
#include <objidl.h>
#include <gdiplus.h>

namespace {
int EncoderClsid(const wchar_t* mime, CLSID* clsid) {
    UINT num = 0, size = 0;
    Gdiplus::GetImageEncodersSize(&num, &size);
    if (size == 0) return -1;
    std::vector<BYTE> buf(size);
    auto* info = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buf.data());
    Gdiplus::GetImageEncoders(num, size, info);
    for (UINT i = 0; i < num; ++i)
        if (wcscmp(info[i].MimeType, mime) == 0) { *clsid = info[i].Clsid; return (int)i; }
    return -1;
}

const wchar_t* MimeForPath(const std::wstring& path) {
    size_t dot = path.find_last_of(L'.');
    std::wstring ext = dot == std::wstring::npos ? L"" : path.substr(dot + 1);
    for (auto& c : ext) c = (wchar_t)towlower(c);
    if (ext == L"bmp")  return L"image/bmp";
    if (ext == L"jpg" || ext == L"jpeg") return L"image/jpeg";
    if (ext == L"gif")  return L"image/gif";
    if (ext == L"tif" || ext == L"tiff") return L"image/tiff";
    return L"image/png";
}
} // namespace

namespace imageio {

bool Save(HBITMAP hbmp, const std::wstring& path) {
    if (!hbmp) return false;
    CLSID clsid;
    if (EncoderClsid(MimeForPath(path), &clsid) < 0) return false;

    Gdiplus::Bitmap* bmp = Gdiplus::Bitmap::FromHBITMAP(hbmp, nullptr);
    if (!bmp) return false;
    Gdiplus::Status st = bmp->Save(path.c_str(), &clsid, nullptr);
    delete bmp;
    return st == Gdiplus::Ok;
}

} // namespace imageio
