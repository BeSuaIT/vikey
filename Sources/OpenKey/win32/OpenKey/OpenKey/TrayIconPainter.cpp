/*----------------------------------------------------------
ViKey - Bộ gõ Tiếng Việt nguồn mở (fork từ OpenKey)

TrayIconPainter: customisable tray icon drawing.
-----------------------------------------------------------*/
#include "stdafx.h"
#include "TrayIconPainter.h"
#include "UIStyle.h"

#undef min
#undef max
#include <objidl.h>
#include <unknwn.h>
#include <gdiplus.h>

#pragma comment(lib, "gdiplus.lib")

using namespace Gdiplus;

namespace TrayIconPainter {

static void effectiveColors(bool vietnamese, COLORREF& fill, COLORREF& border) {
    fill = RGB(255, 255, 255);
    border = vietnamese ? RGB(224, 38, 138) : RGB(0, 102, 204);
    if (vietnamese) {
        if (vTrayIconVFillOn) fill = (COLORREF)vTrayIconVFillColor;
        if (vTrayIconVBorderOn) border = (COLORREF)vTrayIconVBorderColor;
    } else {
        if (vTrayIconEFillOn) fill = (COLORREF)vTrayIconEFillColor;
        if (vTrayIconEBorderOn) border = (COLORREF)vTrayIconEBorderColor;
    }
}

static void addRoundRect(GraphicsPath& path, float x, float y, float w, float h, float r) {
    if (r * 2 > w) r = w / 2;
    if (r * 2 > h) r = h / 2;
    const float d = r * 2;
    path.AddArc(x, y, d, d, 180, 90);
    path.AddArc(x + w - d, y, d, d, 270, 90);
    path.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    path.AddArc(x, y + h - d, d, d, 90, 90);
    path.CloseFigure();
}

static int colorDistance(COLORREF a, COLORREF b) {
    const int dr = (int)GetRValue(a) - (int)GetRValue(b);
    const int dg = (int)GetGValue(a) - (int)GetGValue(b);
    const int db = (int)GetBValue(a) - (int)GetBValue(b);
    return dr * dr + dg * dg + db * db;
}

static void drawImpl(Graphics& g, float x, float y, float size, bool vietnamese) {
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);

    COLORREF fill, border;
    effectiveColors(vietnamese, fill, border);
    const float stroke = size * 0.11f;
    GraphicsPath path;
    addRoundRect(path, x + stroke / 2.0f, y + stroke / 2.0f, size - stroke, size - stroke, size * 0.22f);

    SolidBrush fillBrush(Color(255, GetRValue(fill), GetGValue(fill), GetBValue(fill)));
    g.FillPath(&fillBrush, &path);
    Pen pen(Color(255, GetRValue(border), GetGValue(border), GetBValue(border)), stroke);
    pen.SetLineJoin(LineJoinRound);
    g.DrawPath(&pen, &path);

    // Use the border colour for the letter unless it is too close to the fill.
    COLORREF textColor = border;
    if (colorDistance(fill, border) < 3500) {
        const int lum = (GetRValue(fill) * 30 + GetGValue(fill) * 59 + GetBValue(fill) * 11) / 100;
        textColor = (lum > 140) ? RGB(32, 32, 32) : RGB(250, 250, 250);
    }

    wchar_t txt[2] = { vietnamese ? L'V' : L'E', 0 };
    FontFamily ff(L"Segoe UI");
    Font font(&ff, size * 0.58f, FontStyleBold, UnitPixel);
    StringFormat fmt;
    fmt.SetAlignment(StringAlignmentCenter);
    fmt.SetLineAlignment(StringAlignmentCenter);
    RectF tr(x, y + size * 0.01f, size, size);
    SolidBrush textBrush(Color(255, GetRValue(textColor), GetGValue(textColor), GetBValue(textColor)));
    g.DrawString(txt, 1, &font, tr, &fmt, &textBrush);
}

void draw(HDC hdc, int x, int y, int size, bool vietnamese) {
    UIStyle::init();
    Graphics g(hdc);
    drawImpl(g, (float)x, (float)y, (float)size, vietnamese);
}

HICON createIcon(bool vietnamese, int size) {
    UIStyle::init();
    const int sz = size > 0 ? size : 32;
    BITMAPINFO bmi = { 0 };
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = sz;
    bmi.bmiHeader.biHeight = -sz;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP hbm = CreateDIBSection(NULL, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!hbm) return NULL;
    if (bits) memset(bits, 0, (size_t)sz * sz * 4);
    HDC mem = CreateCompatibleDC(NULL);
    HGDIOBJ old = SelectObject(mem, hbm);
    {
        Graphics g(mem);
        g.SetCompositingMode(CompositingModeSourceOver);
        drawImpl(g, 0.0f, 0.0f, (float)sz, vietnamese);
    }
    SelectObject(mem, old);
    DeleteDC(mem);

    HBITMAP hMask = CreateBitmap(sz, sz, 1, 1, NULL);
    ICONINFO ii = { TRUE, 0, 0, hMask, hbm };
    HICON icon = CreateIconIndirect(&ii);
    DeleteObject(hbm);
    if (hMask) DeleteObject(hMask);
    return icon;
}

} // namespace TrayIconPainter
