/*----------------------------------------------------------
ViKey - Bộ gõ Tiếng Việt nguồn mở (fork từ OpenKey)

TrayIconPainter: customisable tray icon drawing.
The "V" / "E" trays use the same bold rounded glyph as the stock
StatusViet.ico / StatusEng.ico icons, recoloured with the user's choice
and drawn on a fully transparent background.
-----------------------------------------------------------*/
#include "stdafx.h"
#include "TrayIconPainter.h"
#include "UIStyle.h"
#include <vector>

namespace TrayIconPainter {

static COLORREF stockColor(bool vietnamese) {
    // Colours of the stock StatusViet.ico / StatusEng.ico glyphs.
    return vietnamese ? RGB(246, 103, 103) : RGB(47, 176, 220);
}

COLORREF color(bool vietnamese) {
    if (vietnamese) {
        if (vTrayIconVBorderOn) return (COLORREF)vTrayIconVBorderColor;
        if (vTrayIconVFillOn) return (COLORREF)vTrayIconVFillColor;
        return stockColor(true);
    }
    if (vTrayIconEBorderOn) return (COLORREF)vTrayIconEBorderColor;
    if (vTrayIconEFillOn) return (COLORREF)vTrayIconEFillColor;
    return stockColor(false);
}

// Extracts the anti-aliased alpha mask of the stock "V"/"E" glyph so the
// custom icon keeps exactly the same letter shape as the built-in icons.
static bool glyphAlpha(bool vietnamese, int requestSize, std::vector<BYTE>& alpha, int& outW, int& outH) {
    HINSTANCE hInst = GetModuleHandleW(NULL);
    const int resId = vietnamese ? IDI_ICON_STATUS_VIET : IDI_ICON_STATUS_ENG;
    HICON base = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(resId), IMAGE_ICON, requestSize, requestSize, LR_DEFAULTCOLOR);
    if (!base) return false;

    bool ok = false;
    ICONINFO ii = { 0 };
    if (GetIconInfo(base, &ii) && ii.hbmColor) {
        BITMAP bm = { 0 };
        if (GetObjectW(ii.hbmColor, sizeof(bm), &bm) && bm.bmWidth > 0 && bm.bmHeight > 0) {
            const int w = bm.bmWidth;
            const int h = bm.bmHeight;
            BITMAPINFO bi;
            ZeroMemory(&bi, sizeof(bi));
            bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            bi.bmiHeader.biWidth = w;
            bi.bmiHeader.biHeight = -h;
            bi.bmiHeader.biPlanes = 1;
            bi.bmiHeader.biBitCount = 32;
            bi.bmiHeader.biCompression = BI_RGB;
            std::vector<BYTE> bits((size_t)w * h * 4);
            HDC dc = GetDC(NULL);
            if (GetDIBits(dc, ii.hbmColor, 0, h, bits.data(), &bi, DIB_RGB_COLORS) == h) {
                alpha.resize((size_t)w * h);
                for (int i = 0; i < w * h; i++) alpha[i] = bits[(size_t)i * 4 + 3];
                outW = w;
                outH = h;
                ok = true;
            }
            ReleaseDC(NULL, dc);
        }
    }
    if (ii.hbmColor) DeleteObject(ii.hbmColor);
    if (ii.hbmMask) DeleteObject(ii.hbmMask);
    DestroyIcon(base);
    return ok;
}

HICON createIcon(bool vietnamese, int size) {
    UIStyle::init();
    const int sz = size > 0 ? size : 32;
    std::vector<BYTE> alpha;
    int w = 0, h = 0;
    if (!glyphAlpha(vietnamese, sz, alpha, w, h)) {
        const int resId = vietnamese ? IDI_ICON_STATUS_VIET : IDI_ICON_STATUS_ENG;
        return (HICON)LoadImageW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(resId), IMAGE_ICON, sz, sz, LR_DEFAULTCOLOR);
    }

    BITMAPINFO bi;
    ZeroMemory(&bi, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP hbm = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!hbm || !bits) {
        if (hbm) DeleteObject(hbm);
        return NULL;
    }

    const COLORREF c = color(vietnamese);
    const BYTE r = GetRValue(c), g = GetGValue(c), b = GetBValue(c);
    BYTE* p = (BYTE*)bits;
    for (int i = 0; i < w * h; i++) {
        p[(size_t)i * 4 + 0] = b;
        p[(size_t)i * 4 + 1] = g;
        p[(size_t)i * 4 + 2] = r;
        p[(size_t)i * 4 + 3] = alpha[i];
    }

    HBITMAP hMask = CreateBitmap(w, h, 1, 1, NULL);
    ICONINFO ii = { TRUE, 0, 0, hMask, hbm };
    HICON icon = CreateIconIndirect(&ii);
    DeleteObject(hbm);
    if (hMask) DeleteObject(hMask);
    return icon;
}

void draw(HDC hdc, int x, int y, int size, bool vietnamese) {
    UIStyle::init();
    HICON icon = createIcon(vietnamese, size);
    if (!icon) return;
    DrawIconEx(hdc, x, y, icon, size, size, 0, NULL, DI_NORMAL);
    DestroyIcon(icon);
}

} // namespace TrayIconPainter
