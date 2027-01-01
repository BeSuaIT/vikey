/*----------------------------------------------------------
ViKey - Bộ gõ Tiếng Việt nguồn mở (fork từ OpenKey)

TrayIconPainter: paints the customisable tray icon ("V" / "E" tile) with
user-chosen fill and border colours, and builds an HICON for the tray.
-----------------------------------------------------------*/
#pragma once
#include <windows.h>

namespace TrayIconPainter {

// Draws the tray icon inside a square of 'size' pixels at (x, y) on hdc.
void draw(HDC hdc, int x, int y, int size, bool vietnamese);

// Creates an icon (caller owns it and must DestroyIcon it).
HICON createIcon(bool vietnamese, int size = 32);

} // namespace TrayIconPainter
