/*----------------------------------------------------------
ViKey - Bộ gõ Tiếng Việt nguồn mở (fork từ OpenKey)

Light / dark theme helper for the Win32 dialogs (Windows 10 1809+).
Uses the DWM dark title bar attribute and the documented/uxtheme dark
theme names so standard controls (buttons, check boxes, combo boxes,
list boxes, tabs) are rendered dark without owner drawing.
-----------------------------------------------------------*/
#pragma once
#include <windows.h>
#include <uxtheme.h>
#include <dwmapi.h>

#pragma comment(lib, "dwmapi.lib")

namespace UITheme {

inline COLORREF bgColor() { return RGB(30, 30, 30); }
inline COLORREF editBgColor() { return RGB(45, 45, 45); }
inline COLORREF textColor() { return RGB(240, 240, 240); }

struct State {
	bool dark = false;
	HBRUSH bgBrush = nullptr;
	HBRUSH editBrush = nullptr;
};

inline State& state() {
	static State s;
	return s;
}

typedef int (WINAPI *SetPreferredAppModeFn)(int);
typedef BOOL (WINAPI *AllowDarkModeForWindowFn)(HWND, BOOL);
typedef void (WINAPI *FlushMenuThemesFn)();

inline HMODULE uxthemeModule() {
	static HMODULE h = nullptr;
	if (!h) {
		h = GetModuleHandleW(L"uxtheme.dll");
		if (!h) h = LoadLibraryW(L"uxtheme.dll");
	}
	return h;
}

inline SetPreferredAppModeFn setPreferredAppMode() {
	static SetPreferredAppModeFn fn = nullptr;
	static bool init = false;
	if (!init) {
		init = true;
		if (HMODULE h = uxthemeModule())
			fn = (SetPreferredAppModeFn)GetProcAddress(h, MAKEINTRESOURCEA(135));
	}
	return fn;
}

inline AllowDarkModeForWindowFn allowDarkModeForWindow() {
	static AllowDarkModeForWindowFn fn = nullptr;
	static bool init = false;
	if (!init) {
		init = true;
		if (HMODULE h = uxthemeModule())
			fn = (AllowDarkModeForWindowFn)GetProcAddress(h, MAKEINTRESOURCEA(133));
	}
	return fn;
}

inline FlushMenuThemesFn flushMenuThemes() {
	static FlushMenuThemesFn fn = nullptr;
	static bool init = false;
	if (!init) {
		init = true;
		if (HMODULE h = uxthemeModule())
			fn = (FlushMenuThemesFn)GetProcAddress(h, MAKEINTRESOURCEA(136));
	}
	return fn;
}

inline void updateBrushes(bool dark) {
	State& s = state();
	if (s.dark == dark && s.bgBrush) return;
	if (s.bgBrush) {
		DeleteObject(s.bgBrush);
		DeleteObject(s.editBrush);
		s.bgBrush = nullptr;
		s.editBrush = nullptr;
	}
	s.dark = dark;
	if (dark) {
		s.bgBrush = CreateSolidBrush(bgColor());
		s.editBrush = CreateSolidBrush(editBgColor());
	}
}

inline BOOL CALLBACK themeChild(HWND hwnd, LPARAM lParam) {
	const bool dark = lParam != 0;
	if (auto allow = allowDarkModeForWindow()) allow(hwnd, TRUE);
	wchar_t cls[64] = { 0 };
	GetClassNameW(hwnd, cls, 64);
	const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
	const bool isGroupBox = _wcsicmp(cls, L"Button") == 0 && (style & 0xF) == BS_GROUPBOX;
	if (dark) {
		if (isGroupBox) {
			//themed group boxes draw their caption with the light theme text color
			//(black); leave them unthemed so WM_CTLCOLORSTATIC gives white text
			SetWindowTheme(hwnd, L"", L"");
		} else if (_wcsicmp(cls, L"ComboBox") == 0 || _wcsicmp(cls, L"Edit") == 0) {
			SetWindowTheme(hwnd, L"DarkMode_CFD", nullptr);
		} else {
			SetWindowTheme(hwnd, L"DarkMode_Explorer", nullptr);
		}
	} else {
		if (isGroupBox) SetWindowTheme(hwnd, L"", L"");
		else SetWindowTheme(hwnd, nullptr, nullptr);
	}
	InvalidateRect(hwnd, nullptr, TRUE);
	return TRUE;
}

inline void apply(HWND hWnd, bool dark) {
	updateBrushes(dark);
	//PreferredAppMode: 2 = ForceDark, 3 = ForceLight
	if (auto fn = setPreferredAppMode()) fn(dark ? 2 : 3);
	if (auto flush = flushMenuThemes()) flush();
	BOOL useDark = dark ? TRUE : FALSE;
	DwmSetWindowAttribute(hWnd, 20, &useDark, sizeof(useDark)); //DWMWA_USE_IMMERSIVE_DARK_MODE
	DwmSetWindowAttribute(hWnd, 19, &useDark, sizeof(useDark)); //older builds
	if (auto allow = allowDarkModeForWindow()) allow(hWnd, TRUE);
	EnumChildWindows(hWnd, themeChild, dark ? 1 : 0);
	SendMessageTimeout(hWnd, WM_THEMECHANGED, 0, 0, SMTO_ABORTIFHUNG, 1000, nullptr);
	RedrawWindow(hWnd, nullptr, nullptr, RDW_ERASE | RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_FRAME);
}

inline bool isDark() { return state().dark; }

// Reads the Windows "app mode" setting (Settings > Personalization > Colors).
// Returns true when Windows itself is configured to use dark mode for apps.
inline bool systemUsesDarkApps() {
	DWORD value = 1;
	DWORD size = sizeof(value);
	HKEY key = nullptr;
	if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", 0, KEY_READ, &key) == ERROR_SUCCESS) {
		RegQueryValueExW(key, L"AppsUseLightTheme", nullptr, nullptr, (LPBYTE)&value, &size);
		RegCloseKey(key);
	}
	return value == 0;
}

// vDarkMode values: 0 = light, 1 = dark, 2 = follow Windows.
inline bool resolveDark(int darkMode) {
	if (darkMode == 2) return systemUsesDarkApps();
	return darkMode != 0;
}

inline HBRUSH windowBrush() { return state().dark ? state().bgBrush : nullptr; }

//Return value is the brush to use for WM_CTLCOLOR* messages (NULL = default).
inline HBRUSH onCtlColor(HDC hdc, UINT msg) {
	State& s = state();
	if (!s.dark) return nullptr;
	if (msg == WM_CTLCOLOREDIT) {
		SetTextColor(hdc, textColor());
		SetBkColor(hdc, editBgColor());
		return s.editBrush;
	}
	SetTextColor(hdc, textColor());
	SetBkColor(hdc, bgColor());
	if (msg == WM_CTLCOLORSTATIC) SetBkMode(hdc, TRANSPARENT);
	return s.bgBrush;
}

} // namespace UITheme
