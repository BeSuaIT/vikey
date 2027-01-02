/*----------------------------------------------------------
OpenKey - The Cross platform Open source Vietnamese Keyboard application.

Copyright (C) 2019 Mai Vu Tuyen
Contact: maivutuyen.91@gmail.com
Github: https://github.com/tuyenvm/OpenKey
Fanpage: https://www.facebook.com/OpenKeyVN

This file is belong to the OpenKey project, Win32 version
which is released under GPL license.
You can fork, modify, improve this program. If you
redistribute your new version, it MUST be open source.
-----------------------------------------------------------*/
#include "ConvertToolDialog.h"
#include "stdafx.h"
#include "AppDelegate.h"
#include "UITheme.h"
#include "UIStyle.h"

static Uint16 _lastKeyCode;

ConvertToolDialog::ConvertToolDialog(const HINSTANCE & hInstance, const int & resourceId)
	: BaseDialog(hInstance, resourceId) {
}

ConvertToolDialog::~ConvertToolDialog() {
}

INT_PTR ConvertToolDialog::eventProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	switch (uMsg) {
	case WM_INITDIALOG:
		this->hDlg = hDlg;
		initDialog();
		return TRUE;
	case WM_CLOSE:
		AppDelegate::getInstance()->closeDialog(this);
		return TRUE;
	case WM_ERASEBKGND: {
		HDC hdc = (HDC)wParam;
		RECT rc;
		GetClientRect(hDlg, &rc);
		FillRect(hdc, &rc, UIStyle::windowBgBrush());
		return TRUE;
	}
	case WM_PAINT: {
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(hDlg, &ps);
		FillRect(hdc, &ps.rcPaint, UIStyle::windowBgBrush());
		if (rcKeyField.right > rcKeyField.left) {
			const UIStyle::Palette& p = UIStyle::palette();
			const float px = (float)UIStyle::dpi() / 96.0f;
			const bool focused = keyFocused && checkKey && IsWindowEnabled(checkKey);
			UIStyle::fillRoundRect(hdc, rcKeyField, UIStyle::scale(8), p.editBg,
				focused ? p.accent : p.controlBorder, focused ? 1.5f * px : 1.0f * px);
		}
		EndPaint(hDlg, &ps);
		return TRUE;
	}
	case WM_CTLCOLORSTATIC:
	case WM_CTLCOLORBTN: {
		const UIStyle::Palette& p = UIStyle::palette();
		HDC hdc = (HDC)wParam;
		SetBkMode(hdc, TRANSPARENT);
		SetTextColor(hdc, p.text);
		SetBkColor(hdc, p.windowBg);
		return (INT_PTR)UIStyle::windowBgBrush();
	}
	case WM_CTLCOLOREDIT:
	case WM_CTLCOLORLISTBOX: {
		const UIStyle::Palette& p = UIStyle::palette();
		HDC hdc = (HDC)wParam;
		SetTextColor(hdc, p.text);
		SetBkColor(hdc, p.editBg);
		return (INT_PTR)UIStyle::editBgBrush();
	}
	case WM_COMMAND: {
		int wmId = LOWORD(wParam);
		switch (wmId) {
		case IDM_EXIT:
		case IDOK:
		case IDBUTTON_OK:
			AppDelegate::getInstance()->closeDialog(this);
			break;
		case IDC_BUTTON_CONVERT_SWITCH:
			onSwitchButton();
			break;
		case IDC_BUTTON_CONVERT_BUTTON:
			onConvertButton();
			break;
		default:
			if (HIWORD(wParam) == CBN_SELCHANGE) {
				this->onComboBoxSelected((HWND)lParam, LOWORD(wParam));
			}
			else if (HIWORD(wParam) == BN_CLICKED) {
				this->onCheckboxClicked((HWND)lParam);
			}
			else if (HIWORD(wParam) == EN_CHANGE) {
				_lastKeyCode = OpenKeyManager::_lastKeyCode;
				if (_lastKeyCode > 0) {
					OpenKeyManager::_lastKeyCode = 0;
					this->onCharacter((HWND)lParam, _lastKeyCode);
				}
			}
			else if (HIWORD(wParam) == EN_SETFOCUS && (HWND)lParam == checkKey) {
				keyFocused = true;
				InvalidateRect(hDlg, &rcKeyField, FALSE);
			}
			else if (HIWORD(wParam) == EN_KILLFOCUS && (HWND)lParam == checkKey) {
				keyFocused = false;
				InvalidateRect(hDlg, &rcKeyField, FALSE);
			}
			break;
		}
		break;
	}
	}
	return FALSE;
}

void ConvertToolDialog::initDialog() {
	//dialog icon
	SET_DIALOG_ICON(IDI_APP_ICON);

	//code table
	comboboxSource = GetDlgItem(hDlg, IDC_COMBO_TABLE_CODE_SRC);
	comboboxDest = GetDlgItem(hDlg, IDC_COMBO_TABLE_CODE_DST);

	vector<LPCTSTR>& tableCode = OpenKeyManager::getTableCode();
	for (int i = 0; i < tableCode.size(); i++) {
		wstring text = tr(wstring(tableCode[i]));
		SendMessage(comboboxSource, CB_ADDSTRING, i, reinterpret_cast<LPARAM>(text.c_str()));
		SendMessage(comboboxDest, CB_ADDSTRING, i, reinterpret_cast<LPARAM>(text.c_str()));
	}

	checkAllCaps = GetDlgItem(hDlg, IDC_CHECK_All_CAPS);
	checkNonAllCaps = GetDlgItem(hDlg, IDC_CHECK_NON_ALL_CAPS);
	checkRemoveMark = GetDlgItem(hDlg, IDC_CHECK_REMOVE_MARK);
	checkCapsEarchWord = GetDlgItem(hDlg, IDC_CHECK_EACH_WORD);
	checkCapsFirstLetter = GetDlgItem(hDlg, IDC_CHECK_CAPS_FIRST_LETTER);
	checkAlertWhenCompleted = GetDlgItem(hDlg, IDC_CHECK_ALERT_WHEN_COMPLETED);

	checkConvertClipboard = GetDlgItem(hDlg, IDC_CHECK_CONVERT_CLIPBOARD);
	checkCtrl = GetDlgItem(hDlg, IDC_CHECK_SWITCH_KEY_CTRL);
	checkAlt = GetDlgItem(hDlg, IDC_CHECK_SWITCH_KEY_ALT);
	checkWin = GetDlgItem(hDlg, IDC_CHECK_SWITCH_KEY_WIN);
	checkShift = GetDlgItem(hDlg, IDC_CHECK_SWITCH_KEY_SHIFT);

	checkKey = GetDlgItem(hDlg, IDC_SWITCH_KEY_KEY);

	UIStyle::init();
	UIStyle::prepareDialog(hDlg, false);
	layout();

	fillData();
	applyTheme();
	localizeDialog(hDlg);
}

static inline int CS(int v) { return UIStyle::scale(v); }

HWND ConvertToolDialog::findChild(HWND parent, const wchar_t* cls, const wchar_t* textPrefix) {
	for (HWND c = GetWindow(parent, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) {
		wchar_t ccls[32] = { 0 };
		GetClassNameW(c, ccls, 32);
		if (_wcsicmp(ccls, cls) != 0) continue;
		wchar_t txt[256] = { 0 };
		GetWindowTextW(c, txt, 255);
		if (wcsncmp(txt, textPrefix, wcslen(textPrefix)) == 0) return c;
	}
	return NULL;
}

void ConvertToolDialog::layout() {
	RECT wr = { 0, 0, CS(460), CS(378) };
	const DWORD style = (DWORD)GetWindowLongPtr(hDlg, GWL_STYLE);
	const DWORD exStyle = (DWORD)GetWindowLongPtr(hDlg, GWL_EXSTYLE);
	AdjustWindowRectEx(&wr, style, FALSE, exStyle);
	const int fullW = wr.right - wr.left;
	const int fullH = wr.bottom - wr.top;
	MONITORINFO mi = { sizeof(mi) };
	HMONITOR mon = MonitorFromWindow(hDlg, MONITOR_DEFAULTTOPRIMARY);
	if (GetMonitorInfoW(mon, &mi)) {
		int x = mi.rcWork.left + (mi.rcWork.right - mi.rcWork.left - fullW) / 2;
		int y = mi.rcWork.top + (mi.rcWork.bottom - mi.rcWork.top - fullH) / 2;
		SetWindowPos(hDlg, NULL, x, y, fullW, fullH, SWP_NOZORDER | SWP_NOACTIVATE);
	} else {
		SetWindowPos(hDlg, NULL, 0, 0, fullW, fullH, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
	}

	auto mv = [&](HWND c, int x, int y, int w, int h) {
		if (c) SetWindowPos(c, NULL, CS(x), CS(y), CS(w), CS(h), SWP_NOZORDER | SWP_NOACTIVATE);
	};

	// group boxes
	mv(findChild(hDlg, L"Button", L"Tùy chọn chung"), 20, 16, 420, 116);
	mv(findChild(hDlg, L"Button", L"Lựa chọn"), 20, 148, 420, 160);

	// group 1 rows
	mv(checkAllCaps, 36, 40, 190, 22);
	mv(checkNonAllCaps, 36, 68, 190, 22);
	mv(checkRemoveMark, 36, 96, 190, 22);
	mv(checkCapsFirstLetter, 242, 40, 190, 22);
	mv(checkCapsEarchWord, 242, 68, 190, 22);
	mv(checkAlertWhenCompleted, 242, 96, 194, 22);

	// group 2 rows
	mv(checkConvertClipboard, 36, 172, 280, 22);
	mv(findChild(hDlg, L"Static", L"Phím chuyển mã nhanh:"), 36, 200, 134, 26);
	mv(checkCtrl, 172, 200, 50, 26);
	mv(checkAlt, 224, 200, 46, 26);
	mv(checkWin, 272, 200, 50, 26);
	mv(checkShift, 324, 200, 58, 26);

	rcKeyField = { CS(388), CS(200), CS(424), CS(226) };
	if (checkKey) {
		LONG_PTR st = GetWindowLongPtr(checkKey, GWL_STYLE);
		st &= ~(LONG_PTR)WS_BORDER;
		SetWindowLongPtr(checkKey, GWL_STYLE, st);
		// keep the edit window inside the rounded frame so its square corners
		// stay hidden on the same-coloured field fill (see MainControlDialog::placeField)
		const int inset = CS(4);
		const int ww = (rcKeyField.right - rcKeyField.left) - inset * 2;
		const int wh = (rcKeyField.bottom - rcKeyField.top) - inset * 2;
		SetWindowPos(checkKey, NULL, rcKeyField.left + inset, rcKeyField.top + inset, ww, wh, SWP_NOZORDER | SWP_NOACTIVATE);
		SendMessageW(checkKey, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(CS(2), CS(2)));
	}

	mv(findChild(hDlg, L"Static", L"Bảng mã nguồn"), 36, 238, 180, 18);
	mv(findChild(hDlg, L"Static", L"Bảng mã đích"), 250, 238, 180, 18);
	const int ch = CS(30);
	SetWindowPos(comboboxSource, NULL, CS(36), CS(258), CS(150), ch, SWP_NOZORDER | SWP_NOACTIVATE);
	SetWindowPos(comboboxDest, NULL, CS(250), CS(258), CS(150), ch, SWP_NOZORDER | SWP_NOACTIVATE);
	const int swY = CS(258) + (ch - CS(28)) / 2;
	SetWindowPos(GetDlgItem(hDlg, IDC_BUTTON_CONVERT_SWITCH), NULL, CS(194), swY, CS(48), CS(28), SWP_NOZORDER | SWP_NOACTIVATE);

	// bottom buttons: "Đóng" (secondary) and "Chuyển mã" (primary)
	mv(GetDlgItem(hDlg, IDOK), 236, 326, 84, 32);
	mv(GetDlgItem(hDlg, IDC_BUTTON_CONVERT_BUTTON), 328, 326, 112, 32);
}

void ConvertToolDialog::applyTheme() {
	UITheme::apply(hDlg, UITheme::resolveDark(vDarkMode));
	RedrawWindow(hDlg, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

void ConvertToolDialog::fillData() {
	SendMessage(comboboxSource, CB_SETCURSEL, convertToolFromCode, 0);
	SendMessage(comboboxDest, CB_SETCURSEL, convertToolToCode, 0);

	SendMessage(checkAllCaps, BM_SETCHECK, convertToolToAllCaps ? 1 : 0, 0);
	SendMessage(checkNonAllCaps, BM_SETCHECK, convertToolToAllNonCaps ? 1 : 0, 0);
	SendMessage(checkRemoveMark, BM_SETCHECK, convertToolRemoveMark ? 1 : 0, 0);
	SendMessage(checkCapsEarchWord, BM_SETCHECK, convertToolToCapsEachWord ? 1 : 0, 0);
	SendMessage(checkCapsFirstLetter, BM_SETCHECK, convertToolToCapsFirstLetter ? 1 : 0, 0);
	SendMessage(checkAlertWhenCompleted, BM_SETCHECK, convertToolDontAlertWhenCompleted ? 0 : 1, 0);

	SendMessage(checkConvertClipboard, BM_SETCHECK, 1, 0);
	EnableWindow(checkConvertClipboard, false);
	SendMessage(checkCtrl, BM_SETCHECK, HAS_CONTROL(convertToolHotKey) ? 1 : 0, 0);
	SendMessage(checkAlt, BM_SETCHECK, HAS_OPTION(convertToolHotKey) ? 1 : 0, 0);
	SendMessage(checkWin, BM_SETCHECK, HAS_COMMAND(convertToolHotKey) ? 1 : 0, 0);
	SendMessage(checkShift, BM_SETCHECK, HAS_SHIFT(convertToolHotKey) ? 1 : 0, 0);
	setSwitchKeyText(checkKey, (convertToolHotKey >> 24) & 0xFF);
}

void ConvertToolDialog::setSwitchKeyText(const HWND & hWnd, const UINT16 & keyCode) {
	if (keyCode == KEY_SPACE) {
		SetWindowText(hWnd, _T("Space"));
	} else if (keyCode == 0xFE) {
		SetWindowText(hWnd, _T(""));
	} else {
		Uint16 key[] = { keyCode, 0 };
		SetWindowText(hWnd, (LPCWSTR)&key);
	}
}

void ConvertToolDialog::setLogic(const HWND & exceptWnd) {
	if (exceptWnd != checkAllCaps) {
		SendMessage(checkAllCaps, BM_SETCHECK, 0, 0); 
		APP_SET_DATA(convertToolToAllCaps, 0);
	}
	if (exceptWnd != checkNonAllCaps) {
		SendMessage(checkNonAllCaps, BM_SETCHECK, 0, 0);
		APP_SET_DATA(convertToolToAllNonCaps, 0);
	}
	if (exceptWnd != checkCapsEarchWord) {
		SendMessage(checkCapsEarchWord, BM_SETCHECK, 0, 0); 
		APP_SET_DATA(convertToolToCapsEachWord, 0);
	}
	if (exceptWnd != checkCapsFirstLetter) {
		SendMessage(checkCapsFirstLetter, BM_SETCHECK, 0, 0);
		APP_SET_DATA(convertToolToCapsFirstLetter, 0);
	}
}

void ConvertToolDialog::onComboBoxSelected(const HWND & hCombobox, const int & comboboxId) {
	if (hCombobox == comboboxSource) {
		APP_SET_DATA(convertToolFromCode, (int)SendMessage(hCombobox, CB_GETCURSEL, 0, 0));
	} else if (hCombobox == comboboxDest) {
		APP_SET_DATA(convertToolToCode, (int)SendMessage(hCombobox, CB_GETCURSEL, 0, 0));
	}
	saveConfigFile();
}

void ConvertToolDialog::onCheckboxClicked(const HWND & hWnd) {
	int val = 0;
	if (hWnd == checkCtrl) {
		val = (int)SendMessage(checkCtrl, BM_GETCHECK, 0, 0);
		convertToolHotKey &= (~0x100);
		convertToolHotKey |= val << 8;
		APP_SET_DATA(convertToolHotKey, convertToolHotKey);
	} else if (hWnd == checkAlt) {
		val = (int)SendMessage(checkAlt, BM_GETCHECK, 0, 0);
		convertToolHotKey &= (~0x200);
		convertToolHotKey |= val << 9;
		APP_SET_DATA(convertToolHotKey, convertToolHotKey);
	} else if (hWnd == checkWin) {
		val = (int)SendMessage(checkWin, BM_GETCHECK, 0, 0);
		convertToolHotKey &= (~0x400);
		convertToolHotKey |= val << 10;
		APP_SET_DATA(convertToolHotKey, convertToolHotKey);
	} else if (hWnd == checkShift) {
		val = (int)SendMessage(checkShift, BM_GETCHECK, 0, 0);
		convertToolHotKey &= (~0x800);
		convertToolHotKey |= val << 11;
		APP_SET_DATA(convertToolHotKey, convertToolHotKey);
	} else if (hWnd == checkAllCaps) {
		val = SendMessage(hWnd, BM_GETCHECK, 0, 0) ? 1 : 0;
		APP_SET_DATA(convertToolToAllCaps, val);
		setLogic(hWnd);
	} else if (hWnd == checkNonAllCaps) {
		val = SendMessage(hWnd, BM_GETCHECK, 0, 0) ? 1 : 0;
		APP_SET_DATA(convertToolToAllNonCaps, val);
		setLogic(hWnd);
	} else if (hWnd == checkRemoveMark) {
		val = SendMessage(hWnd, BM_GETCHECK, 0, 0) ? 1 : 0;
		APP_SET_DATA(convertToolRemoveMark, val);
	} else if (hWnd == checkCapsEarchWord) {
		val = SendMessage(hWnd, BM_GETCHECK, 0, 0) ? 1 : 0;
		APP_SET_DATA(convertToolToCapsEachWord, val);
		setLogic(hWnd);
	} else if (hWnd == checkCapsFirstLetter) {
		val = SendMessage(hWnd, BM_GETCHECK, 0, 0) ? 1 : 0;
		APP_SET_DATA(convertToolToCapsFirstLetter, val);
		setLogic(hWnd);
	} else if (hWnd == checkAlertWhenCompleted) {
		val = SendMessage(hWnd, BM_GETCHECK, 0, 0) ? 0 : 1;
		APP_SET_DATA(convertToolDontAlertWhenCompleted, val);
	}

	SystemTrayHelper::updateData();
	saveConfigFile();
}

void ConvertToolDialog::onCharacter(const HWND& hWnd, const UINT16 & keyCode) {
	if (keyCode == 0) return;
	if (hWnd == checkKey) {
		UINT16 code = GET_SWITCH_KEY(convertToolHotKey);
		if (keyCode == VK_DELETE || keyCode == VK_BACK) {
			code = 0xFE;
		} else if (keyCodeToCharacter(keyCode) != 0) {
			code = keyCode;
		}
	
		convertToolHotKey &= 0xFFFFFF00;
		convertToolHotKey |= code;
		convertToolHotKey &= 0x00FFFFFF;
		convertToolHotKey |= ((unsigned int)code << 24);
		APP_SET_DATA(convertToolHotKey, convertToolHotKey);
		setSwitchKeyText(hWnd, code);
		SystemTrayHelper::updateData();
		saveConfigFile();
	}
}

void ConvertToolDialog::onSwitchButton() {
	int temp = convertToolFromCode;
	APP_SET_DATA(convertToolFromCode, convertToolToCode);
	APP_SET_DATA(convertToolToCode, temp);
	fillData();
	saveConfigFile();
}

void ConvertToolDialog::onConvertButton() {
	if (OpenKeyHelper::quickConvert()) {
		//alert when complete
		if (!convertToolDontAlertWhenCompleted) {
			TCHAR msg[256];
			LoadString(hInstance, IDS_STRING_CONVERT_COMPLETED, msg, 256);
			MessageBox(this->hDlg, msg, _T("ViKey"), MB_OK);
		}
	}
}