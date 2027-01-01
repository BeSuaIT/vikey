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

// Registers the "ViKeyDropdown" and "ViKeyDropdownPopup" window classes.
// Safe to call more than once. Must be called before a dialog that uses
// the control is created.
void registerClass(HINSTANCE hInstance);

} // namespace ViDropdown
