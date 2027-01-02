/*----------------------------------------------------------
ViKey - Bộ gõ Tiếng Việt nguồn mở (fork từ OpenKey)

UIStyle: flat, rounded, anti-aliased look for the Win32 settings dialog.
Draws custom buttons / check boxes / radio buttons (via window subclassing)
and provides small GDI+ / GDI helpers used by the dialog painting code.
-----------------------------------------------------------*/
#pragma once
#include <windows.h>

namespace UIStyle {

// GDI+ startup; call once before drawing.
void init();

// Subclass a standard button / check box / radio button / group box so it is
// painted by us (the native control still handles clicks, check state and focus).
// onCard = true when the control sits on a card surface (cardBg), false for the
// window background (windowBg). The one-argument overload guesses from the parent.
void skin(HWND ctrl);
void skin(HWND ctrl, bool onCard);

// Sets the caption painted for a skinned button without sending WM_SETTEXT
// (fast live language switching); pass NULL/empty to fall back to native text.
void setControlText(HWND ctrl, const wchar_t* text);

// Applies the Segoe UI 9 font and the custom skin to every direct child of a
// dialog (used by the secondary dialogs: About, Macro, Convert tool).
void prepareDialog(HWND hDlg, bool onCard);

struct Palette {
    COLORREF windowBg;
    COLORREF cardBg;
    COLORREF cardBorder;
    COLORREF text;
    COLORREF textSecondary;
    COLORREF textDisabled;
    COLORREF accent;
    COLORREF accentText;
    COLORREF accentSoft;
    COLORREF controlBg;
    COLORREF controlBorder;
    COLORREF buttonBg;
    COLORREF buttonBorder;
    COLORREF buttonHover;
    COLORREF buttonPressed;
    COLORREF danger;
    COLORREF hoverSoft;
    COLORREF editBg;
    COLORREF trackBg;
    COLORREF pillBg;
    COLORREF pillBorder;
};

const Palette& palette();
bool isDark();
int dpi();
int scale(int value); // value in 96-dpi pixels -> current DPI pixels

HFONT fontRegular();
HFONT fontSemibold();
HFONT fontSubtitle(); // 10 pt
HFONT fontTitle();    // 24 pt semibold (About dialog)

// Drawing helpers. NO_COLOR means "do not fill / no border".
const COLORREF NO_COLOR = 0xFFFFFFFFu;

void fillSolid(HDC hdc, const RECT& rc, COLORREF color);
void fillRoundRect(HDC hdc, const RECT& rc, int radius, COLORREF fill, COLORREF border = NO_COLOR, float borderWidth = 1.0f);
void drawText(HDC hdc, const wchar_t* text, const RECT& rc, COLORREF color, HFONT font, UINT flags);
SIZE measureText(HDC hdc, const wchar_t* text, HFONT font);

// Brushes for WM_CTLCOLOR* (recreated when the light/dark theme changes).
HBRUSH windowBgBrush();
HBRUSH cardBgBrush();
HBRUSH editBgBrush();
HBRUSH controlBgBrush();

// "Primary", "Secondary", "Ghost" or "Danger" push button style for a control ID.
enum ButtonVariant { ButtonPrimary, ButtonSecondary, ButtonGhost, ButtonDanger };
ButtonVariant buttonVariant(int ctrlId);

} // namespace UIStyle
