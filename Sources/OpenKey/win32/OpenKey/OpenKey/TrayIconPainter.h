/*----------------------------------------------------------
ViKey - Bộ gõ Tiếng Việt nguồn mở (fork từ OpenKey)

TrayIconPainter: paints the customisable tray icon (the bold "V" / "E"
glyph of the stock tray icons) in the user's chosen colour, with a
transparent background - no badge or frame around the letter.
-----------------------------------------------------------*/
#pragma once
#include <windows.h>

namespace TrayIconPainter {

// Colour currently used for the custom "V" (vietnamese = true) or "E" glyph.
COLORREF color(bool vietnamese);

// Draws the tray icon glyph inside a square of 'size' pixels at (x, y) on hdc.
void draw(HDC hdc, int x, int y, int size, bool vietnamese);

// Creates an icon (caller owns it and must DestroyIcon it).
HICON createIcon(bool vietnamese, int size = 32);

} // namespace TrayIconPainter
