/*----------------------------------------------------------
ViKey - Bộ gõ Tiếng Việt nguồn mở (fork từ OpenKey)

ViDropdown: flat, rounded drop-down control replacing the native Win32
ComboBox in the settings dialogs.
-----------------------------------------------------------*/
#include "stdafx.h"
#include "ViDropdown.h"
#include "UIStyle.h"
#include "UITheme.h"

#undef min
#undef max

#include <windowsx.h>
#include <cwctype>
#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>
#include <objidl.h>
#include <unknwn.h>
#include <gdiplus.h>
#include <dwmapi.h>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "dwmapi.lib")

namespace ViDropdown {

static const wchar_t* kFieldClass = L"ViKeyDropdown";
static const wchar_t* kPopupClass = L"ViKeyDropdownPopup";
static HINSTANCE g_instance = NULL;
static bool g_registered = false;

static const UINT kMsgClosePopup = WM_APP + 0x51;

static inline int S(int v) { return UIStyle::scale(v); }
static inline float SC() { return (float)UIStyle::dpi() / 96.0f; }

static COLORREF blend(COLORREF a, COLORREF b, float t) {
    auto mix = [t](int x, int y) -> BYTE {
        int v = x + (int)((y - x) * t + 0.5f);
        if (v < 0) v = 0;
        if (v > 255) v = 255;
        return (BYTE)v;
    };
    return RGB(mix(GetRValue(a), GetRValue(b)), mix(GetGValue(a), GetGValue(b)), mix(GetBValue(a), GetBValue(b)));
}

struct Field {
    std::vector<std::wstring> items;
    std::vector<HICON> icons;        // not owned, parallel to items
    std::vector<LPARAM> itemData;    // CB_GETITEMDATA / CB_SETITEMDATA
    int selected = -1;
    int hot = -1;
    int scrollTop = 0;
    int visibleRows = 0;
    bool open = false;
    bool hover = false;
    bool focused = false;
    bool tracking = false;
    HWND hwnd = NULL;
    HWND popup = NULL;
    int dropWidth = 0;
};

struct PopupData {
    Field* field = NULL;
    bool closing = false;
    bool dragging = false;
    int dragOffset = 0;
};

static int rowHeightPx() { return S(32); }
static int rowPadPx() { return S(6); }

// ---------------------------------------------------------------------------
// Geometry helpers
// ---------------------------------------------------------------------------
static int hitTestItem(Field* f, int y) {
    const int pad = rowPadPx();
    const int rowH = rowHeightPx();
    if (y < pad) return -1;
    const int row = (y - pad) / rowH;
    const int vis = f->visibleRows > 0 ? f->visibleRows : (int)f->items.size();
    if (row < 0 || row >= vis) return -1;
    const int idx = f->scrollTop + row;
    if (idx < 0 || idx >= (int)f->items.size()) return -1;
    return idx;
}

static void ensureVisible(Field* f) {
    if (!f || f->items.empty()) return;
    const int n = (int)f->items.size();
    const int vis = f->visibleRows > 0 ? f->visibleRows : n;
    if (f->hot < f->scrollTop) f->scrollTop = f->hot;
    if (f->hot >= f->scrollTop + vis) f->scrollTop = f->hot - vis + 1;
    const int maxTop = std::max(0, n - vis);
    if (f->scrollTop < 0) f->scrollTop = 0;
    if (f->scrollTop > maxTop) f->scrollTop = maxTop;
}

static void scrollList(Field* f, int deltaRows) {
    if (!f || f->items.empty()) return;
    const int n = (int)f->items.size();
    const int vis = f->visibleRows > 0 ? f->visibleRows : n;
    if (n <= vis) return;
    const int maxTop = n - vis;
    int nt = f->scrollTop + deltaRows;
    if (nt < 0) nt = 0;
    if (nt > maxTop) nt = maxTop;
    if (nt == f->scrollTop) return;
    f->scrollTop = nt;
    if (f->hot < nt) f->hot = nt;
    if (f->hot >= nt + vis) f->hot = nt + vis - 1;
    if (f->popup) InvalidateRect(f->popup, NULL, FALSE);
    if (f->hwnd) InvalidateRect(f->hwnd, NULL, FALSE);
}

struct ScrollMetrics {
    int trackTop, trackH, thumbY, thumbH, trackX, thumbW;
};

static ScrollMetrics getScrollMetrics(Field* f, int w, int h) {
    ScrollMetrics m = { 0, 0, 0, 0, 0, 0 };
    const int total = (int)f->items.size();
    const int vis = f->visibleRows > 0 ? f->visibleRows : total;
    if (total <= vis) return m;
    const int padV = rowPadPx();
    m.trackTop = padV;
    m.trackH = h - padV * 2;
    m.trackX = w - S(12);
    m.thumbW = S(6);
    int th = (int)((long long)m.trackH * vis / total);
    const int minThumb = S(26);
    if (th < minThumb) th = minThumb;
    if (th > m.trackH) th = m.trackH;
    m.thumbH = th;
    const int maxScroll = total - vis;
    const int travel = m.trackH - m.thumbH;
    m.thumbY = m.trackTop + (maxScroll > 0 ? travel * f->scrollTop / maxScroll : 0);
    return m;
}

static void drawChevron(HDC hdc, int cx, int cy, bool up, COLORREF color, float px) {
    using namespace Gdiplus;
    Graphics g(hdc);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    Pen pen(Color(255, GetRValue(color), GetGValue(color), GetBValue(color)), 1.6f * px);
    pen.SetStartCap(LineCapRound);
    pen.SetEndCap(LineCapRound);
    pen.SetLineJoin(LineJoinRound);
    const float w = 4.6f * px;
    const float h = 2.6f * px;
    const float dir = up ? -1.0f : 1.0f;
    PointF pts[3] = {
        { (float)cx - w, (float)cy - h * dir },
        { (float)cx,     (float)cy + h * dir },
        { (float)cx + w, (float)cy - h * dir }
    };
    g.DrawLines(&pen, pts, 3);
}

static void drawCheck(HDC hdc, int cx, int cy, COLORREF color, float px) {
    using namespace Gdiplus;
    Graphics g(hdc);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    Pen pen(Color(255, GetRValue(color), GetGValue(color), GetBValue(color)), 1.8f * px);
    pen.SetStartCap(LineCapRound);
    pen.SetEndCap(LineCapRound);
    pen.SetLineJoin(LineJoinRound);
    PointF pts[3] = {
        { (float)cx - 4.0f * px, (float)cy + 0.0f * px },
        { (float)cx - 1.0f * px, (float)cy + 3.2f * px },
        { (float)cx + 4.2f * px, (float)cy - 3.4f * px }
    };
    g.DrawLines(&pen, pts, 3);
}

// ---------------------------------------------------------------------------
// Painting
// ---------------------------------------------------------------------------
static void paintField(Field* f, HDC hdc) {
    RECT rc;
    GetClientRect(f->hwnd, &rc);
    const int w = rc.right - rc.left;
    const int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return;

    const UIStyle::Palette& p = UIStyle::palette();
    const bool enabled = IsWindowEnabled(f->hwnd) != FALSE;
    const float px = SC();
    const int radius = S(8);

    HDC mem = CreateCompatibleDC(hdc);
    HBITMAP bmp = CreateCompatibleBitmap(hdc, w, h);
    HGDIOBJ oldBmp = SelectObject(mem, bmp);

    const COLORREF bg = enabled ? p.editBg : p.controlBg;
    UIStyle::fillSolid(mem, rc, bg);

    COLORREF border = p.controlBorder;
    float borderW = 1.0f * px;
    if (!enabled) {
        border = p.cardBorder;
    } else if (f->open || f->focused) {
        border = p.accent;
        borderW = 1.5f * px;
    } else if (f->hover) {
        border = blend(p.controlBorder, p.text, 0.35f);
    }
    UIStyle::fillRoundRect(mem, rc, radius, bg, border, borderW);

    const wchar_t* text = (f->selected >= 0 && f->selected < (int)f->items.size()) ? f->items[f->selected].c_str() : L"";
    RECT tr = { S(12), 0, w - S(36), h };
    HICON selIcon = (f->selected >= 0 && f->selected < (int)f->icons.size()) ? f->icons[f->selected] : NULL;
    if (selIcon) {
        const int isz = S(16);
        DrawIconEx(mem, S(10), (h - isz) / 2, selIcon, isz, isz, 0, NULL, DI_NORMAL);
        tr.left = S(32);
        if (!enabled) {
            // indicate disabled state for the icon with a light alpha wash is overkill;
            // the text colour change below is enough
        }
    }
    UIStyle::drawText(mem, text, tr, enabled ? p.text : p.textDisabled, UIStyle::fontRegular(),
        DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);

    const COLORREF chevColor = !enabled ? p.textDisabled : (f->open ? p.accent : p.textSecondary);
    drawChevron(mem, w - S(18), h / 2, f->open, chevColor, px);

    BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
    SelectObject(mem, oldBmp);
    DeleteObject(bmp);
    DeleteDC(mem);
}

static void paintPopup(PopupData* pd, HDC hdc) {
    Field* f = pd->field;
    if (!f) return;
    RECT rc;
    GetClientRect(f->popup, &rc);
    const int w = rc.right;
    const int h = rc.bottom;
    if (w <= 0 || h <= 0) return;

    const UIStyle::Palette& p = UIStyle::palette();
    const float px = SC();
    HDC mem = CreateCompatibleDC(hdc);
    HBITMAP bmp = CreateCompatibleBitmap(hdc, w, h);
    HGDIOBJ oldBmp = SelectObject(mem, bmp);

    UIStyle::fillSolid(mem, rc, p.cardBg);
    UIStyle::fillRoundRect(mem, rc, S(10), p.cardBg, p.cardBorder, 1.0f * px);

    const int padV = rowPadPx();
    const int padH = S(4);
    const int rowH = rowHeightPx();
    const int total = (int)f->items.size();
    const int vis = (f->visibleRows > 0) ? f->visibleRows : total;
    const bool hasScroll = (total > vis);
    const int rowRight = w - padH - (hasScroll ? S(10) : 0);
    for (int j = 0; j < vis; j++) {
        const int i = f->scrollTop + j;
        if (i < 0 || i >= total) break;
        RECT row = { padH, padV + j * rowH, rowRight, padV + (j + 1) * rowH };
        const bool hot = (i == f->hot);
        const bool sel = (i == f->selected);
        if (hot) {
            UIStyle::fillRoundRect(mem, row, S(6), p.accentSoft, UIStyle::NO_COLOR);
        }
        RECT tr = { row.left + S(10), row.top, row.right - S(34), row.bottom };
        HICON ic = (i < (int)f->icons.size()) ? f->icons[i] : NULL;
        if (ic) {
            const int isz = S(16);
            DrawIconEx(mem, row.left + S(8), row.top + ((row.bottom - row.top) - isz) / 2, ic, isz, isz, 0, NULL, DI_NORMAL);
            tr.left = row.left + S(30);
        }
        const COLORREF tc = sel ? p.accent : p.text;
        UIStyle::drawText(mem, f->items[i].c_str(), tr, tc,
            sel ? UIStyle::fontSemibold() : UIStyle::fontRegular(),
            DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        if (sel) {
            drawCheck(mem, row.right - S(18), (row.top + row.bottom) / 2, p.accent, px);
        }
    }
    if (hasScroll) {
        const ScrollMetrics sm = getScrollMetrics(f, w, h);
        RECT track = { sm.trackX, sm.trackTop, sm.trackX + sm.thumbW, sm.trackTop + sm.trackH };
        UIStyle::fillRoundRect(mem, track, S(3), p.hoverSoft, UIStyle::NO_COLOR);
        RECT thumb = { sm.trackX, sm.thumbY, sm.trackX + sm.thumbW, sm.thumbY + sm.thumbH };
        UIStyle::fillRoundRect(mem, thumb, S(3), p.controlBorder, UIStyle::NO_COLOR);
    }

    BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
    SelectObject(mem, oldBmp);
    DeleteObject(bmp);
    DeleteDC(mem);
}

// ---------------------------------------------------------------------------
// Open / close / choose
// ---------------------------------------------------------------------------
static void closePopup(Field* f) {
    if (!f || !f->open) return;
    f->open = false;
    HWND p = f->popup;
    f->popup = NULL;
    if (p && IsWindow(p)) {
        PopupData* pd = (PopupData*)GetWindowLongPtrW(p, GWLP_USERDATA);
        if (pd) pd->closing = true;
        if (GetCapture() == p) ReleaseCapture();
        DestroyWindow(p);
    }
    if (f->hwnd && IsWindow(f->hwnd)) InvalidateRect(f->hwnd, NULL, FALSE);
}

static void choose(Field* f, int idx) {
    if (!f || idx < 0 || idx >= (int)f->items.size()) return;
    const bool changed = (idx != f->selected);
    f->selected = idx;
    if (f->hwnd) InvalidateRect(f->hwnd, NULL, FALSE);
    if (changed) {
        HWND parent = GetParent(f->hwnd);
        if (parent) {
            SendMessageW(parent, WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(f->hwnd), CBN_SELCHANGE), (LPARAM)f->hwnd);
        }
    }
}

static void openPopup(Field* f) {
    if (!f || f->open || f->items.empty() || !IsWindowEnabled(f->hwnd)) return;

    HDC hdc = GetDC(f->hwnd);
    int maxText = 0;
    bool hasIcons = false;
    for (size_t i = 0; i < f->items.size(); i++) {
        SIZE sz = UIStyle::measureText(hdc, f->items[i].c_str(), UIStyle::fontSemibold());
        if (sz.cx > maxText) maxText = sz.cx;
        if (i < f->icons.size() && f->icons[i]) hasIcons = true;
    }
    ReleaseDC(f->hwnd, hdc);

    RECT frc;
    GetWindowRect(f->hwnd, &frc);
    const int fieldW = frc.right - frc.left;
    const int textPad = hasIcons ? S(96) : S(78);
    int w = std::max(fieldW, std::min(maxText + textPad, S(500)));
    if (f->dropWidth > 0) w = std::max(w, f->dropWidth);
    const int total = (int)f->items.size();
    const int maxVisible = 10;
    f->visibleRows = std::min(total, maxVisible);
    const int h = rowPadPx() * 2 + f->visibleRows * rowHeightPx();

    MONITORINFO mi = { sizeof(mi) };
    GetMonitorInfoW(MonitorFromWindow(f->hwnd, MONITOR_DEFAULTTONEAREST), &mi);
    int x = frc.left;
    if (x + w > mi.rcWork.right) x = mi.rcWork.right - w;
    if (x < mi.rcWork.left) x = mi.rcWork.left;
    int y = frc.bottom + S(4);
    if (y + h > mi.rcWork.bottom) {
        const int above = frc.top - S(4) - h;
        if (above >= mi.rcWork.top) y = above;
        else y = mi.rcWork.bottom - h;
    }

    HWND owner = GetAncestor(f->hwnd, GA_ROOT);
    f->popup = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kPopupClass, L"", WS_POPUP,
        x, y, w, h, owner, NULL, g_instance, f);
    if (!f->popup) return;

    f->open = true;
    f->hot = (f->selected >= 0 && f->selected < total) ? f->selected : 0;
    f->scrollTop = 0;
    ensureVisible(f);

    // Rounded corners: DWM on Windows 11, region fallback on older systems.
    DWORD pref = 2; // DWMWCP_ROUND
    HRESULT hr = DwmSetWindowAttribute(f->popup, 33 /*DWMWA_WINDOW_CORNER_PREFERENCE*/, &pref, sizeof(pref));
    if (FAILED(hr)) {
        HRGN rgn = CreateRoundRectRgn(0, 0, w + 1, h + 1, S(20), S(20));
        SetWindowRgn(f->popup, rgn, TRUE);
    }

    ShowWindow(f->popup, SW_SHOWNOACTIVATE);
    SetCapture(f->popup);
    InvalidateRect(f->hwnd, NULL, FALSE);
    InvalidateRect(f->popup, NULL, FALSE);
}

// ---------------------------------------------------------------------------
// Popup window
// ---------------------------------------------------------------------------
static LRESULT CALLBACK PopupProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    PopupData* pd = (PopupData*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (msg) {
    case WM_NCCREATE: {
        CREATESTRUCTW* cs = (CREATESTRUCTW*)lParam;
        pd = new PopupData();
        pd->field = (Field*)cs->lpCreateParams;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)pd);
        return TRUE;
    }
    case WM_NCDESTROY: {
        if (pd) {
            if (pd->field && pd->field->popup == hwnd) pd->field->popup = NULL;
            delete pd;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        }
        break;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        if (pd) paintPopup(pd, hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_MOUSEMOVE: {
        if (pd && pd->field) {
            Field* f = pd->field;
            RECT rc;
            GetClientRect(hwnd, &rc);
            const int x = GET_X_LPARAM(lParam);
            const int y = GET_Y_LPARAM(lParam);
            const ScrollMetrics sm = getScrollMetrics(f, rc.right, rc.bottom);
            if (pd->dragging) {
                // drag the scroll thumb
                if (sm.trackH > 0) {
                    const int total = (int)f->items.size();
                    const int vis = f->visibleRows > 0 ? f->visibleRows : total;
                    const int maxTop = std::max(0, total - vis);
                    const int travel = sm.trackH - sm.thumbH;
                    const int minY = sm.trackTop - S(20);
                    const int maxY = sm.trackTop + sm.trackH + S(20);
                    int my = y;
                    if (my < minY) my = minY;
                    if (my > maxY) my = maxY;
                    int newThumbY = my - pd->dragOffset;
                    if (newThumbY < sm.trackTop) newThumbY = sm.trackTop;
                    if (newThumbY > sm.trackTop + travel) newThumbY = sm.trackTop + travel;
                    const int newTop = (travel > 0) ? (int)((long long)(newThumbY - sm.trackTop) * maxTop / travel) : 0;
                    if (newTop != f->scrollTop) {
                        f->scrollTop = std::max(0, std::min(newTop, maxTop));
                        if (f->hot < f->scrollTop) f->hot = f->scrollTop;
                        if (f->hot >= f->scrollTop + vis) f->hot = f->scrollTop + vis - 1;
                        InvalidateRect(hwnd, NULL, FALSE);
                    }
                }
                return 0;
            }
            if (sm.trackH > 0 && x >= rc.right - S(18)) return 0;
            const int idx = hitTestItem(f, y);
            if (idx != f->hot) {
                f->hot = idx;
                InvalidateRect(hwnd, NULL, FALSE);
            }
        }
        return 0;
    }
    case WM_LBUTTONUP: {
        if (pd && pd->dragging) {
            pd->dragging = false;
            return 0;
        }
        return 0;
    }
    case WM_LBUTTONDOWN: {
        if (pd && pd->field) {
            Field* f = pd->field;
            const int x = GET_X_LPARAM(lParam);
            const int y = GET_Y_LPARAM(lParam);
            RECT rc;
            GetClientRect(hwnd, &rc);
            POINT pt = { x, y };
            if (PtInRect(&rc, pt)) {
                const int total = (int)f->items.size();
                const ScrollMetrics sm = getScrollMetrics(f, rc.right, rc.bottom);
                const bool hasScroll = sm.trackH > 0;
                if (hasScroll && x >= rc.right - S(18)) {
                    if (y >= sm.thumbY && y < sm.thumbY + sm.thumbH) {
                        // start dragging the thumb
                        pd->dragging = true;
                        pd->dragOffset = y - sm.thumbY;
                        return 0;
                    }
                    // click on the track: page up / page down
                    const int page = f->visibleRows > 0 ? f->visibleRows : 1;
                    scrollList(f, ((y < sm.trackTop + sm.trackH / 2) ? -page : page));
                    return 0;
                }
                const int idx = hitTestItem(f, y);
                if (idx >= 0) choose(f, idx);
            }
            closePopup(f);
        }
        return 0;
    }
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN: {
        if (pd && pd->field) closePopup(pd->field);
        return 0;
    }
    case WM_CAPTURECHANGED: {
        if (pd && pd->field && !pd->closing) {
            PostMessageW(pd->field->hwnd, kMsgClosePopup, 0, 0);
        }
        return 0;
    }
    case WM_MOUSEWHEEL: {
        if (pd && pd->field && pd->field->open && !pd->field->items.empty()) {
            const int delta = GET_WHEEL_DELTA_WPARAM(wParam);
            if (delta != 0) {
                const int rows = std::max(1, (std::abs(delta) / WHEEL_DELTA) * 3);
                scrollList(pd->field, delta > 0 ? -rows : rows);
            }
        }
        return 0;
    }
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ---------------------------------------------------------------------------
// Field window
// ---------------------------------------------------------------------------
static void invalidatePopup(Field* f) {
    if (f && f->popup && IsWindow(f->popup)) InvalidateRect(f->popup, NULL, FALSE);
}

static void moveHot(Field* f, int delta) {
    if (!f || f->items.empty()) return;
    int n = (int)f->items.size();
    int hot = (f->hot < 0) ? (delta > 0 ? 0 : n - 1) : f->hot + delta;
    hot = std::max(0, std::min(n - 1, hot));
    if (hot != f->hot) {
        f->hot = hot;
        ensureVisible(f);
        invalidatePopup(f);
    }
}

static LRESULT CALLBACK FieldProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    Field* f = (Field*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (msg) {
    case WM_NCCREATE: {
        f = new Field();
        f->hwnd = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)f);
        return TRUE;
    }
    case WM_NCDESTROY: {
        if (f) {
            closePopup(f);
            delete f;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        }
        break;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        if (f) paintField(f, hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_SIZE: {
        if (f && LOWORD(lParam) > 0 && HIWORD(lParam) > 0) {
            HRGN rgn = CreateRoundRectRgn(0, 0, LOWORD(lParam) + 1, HIWORD(lParam) + 1, S(16), S(16));
            SetWindowRgn(hwnd, rgn, TRUE);
        }
        if (f && f->open) closePopup(f);
        return 0;
    }
    case WM_MOUSEMOVE: {
        if (f && !f->hover) {
            f->hover = true;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        if (f && !f->tracking) {
            f->tracking = true;
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
        }
        return 0;
    }
    case WM_MOUSELEAVE: {
        if (f) {
            f->tracking = false;
            if (f->hover) {
                f->hover = false;
                InvalidateRect(hwnd, NULL, FALSE);
            }
        }
        return 0;
    }
    case WM_LBUTTONDOWN: {
        if (!f || !IsWindowEnabled(hwnd)) return 0;
        SetFocus(hwnd);
        if (f->open) closePopup(f);
        else openPopup(f);
        return 0;
    }
    case WM_SETFOCUS: {
        if (f) {
            f->focused = true;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }
    case WM_KILLFOCUS: {
        if (f) {
            f->focused = false;
            f->tracking = false;
            f->hover = false;
            closePopup(f);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }
    case WM_ENABLE: {
        if (f) {
            if (!wParam) closePopup(f);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }
    case WM_GETDLGCODE: {
        LONG code = DLGC_WANTARROWS | DLGC_WANTCHARS;
        if (f && f->open) {
            const MSG* m = (const MSG*)lParam;
            if (!m) {
                code |= DLGC_WANTALLKEYS;
            } else if (m->message == WM_KEYDOWN) {
                const UINT vk = (UINT)m->wParam;
                if (vk == VK_RETURN || vk == VK_ESCAPE || vk == VK_TAB || vk == VK_UP || vk == VK_DOWN ||
                    vk == VK_HOME || vk == VK_END || vk == VK_F4 || vk == VK_SPACE ||
                    vk == VK_PRIOR || vk == VK_NEXT) {
                    code |= DLGC_WANTALLKEYS;
                }
            }
        }
        return code;
    }
    case WM_SYSKEYDOWN: {
        if (f && IsWindowEnabled(hwnd) && (wParam == VK_DOWN || wParam == VK_UP)) {
            if (!f->open) openPopup(f);
            return 0;
        }
        break;
    }
    case WM_KEYDOWN: {
        if (!f || !IsWindowEnabled(hwnd)) break;
        const int n = (int)f->items.size();
        if (f->open) {
            switch (wParam) {
            case VK_UP: moveHot(f, -1); return 0;
            case VK_DOWN: moveHot(f, 1); return 0;
            case VK_PRIOR: { const int page = f->visibleRows > 0 ? f->visibleRows : 5; moveHot(f, -page); return 0; }
            case VK_NEXT: { const int page = f->visibleRows > 0 ? f->visibleRows : 5; moveHot(f, page); return 0; }
            case VK_HOME: if (n) { f->hot = 0; ensureVisible(f); invalidatePopup(f); } return 0;
            case VK_END: if (n) { f->hot = n - 1; ensureVisible(f); invalidatePopup(f); } return 0;
            case VK_RETURN: {
                const int hot = f->hot;
                closePopup(f);
                choose(f, hot);
                return 0;
            }
            case VK_ESCAPE:
            case VK_F4:
                closePopup(f);
                return 0;
            case VK_TAB: {
                closePopup(f);
                const BOOL prev = (GetKeyState(VK_SHIFT) & 0x8000) ? TRUE : FALSE;
                SendMessageW(GetParent(hwnd), WM_NEXTDLGCTL, prev, FALSE);
                return 0;
            }
            default:
                return 0;
            }
        }
        if (wParam == VK_DOWN || wParam == VK_UP || wParam == VK_F4) {
            openPopup(f);
            return 0;
        }
        break;
    }
    case WM_CHAR: {
        if (!f || !IsWindowEnabled(hwnd)) break;
        const wchar_t ch = (wchar_t)wParam;
        if (ch == L' ' || ch == L'\r') {
            if (!f->open) {
                openPopup(f);
                return 0;
            }
        }
        if (ch >= 32 && !f->open && !f->items.empty()) {
            const wchar_t up = (wchar_t)towupper(ch);
            const int n = (int)f->items.size();
            for (int k = 1; k <= n; k++) {
                const int idx = ((f->selected < 0 ? -1 : f->selected) + k) % n;
                if (!f->items[idx].empty() && (wchar_t)towupper(f->items[idx][0]) == up) {
                    choose(f, idx);
                    break;
                }
            }
            return 0;
        }
        if (f->open) return 0;
        break;
    }
    case WM_MOUSEWHEEL: {
        if (f && f->open && !f->items.empty()) {
            const int delta = GET_WHEEL_DELTA_WPARAM(wParam);
            if (delta != 0) {
                const int rows = std::max(1, (std::abs(delta) / WHEEL_DELTA) * 3);
                scrollList(f, delta > 0 ? -rows : rows);
            }
            return 0;
        }
        break;
    }
    case kMsgClosePopup: {
        if (f) closePopup(f);
        return 0;
    }
    // ---- ComboBox-compatible messages ----
    case CB_ADDSTRING: {
        if (!f) return CB_ERR;
        const wchar_t* s = (const wchar_t*)lParam;
        if (!s) return CB_ERR;
        f->items.push_back(s);
        f->icons.push_back(NULL);
        f->itemData.push_back(0);
        InvalidateRect(hwnd, NULL, FALSE);
        return (LRESULT)(f->items.size() - 1);
    }
    case CB_GETITEMDATA: {
        if (!f) return CB_ERR;
        const int idx = (int)wParam;
        if (idx < 0 || idx >= (int)f->itemData.size()) return CB_ERR;
        return f->itemData[idx];
    }
    case CB_SETITEMDATA: {
        if (!f) return CB_ERR;
        const int idx = (int)wParam;
        if (idx < 0 || idx >= (int)f->itemData.size()) return CB_ERR;
        f->itemData[idx] = lParam;
        return CB_OKAY;
    }
    case DDM_SETITEMICON: {
        if (!f) return 0;
        const int idx = (int)wParam;
        if (idx < 0 || idx >= (int)f->icons.size()) return 0;
        f->icons[idx] = (HICON)lParam;
        InvalidateRect(hwnd, NULL, FALSE);
        return 1;
    }
    case CB_GETCOUNT:
        return f ? (LRESULT)f->items.size() : 0;
    case CB_GETCURSEL:
        return f ? (LRESULT)f->selected : CB_ERR;
    case CB_SETCURSEL: {
        if (!f) return CB_ERR;
        const int idx = (int)wParam;
        if (idx < -1 || idx >= (int)f->items.size()) return CB_ERR;
        f->selected = idx;
        InvalidateRect(hwnd, NULL, FALSE);
        return CB_OKAY;
    }
    case CB_RESETCONTENT: {
        if (f) {
            closePopup(f);
            f->items.clear();
            f->icons.clear();
            f->itemData.clear();
            f->scrollTop = 0;
            f->visibleRows = 0;
            f->selected = -1;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return CB_OKAY;
    }
    case CB_GETLBTEXT: {
        if (!f) return CB_ERR;
        const int idx = (int)wParam;
        wchar_t* buf = (wchar_t*)lParam;
        if (idx < 0 || idx >= (int)f->items.size() || !buf) return CB_ERR;
        wcscpy_s(buf, f->items[idx].size() + 1, f->items[idx].c_str());
        return (LRESULT)wcslen(buf);
    }
    case CB_GETLBTEXTLEN: {
        if (!f) return CB_ERR;
        const int idx = (int)wParam;
        if (idx < 0 || idx >= (int)f->items.size()) return CB_ERR;
        return (LRESULT)f->items[idx].size();
    }
    case CB_SETDROPPEDWIDTH: {
        if (f) f->dropWidth = (int)wParam;
        return CB_OKAY;
    }
    case CB_SETITEMHEIGHT:
    case CB_GETITEMHEIGHT:
        return CB_OKAY;
    case CB_SHOWDROPDOWN: {
        if (f) {
            if (wParam) openPopup(f);
            else closePopup(f);
        }
        return 0;
    }
    case WM_SETFONT:
        return 0;
    case WM_GETFONT:
        return (LRESULT)UIStyle::fontRegular();
    case WM_GETTEXT: {
        if (!f || !wParam || !lParam) return 0;
        const wchar_t* text = (f->selected >= 0 && f->selected < (int)f->items.size()) ? f->items[f->selected].c_str() : L"";
        wcsncpy_s((wchar_t*)lParam, wParam, text, _TRUNCATE);
        return (LRESULT)wcslen((wchar_t*)lParam);
    }
    case WM_GETTEXTLENGTH: {
        if (!f) return 0;
        const wchar_t* text = (f->selected >= 0 && f->selected < (int)f->items.size()) ? f->items[f->selected].c_str() : L"";
        return (LRESULT)wcslen(text);
    }
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ---------------------------------------------------------------------------
// Registration
// ---------------------------------------------------------------------------
void registerClass(HINSTANCE hInstance) {
    if (g_registered) return;
    g_instance = hInstance ? hInstance : GetModuleHandleW(NULL);
    UIStyle::init();

    WNDCLASSEXW wc = { sizeof(wc) };
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = FieldProc;
    wc.hInstance = g_instance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;
    wc.lpszClassName = kFieldClass;
    RegisterClassExW(&wc);

    WNDCLASSEXW wcPopup = { sizeof(wcPopup) };
    wcPopup.style = CS_HREDRAW | CS_VREDRAW | CS_DROPSHADOW;
    wcPopup.lpfnWndProc = PopupProc;
    wcPopup.hInstance = g_instance;
    wcPopup.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcPopup.hbrBackground = NULL;
    wcPopup.lpszClassName = kPopupClass;
    RegisterClassExW(&wcPopup);

    g_registered = true;
}

} // namespace ViDropdown
