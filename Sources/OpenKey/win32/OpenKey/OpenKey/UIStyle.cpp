/*----------------------------------------------------------
ViKey - Bộ gõ Tiếng Việt nguồn mở (fork từ OpenKey)

UIStyle: flat, rounded, anti-aliased look for the Win32 settings dialog.
-----------------------------------------------------------*/
#include "stdafx.h"
#include "UIStyle.h"
#include "UITheme.h"
#include "resource.h"

#undef min
#undef max
#include <objidl.h>
#include <unknwn.h>
#include <gdiplus.h>
#include <commctrl.h>
#include <map>
#include <math.h>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "comctl32.lib")

using namespace Gdiplus;

namespace UIStyle {

// ---------------------------------------------------------------------------
// GDI+ / theme / fonts
// ---------------------------------------------------------------------------
static ULONG_PTR g_token = 0;
static bool g_gdiplusReady = false;

void init() {
    if (!g_gdiplusReady) {
        GdiplusStartupInput input;
        g_gdiplusReady = (GdiplusStartup(&g_token, &input, NULL) == Ok);
    }
}

static int g_dpi = 0;

int dpi() {
    if (g_dpi == 0) {
        HDC hdc = GetDC(NULL);
        g_dpi = GetDeviceCaps(hdc, LOGPIXELSX);
        ReleaseDC(NULL, hdc);
        if (g_dpi == 0) g_dpi = 96;
    }
    return g_dpi;
}

int scale(int value) {
    return MulDiv(value, dpi(), 96);
}

bool isDark() {
    return UITheme::isDark();
}

static HFONT g_fontRegular = NULL;
static HFONT g_fontSemibold = NULL;
static HFONT g_fontSubtitle = NULL;
static HFONT g_fontTitle = NULL;

static HFONT makeFont(int points, int weight, const wchar_t* face) {
    HDC hdc = GetDC(NULL);
    int dpiY = GetDeviceCaps(hdc, LOGPIXELSY);
    ReleaseDC(NULL, hdc);
    int height = -MulDiv(points, dpiY, 72);
    HFONT f = CreateFontW(height, 0, 0, 0, weight, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, face);
    return f;
}

static void ensureFonts() {
    if (g_fontRegular) return;
    g_fontRegular = makeFont(9, FW_NORMAL, L"Segoe UI");
    g_fontSemibold = makeFont(9, FW_SEMIBOLD, L"Segoe UI Semibold");
    if (!g_fontSemibold) g_fontSemibold = g_fontRegular;
    g_fontSubtitle = makeFont(10, FW_NORMAL, L"Segoe UI");
    g_fontTitle = makeFont(24, FW_SEMIBOLD, L"Segoe UI Semibold");
    if (!g_fontTitle) g_fontTitle = g_fontSemibold;
}

HFONT fontRegular() {
    ensureFonts();
    return g_fontRegular;
}

HFONT fontSemibold() {
    ensureFonts();
    return g_fontSemibold;
}

HFONT fontSubtitle() {
    ensureFonts();
    return g_fontSubtitle;
}

HFONT fontTitle() {
    ensureFonts();
    return g_fontTitle;
}

// ---------------------------------------------------------------------------
// Palette
// ---------------------------------------------------------------------------
static Palette g_palette;
static bool g_paletteBuilt = false;
static bool g_paletteDark = false;

static HBRUSH g_windowBrush = NULL;
static HBRUSH g_cardBrush = NULL;
static HBRUSH g_editBrush = NULL;
static HBRUSH g_controlBrush = NULL;

static void rebuildPalette() {
    const bool dark = UITheme::isDark();
    if (g_paletteBuilt && g_paletteDark == dark) return;
    g_paletteBuilt = true;
    g_paletteDark = dark;

    Palette& p = g_palette;
    if (!dark) {
        p.windowBg = RGB(243, 243, 243);
        p.cardBg = RGB(255, 255, 255);
        p.cardBorder = RGB(226, 226, 226);
        p.text = RGB(26, 26, 26);
        p.textSecondary = RGB(96, 96, 96);
        p.textDisabled = RGB(165, 165, 165);
        p.accent = RGB(0, 103, 192);
        p.accentText = RGB(255, 255, 255);
        p.accentSoft = RGB(229, 240, 251);
        p.controlBg = RGB(255, 255, 255);
        p.controlBorder = RGB(138, 138, 138);
        p.buttonBg = RGB(255, 255, 255);
        p.buttonBorder = RGB(212, 212, 212);
        p.buttonHover = RGB(246, 246, 246);
        p.buttonPressed = RGB(235, 235, 235);
        p.danger = RGB(196, 43, 28);
        p.hoverSoft = RGB(232, 232, 232);
        p.editBg = RGB(255, 255, 255);
        p.trackBg = RGB(233, 233, 233);
        p.pillBg = RGB(255, 255, 255);
        p.pillBorder = RGB(219, 219, 219);
    } else {
        p.windowBg = RGB(28, 28, 28);
        p.cardBg = RGB(40, 40, 40);
        p.cardBorder = RGB(58, 58, 58);
        p.text = RGB(242, 242, 242);
        p.textSecondary = RGB(170, 170, 170);
        p.textDisabled = RGB(108, 108, 108);
        p.accent = RGB(76, 194, 255);
        p.accentText = RGB(10, 26, 40);
        p.accentSoft = RGB(30, 48, 62);
        p.controlBg = RGB(52, 52, 52);
        p.controlBorder = RGB(134, 134, 134);
        p.buttonBg = RGB(48, 48, 48);
        p.buttonBorder = RGB(68, 68, 68);
        p.buttonHover = RGB(58, 58, 58);
        p.buttonPressed = RGB(42, 42, 42);
        p.danger = RGB(255, 122, 132);
        p.hoverSoft = RGB(52, 52, 52);
        p.editBg = RGB(52, 52, 52);
        p.trackBg = RGB(36, 36, 36);
        p.pillBg = RGB(58, 58, 58);
        p.pillBorder = RGB(82, 82, 82);
    }

    if (g_windowBrush) DeleteObject(g_windowBrush);
    if (g_cardBrush) DeleteObject(g_cardBrush);
    if (g_editBrush) DeleteObject(g_editBrush);
    if (g_controlBrush) DeleteObject(g_controlBrush);
    g_windowBrush = CreateSolidBrush(p.windowBg);
    g_cardBrush = CreateSolidBrush(p.cardBg);
    g_editBrush = CreateSolidBrush(p.editBg);
    g_controlBrush = CreateSolidBrush(p.controlBg);
}

const Palette& palette() {
    rebuildPalette();
    return g_palette;
}

HBRUSH windowBgBrush() { rebuildPalette(); return g_windowBrush; }
HBRUSH cardBgBrush() { rebuildPalette(); return g_cardBrush; }
HBRUSH editBgBrush() { rebuildPalette(); return g_editBrush; }
HBRUSH controlBgBrush() { rebuildPalette(); return g_controlBrush; }

// ---------------------------------------------------------------------------
// Drawing helpers
// ---------------------------------------------------------------------------
static inline Color toColor(COLORREF c, BYTE alpha = 255) {
    return Color(alpha, GetRValue(c), GetGValue(c), GetBValue(c));
}

static COLORREF blendColor(COLORREF a, COLORREF b, float t) {
    auto mix = [t](int x, int y) -> BYTE {
        int v = x + (int)((y - x) * t + 0.5f);
        if (v < 0) v = 0;
        if (v > 255) v = 255;
        return (BYTE)v;
    };
    return RGB(mix(GetRValue(a), GetRValue(b)), mix(GetGValue(a), GetGValue(b)), mix(GetBValue(a), GetBValue(b)));
}

static void addRoundRect(GraphicsPath& path, float x, float y, float w, float h, float r) {
    if (r * 2 > w) r = w / 2;
    if (r * 2 > h) r = h / 2;
    if (r < 0) r = 0;
    const float d = r * 2;
    path.AddArc(x, y, d, d, 180, 90);
    path.AddArc(x + w - d, y, d, d, 270, 90);
    path.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    path.AddArc(x, y + h - d, d, d, 90, 90);
    path.CloseFigure();
}

void fillRoundRect(HDC hdc, const RECT& rc, int radius, COLORREF fill, COLORREF border, float borderWidth) {
    if (!g_gdiplusReady) init();
    const float w = (float)(rc.right - rc.left);
    const float h = (float)(rc.bottom - rc.top);
    if (w <= 0 || h <= 0) return;
    Graphics g(hdc);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    GraphicsPath path;
    const float inset = (border != NO_COLOR) ? 0.5f : 0.0f;
    addRoundRect(path, (float)rc.left + inset, (float)rc.top + inset, w - inset * 2, h - inset * 2, (float)radius);
    if (fill != NO_COLOR) {
        SolidBrush brush(toColor(fill));
        g.FillPath(&brush, &path);
    }
    if (border != NO_COLOR && borderWidth > 0) {
        Pen pen(toColor(border), borderWidth);
        pen.SetAlignment(PenAlignmentCenter);
        g.DrawPath(&pen, &path);
    }
}

void fillSolid(HDC hdc, const RECT& rc, COLORREF color) {
    const COLORREF oldBk = SetBkColor(hdc, color);
    RECT r = rc;
    ExtTextOutW(hdc, 0, 0, ETO_OPAQUE, &r, NULL, 0, NULL);
    SetBkColor(hdc, oldBk);
}

void drawText(HDC hdc, const wchar_t* text, const RECT& rc, COLORREF color, HFONT font, UINT flags) {
    HGDIOBJ oldFont = SelectObject(hdc, font);
    const int oldMode = SetBkMode(hdc, TRANSPARENT);
    const COLORREF oldColor = SetTextColor(hdc, color);
    RECT r = rc;
    DrawTextW(hdc, text, -1, &r, flags);
    SetTextColor(hdc, oldColor);
    SetBkMode(hdc, oldMode);
    SelectObject(hdc, oldFont);
}

SIZE measureText(HDC hdc, const wchar_t* text, HFONT font) {
    SIZE size = { 0, 0 };
    HGDIOBJ oldFont = SelectObject(hdc, font);
    GetTextExtentPoint32W(hdc, text, (int)wcslen(text), &size);
    SelectObject(hdc, oldFont);
    return size;
}

// ---------------------------------------------------------------------------
// Custom painted buttons / check boxes / radio buttons
// ---------------------------------------------------------------------------
enum ControlKind { KindButton = 1, KindCheck = 2, KindRadio = 3, KindGroupBox = 4 };

struct CtlState {
    bool hover = false;
    bool pressed = false;
};
static std::map<HWND, CtlState> g_state;

ButtonVariant buttonVariant(int ctrlId) {
    switch (ctrlId) {
    case IDBUTTON_OK:                // 2: main dialog "Đóng"
    case IDC_BUTTON_CONVERT_BUTTON:  // 1087: "Chuyển mã"
    case IDC_BUTTON_ABOUT_CLOSE:     // 1088: About dialog "Đóng"
    case IDC_BUTTON_SPECIAL_CLOSE:   // 1095: special cases dialog "Đóng"
    case IDC_BUTTON_TRAY_CLOSE:      // 1114: tray icon dialog "Đóng"
        return ButtonPrimary;
    case IDBUTTON_EXIT:
        return ButtonDanger;
    default:
        return ButtonSecondary;
    }
}

// A control inside a tab page (page dialog is a child of the main dialog).
static bool isPageChild(HWND hwnd) {
    HWND parent = GetParent(hwnd);
    if (!parent) return false;
    wchar_t cls[32] = { 0 };
    GetClassNameW(parent, cls, 32);
    if (wcscmp(cls, L"#32770") != 0) return false;
    HWND grand = GetParent(parent);
    if (!grand) return false;
    wchar_t cls2[32] = { 0 };
    GetClassNameW(grand, cls2, 32);
    return wcscmp(cls2, L"#32770") == 0;
}

// Text shown by skinned buttons. Live language switches store the translated
// caption here instead of paying a WM_SETTEXT round-trip per control; the
// native control text stays the original (Vietnamese) label.
static std::map<HWND, std::wstring> g_textOverride;

static void controlText(HWND hwnd, wchar_t* buf, int cap) {
    auto it = g_textOverride.find(hwnd);
    if (it != g_textOverride.end()) {
        wcsncpy_s(buf, cap, it->second.c_str(), _TRUNCATE);
        return;
    }
    GetWindowTextW(hwnd, buf, cap);
}

void setControlText(HWND ctrl, const wchar_t* text) {
    if (!ctrl) return;
    if (text && text[0]) g_textOverride[ctrl] = text;
    else g_textOverride.erase(ctrl);
    InvalidateRect(ctrl, NULL, FALSE);
}

static void paintCheckOrRadio(HWND hwnd, HDC hdc, int kind, const CtlState& st, bool onCard) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    const Palette& p = palette();
    const bool enabled = IsWindowEnabled(hwnd) != FALSE;
    const bool focused = GetFocus() == hwnd;
    wchar_t text[512] = { 0 };
    controlText(hwnd, text, 512);

    fillSolid(hdc, rc, onCard ? p.cardBg : p.windowBg);

    const int box = scale(16);
    const int x = scale(1);
    const int y = rc.top + ((rc.bottom - rc.top) - box) / 2;
    const bool checked = SendMessageW(hwnd, BM_GETCHECK, 0, 0) == BST_CHECKED;
    const float px = (float)dpi() / 96.0f;

    if (kind == KindCheck) {
        const COLORREF border = checked ? (enabled ? p.accent : p.textDisabled) : (!enabled ? p.textDisabled : (st.hover ? p.accent : p.controlBorder));
        const COLORREF fill = checked ? (enabled ? p.accent : p.textDisabled) : p.controlBg;
        RECT br = { x, y, x + box, y + box };
        fillRoundRect(hdc, br, scale(4), fill, border, 1.1f * px);
        if (checked) {
            Graphics g(hdc);
            g.SetSmoothingMode(SmoothingModeAntiAlias);
            Pen pen(toColor(enabled ? p.accentText : p.cardBg), 1.8f * px);
            pen.SetStartCap(LineCapRound);
            pen.SetEndCap(LineCapRound);
            pen.SetLineJoin(LineJoinRound);
            PointF pts[3] = {
                { x + box * 0.26f, y + box * 0.52f },
                { x + box * 0.43f, y + box * 0.70f },
                { x + box * 0.75f, y + box * 0.31f }
            };
            g.DrawLines(&pen, pts, 3);
        }
    } else {
        Graphics g(hdc);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        const float inset = 1.0f * px;
        RectF ell((float)x + inset, (float)y + inset, (float)box - inset * 2, (float)box - inset * 2);
        if (checked) {
            SolidBrush fill(toColor(enabled ? p.accent : p.textDisabled));
            g.FillEllipse(&fill, ell);
            const float dot = box * 0.32f;
            RectF inner(x + (box - dot) / 2.0f, y + (box - dot) / 2.0f, dot, dot);
            SolidBrush dotBrush(toColor(enabled ? p.accentText : p.cardBg));
            g.FillEllipse(&dotBrush, inner);
        } else {
            SolidBrush bg(toColor(p.controlBg));
            g.FillEllipse(&bg, ell);
            const COLORREF border = !enabled ? p.textDisabled : (st.hover ? p.accent : p.controlBorder);
            Pen pen(toColor(border), 1.2f * px);
            g.DrawEllipse(&pen, ell);
        }
    }

    RECT tr = { x + box + scale(9), rc.top, rc.right, rc.bottom };
    drawText(hdc, text, tr, enabled ? p.text : p.textDisabled, fontRegular(),
        DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    if (focused) {
        RECT fr = { x - scale(3), y - scale(3), x + box + scale(3), y + box + scale(3) };
        fillRoundRect(hdc, fr, scale(6), NO_COLOR, p.accent, 1.5f * px);
    }
}

static void paintGroupBox(HWND hwnd, HDC hdc, bool onCard) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    const Palette& p = palette();
    const bool enabled = IsWindowEnabled(hwnd) != FALSE;
    const COLORREF surface = onCard ? p.cardBg : p.windowBg;
    fillSolid(hdc, rc, surface);

    wchar_t text[256] = { 0 };
    controlText(hwnd, text, 256);
    const float px = (float)dpi() / 96.0f;
    const int splitY = scale(8);
    RECT frame = { rc.left + scale(1), rc.top + splitY, rc.right - scale(1), rc.bottom - scale(1) };
    if (frame.bottom <= frame.top) return;
    fillRoundRect(hdc, frame, scale(8), NO_COLOR, p.cardBorder, 1.0f * px);
    if (text[0]) {
        SIZE ts = measureText(hdc, text, fontRegular());
        RECT tr = { rc.left + scale(10), rc.top, rc.left + scale(10) + ts.cx + scale(10), rc.top + scale(16) };
        fillSolid(hdc, tr, surface);
        RECT trText = { rc.left + scale(15), rc.top, rc.left + scale(15) + ts.cx + scale(4), rc.top + scale(16) };
        drawText(hdc, text, trText, enabled ? p.textSecondary : p.textDisabled, fontRegular(),
            DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    }
}

// Small vector icons for the icon-only buttons (three dots, refresh, browse, pick).
static bool drawButtonIcon(HDC hdc, int ctrlId, const RECT& br, COLORREF color, float px) {
    if (ctrlId == IDC_BUTTON_TRAY_ICON_CUSTOM) {
        Graphics g(hdc);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        const float cx = (br.left + br.right) / 2.0f;
        const float cy = (br.top + br.bottom) / 2.0f;
        const Color col(255, GetRValue(color), GetGValue(color), GetBValue(color));
        Pen pen(col, 1.6f * px);
        pen.SetStartCap(LineCapRound);
        pen.SetEndCap(LineCapRound);
        pen.SetLineJoin(LineJoinRound);
        // pencil body (diagonal) + short nib and cap strokes
        g.DrawLine(&pen, cx - 2.8f * px, cy + 3.4f * px, cx + 3.6f * px, cy - 3.0f * px);
        g.DrawLine(&pen, cx - 4.4f * px, cy + 4.8f * px, cx - 3.0f * px, cy + 3.4f * px);
        g.DrawLine(&pen, cx - 4.4f * px, cy + 4.8f * px, cx - 2.6f * px, cy + 4.2f * px);
        g.DrawLine(&pen, cx + 2.2f * px, cy - 4.6f * px, cx + 4.4f * px, cy - 2.4f * px);
        return true;
    }
    if (ctrlId != IDC_BUTTON_SPECIAL_CASES && ctrlId != IDC_BUTTON_SPECIAL_REFRESH &&
        ctrlId != IDC_BUTTON_SPECIAL_BROWSE && ctrlId != IDC_BUTTON_SPECIAL_PICK) {
        return false;
    }
    Graphics g(hdc);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    const float cx = (br.left + br.right) / 2.0f;
    const float cy = (br.top + br.bottom) / 2.0f;
    const Color col(255, GetRValue(color), GetGValue(color), GetBValue(color));

    if (ctrlId == IDC_BUTTON_SPECIAL_CASES) {
        SolidBrush b(col);
        const float r = 1.7f * px;
        for (int i = -1; i <= 1; i++) {
            g.FillEllipse(&b, cx + i * 6.0f * px - r, cy - r, r * 2, r * 2);
        }
        return true;
    }
    if (ctrlId == IDC_BUTTON_SPECIAL_REFRESH) {
        Pen pen(col, 1.5f * px);
        pen.SetStartCap(LineCapRound);
        pen.SetEndCap(LineCapRound);
        pen.SetLineJoin(LineJoinRound);
        const float r = 4.8f * px;
        const float endDeg = 240.0f;
        g.DrawArc(&pen, cx - r, cy - r, r * 2, r * 2, -40.0f, 280.0f);
        const float a = endDeg * 3.14159265f / 180.0f;
        const float ex = cx + r * cosf(a);
        const float ey = cy + r * sinf(a);
        // tangent direction (clockwise sweep), arrow head points backwards along it
        const float bx = sinf(a), by = -cosf(a);
        const float len = 4.4f * px;
        for (int s = -1; s <= 1; s += 2) {
            const float ang = 0.45f * (float)s;
            const float hx = bx * cosf(ang) - by * sinf(ang);
            const float hy = bx * sinf(ang) + by * cosf(ang);
            g.DrawLine(&pen, ex, ey, ex - hx * len, ey - hy * len);
        }
        return true;
    }
    if (ctrlId == IDC_BUTTON_SPECIAL_BROWSE) {
        Pen pen(col, 1.4f * px);
        pen.SetLineJoin(LineJoinRound);
        pen.SetStartCap(LineCapRound);
        pen.SetEndCap(LineCapRound);
        PointF pts[6] = {
            { cx - 6.0f * px, cy + 4.4f * px },
            { cx - 6.0f * px, cy - 3.8f * px },
            { cx - 1.6f * px, cy - 3.8f * px },
            { cx - 0.2f * px, cy - 1.6f * px },
            { cx + 6.0f * px, cy - 1.6f * px },
            { cx + 6.0f * px, cy + 4.4f * px }
        };
        g.DrawLines(&pen, pts, 6);
        g.DrawLine(&pen, cx - 6.0f * px, cy + 4.4f * px, cx + 6.0f * px, cy + 4.4f * px);
        return true;
    }
    if (ctrlId == IDC_BUTTON_SPECIAL_PICK) {
        Pen pen(col, 1.4f * px);
        pen.SetStartCap(LineCapRound);
        pen.SetEndCap(LineCapRound);
        const float r = 3.8f * px;
        g.DrawEllipse(&pen, cx - r, cy - r, r * 2, r * 2);
        g.DrawLine(&pen, cx, cy - 6.4f * px, cx, cy - r - 0.8f * px);
        g.DrawLine(&pen, cx, cy + r + 0.8f * px, cx, cy + 6.4f * px);
        g.DrawLine(&pen, cx - 6.4f * px, cy, cx - r - 0.8f * px, cy);
        g.DrawLine(&pen, cx + r + 0.8f * px, cy, cx + 6.4f * px, cy);
        return true;
    }
    return false;
}

static void paintButton(HWND hwnd, HDC hdc, const CtlState& st, bool onCard) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    const Palette& p = palette();
    const bool enabled = IsWindowEnabled(hwnd) != FALSE;
    const bool focused = GetFocus() == hwnd;
    wchar_t text[256] = { 0 };
    controlText(hwnd, text, 256);

    fillSolid(hdc, rc, onCard ? p.cardBg : p.windowBg);

    RECT br = rc;
    InflateRect(&br, -scale(1), -scale(1));
    const int radius = scale(8);
    const ButtonVariant variant = buttonVariant(GetDlgCtrlID(hwnd));
    const float px = (float)dpi() / 96.0f;

    if (variant == ButtonPrimary) {
        const COLORREF base = enabled ? p.accent : p.textDisabled;
        COLORREF fill = base;
        if (enabled) {
            if (st.pressed) fill = blendColor(base, RGB(0, 0, 0), 0.16f);
            else if (st.hover) fill = blendColor(base, RGB(255, 255, 255), 0.14f);
        }
        fillRoundRect(hdc, br, radius, fill, NO_COLOR);
        RECT tr = br;
        tr.left += scale(4);
        tr.right -= scale(4);
        const COLORREF tc = enabled ? p.accentText : p.cardBg;
        drawText(hdc, text, tr, tc, fontSemibold(), DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        if (focused) {
            RECT fr = br;
            InflateRect(&fr, -scale(4), -scale(4));
            fillRoundRect(hdc, fr, radius - scale(2), NO_COLOR, tc, 1.2f * px);
        }
    } else if (variant == ButtonGhost) {
        if (st.pressed) fillRoundRect(hdc, br, radius, p.buttonPressed, NO_COLOR);
        else if (st.hover) fillRoundRect(hdc, br, radius, p.hoverSoft, NO_COLOR);
        drawText(hdc, text, br, enabled ? p.text : p.textDisabled, fontRegular(),
            DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        if (focused) {
            RECT fr = br;
            InflateRect(&fr, -scale(2), -scale(2));
            DrawFocusRect(hdc, &fr);
        }
    } else {
        const COLORREF bg = !enabled ? p.cardBg : (st.pressed ? p.buttonPressed : (st.hover ? p.buttonHover : p.buttonBg));
        const COLORREF border = !enabled ? p.cardBorder : (st.hover ? blendColor(p.buttonBorder, p.text, 0.25f) : p.buttonBorder);
        fillRoundRect(hdc, br, radius, bg, border, 1.0f * px);
        const int cid = GetDlgCtrlID(hwnd);
        const bool isSwatch = (cid == IDC_BUTTON_TRAY_E_FILL_COLOR || cid == IDC_BUTTON_TRAY_E_BORDER_COLOR ||
            cid == IDC_BUTTON_TRAY_V_FILL_COLOR || cid == IDC_BUTTON_TRAY_V_BORDER_COLOR);
        if (isSwatch) {
            const DWORD_PTR prop = (DWORD_PTR)GetPropW(hwnd, L"ViColor");
            COLORREF sw = prop ? (COLORREF)(prop - 1) : RGB(255, 255, 255);
            if (!enabled) sw = blendColor(sw, p.cardBg, 0.55f);
            RECT sr = br;
            InflateRect(&sr, -scale(6), -scale(5));
            if (sr.right > sr.left && sr.bottom > sr.top) {
                fillRoundRect(hdc, sr, scale(5), sw, p.controlBorder, 1.0f * px);
            }
        } else {
            const COLORREF tc = !enabled ? p.textDisabled : (variant == ButtonDanger ? p.danger : p.text);
            if (!drawButtonIcon(hdc, cid, br, tc, px)) {
                drawText(hdc, text, br, tc, fontRegular(), DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
            }
        }
        if (focused) {
            RECT fr = br;
            InflateRect(&fr, -scale(4), -scale(4));
            fillRoundRect(hdc, fr, radius - scale(2), NO_COLOR, p.accent, 1.2f * px);
        }
    }
}

static void paintControl(HWND hwnd, HDC hdc, int kind, const CtlState& st, bool onCard) {
    if (kind == KindButton) paintButton(hwnd, hdc, st, onCard);
    else if (kind == KindGroupBox) paintGroupBox(hwnd, hdc, onCard);
    else paintCheckOrRadio(hwnd, hdc, kind, st, onCard);
}

static LRESULT CALLBACK skinSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam,
    UINT_PTR /*id*/, DWORD_PTR refData) {
    const int kind = (int)(refData & 0xFF);
    const bool onCard = (refData & 0x100) != 0;
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        paintControl(hwnd, hdc, kind, g_state[hwnd], onCard);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_PRINTCLIENT: {
        paintControl(hwnd, (HDC)wParam, kind, g_state[hwnd], onCard);
        return 0;
    }
    case WM_MOUSEMOVE: {
        CtlState& st = g_state[hwnd];
        if (!st.hover) {
            st.hover = true;
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        break;
    }
    case WM_MOUSELEAVE: {
        CtlState& st = g_state[hwnd];
        if (st.hover || st.pressed) {
            st.hover = false;
            st.pressed = false;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        break;
    }
    case WM_LBUTTONDOWN:
        if (IsWindowEnabled(hwnd)) {
            g_state[hwnd].pressed = true;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        break;
    case WM_LBUTTONUP:
        if (g_state[hwnd].pressed) {
            g_state[hwnd].pressed = false;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        break;
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
    case WM_ENABLE:
        InvalidateRect(hwnd, NULL, FALSE);
        break;
    case WM_SETTEXT:
        // An explicit SetWindowText (e.g. "+ Sửa" in the Macro dialog) wins
        // over any cached translated caption.
        g_textOverride.erase(hwnd);
        InvalidateRect(hwnd, NULL, FALSE);
        break;
    case BM_SETCHECK:
    case BM_SETSTATE: {
        LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
        InvalidateRect(hwnd, NULL, FALSE);
        return r;
    }
    case WM_NCDESTROY:
        g_state.erase(hwnd);
        g_textOverride.erase(hwnd);
        RemoveWindowSubclass(hwnd, skinSubclassProc, 1);
        break;
    default:
        break;
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

void skin(HWND ctrl, bool onCard) {
    if (!ctrl || !IsWindow(ctrl)) return;
    const LONG_PTR style = GetWindowLongPtrW(ctrl, GWL_STYLE);
    const LONG_PTR type = style & BS_TYPEMASK;
    int kind = KindButton;
    if (type == BS_CHECKBOX || type == BS_AUTOCHECKBOX) kind = KindCheck;
    else if (type == BS_RADIOBUTTON || type == BS_AUTORADIOBUTTON) kind = KindRadio;
    else if (type == BS_GROUPBOX) kind = KindGroupBox;
    else if (type != BS_PUSHBUTTON && type != BS_DEFPUSHBUTTON && type != BS_PUSHBOX) return;
    DWORD_PTR refData = (DWORD_PTR)kind | (onCard ? 0x100 : 0);
    if (!SetWindowSubclass(ctrl, skinSubclassProc, 1, refData)) return;
    InvalidateRect(ctrl, NULL, TRUE);
}

void skin(HWND ctrl) {
    if (!ctrl || !IsWindow(ctrl)) return;
    skin(ctrl, isPageChild(ctrl));
}

void prepareDialog(HWND hDlg, bool onCard) {
    if (!hDlg) return;
    for (HWND c = GetWindow(hDlg, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) {
        wchar_t cls[32] = { 0 };
        GetClassNameW(c, cls, 32);
        if (_wcsicmp(cls, L"Button") == 0) {
            skin(c, onCard);
        } else {
            SendMessageW(c, WM_SETFONT, (WPARAM)fontRegular(), FALSE);
            if (_wcsicmp(cls, L"Static") == 0) {
                LONG_PTR st = GetWindowLongPtr(c, GWL_STYLE);
                SetWindowLongPtr(c, GWL_STYLE, st | SS_CENTERIMAGE);
            }
        }
    }
}

} // namespace UIStyle
