/*----------------------------------------------------------
ViKey - Bộ gõ Tiếng Việt nguồn mở (fork từ OpenKey)

ViDropdown: a small owner-drawn drop-down selector used in place of the
native Win32 ComboBox so that the input fields and their drop-down menus
match the flat, rounded look of the rest of the settings dialog.
The window class is registered as "ViKeyDropdown" and accepts the
classic CB_* messages (CB_ADDSTRING, CB_SETCURSEL, CB_GETCURSEL, ...)
so the existing dialog code keeps working unchanged.
-----------------------------------------------------------*/
#pragma once
#include <windows.h>

namespace ViDropdown {

// Custom message: DDM_SETITEMICON  wParam = item index, lParam = HICON (not owned)
// The icon is drawn before the item text, both in the field and in the popup.
const UINT DDM_SETITEMICON = WM_USER + 0x60;

// Registers the "ViKeyDropdown" and "ViKeyDropdownPopup" window classes.
// Safe to call more than once. Must be called before a dialog that uses
// the control is created.
void registerClass(HINSTANCE hInstance);

} // namespace ViDropdown
