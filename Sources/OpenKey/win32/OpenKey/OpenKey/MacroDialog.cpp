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
#include "MacroDialog.h"
#include "stdafx.h"
#include "AppDelegate.h"
#include "UITheme.h"
#include "UIStyle.h"
#include <commdlg.h>

#define MAX_MACRO_BUFFER 4096
#define BTN_ADD_TEXT _T("+ Thêm")
#define BTN_UPDATE_TEXT _T("+ Sửa")

static inline int S(int v) { return UIStyle::scale(v); }

MacroDialog::MacroDialog(const HINSTANCE & hInstance, const int & resourceId)
	: BaseDialog(hInstance, resourceId)  {
}

MacroDialog::~MacroDialog() {
}

INT_PTR MacroDialog::eventProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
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
		const UIStyle::Palette& p = UIStyle::palette();
		const float px = (float)UIStyle::dpi() / 96.0f;
		FillRect(hdc, &ps.rcPaint, UIStyle::windowBgBrush());
		auto frame = [&](const RECT& f, bool focused) {
			if (f.right > f.left) {
				UIStyle::fillRoundRect(hdc, f, S(8), p.editBg,
					focused ? p.accent : p.controlBorder, focused ? 1.5f * px : 1.0f * px);
			}
		};
		frame(rcNameField, focusedEdit == hMacroName);
		frame(rcContentField, focusedEdit == hMacroContent);
		frame(rcListField, listFocused);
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
	case WM_DRAWITEM: {
		LPDRAWITEMSTRUCT dis = (LPDRAWITEMSTRUCT)lParam;
		if (dis && dis->CtlID == IDC_LIST_MACRO_DATA) {
			const UIStyle::Palette& p = UIStyle::palette();
			HDC hdc = dis->hDC;
			RECT rc = dis->rcItem;
			UIStyle::fillSolid(hdc, rc, p.editBg);
			const bool sel = (dis->itemState & ODS_SELECTED) != 0;
			if (sel) {
				RECT pr = { rc.left + S(4), rc.top + S(2), rc.right - S(4), rc.bottom - S(2) };
				UIStyle::fillRoundRect(hdc, pr, S(6), p.accentSoft, UIStyle::NO_COLOR);
			}
			RECT sep = { rc.left + S(12), rc.bottom - S(1), rc.right - S(12), rc.bottom };
			UIStyle::fillSolid(hdc, sep, p.cardBorder);
			if (dis->itemID != (UINT)-1) {
				wchar_t name[1024] = { 0 };
				SendMessageW(dis->hwndItem, LB_GETTEXT, (WPARAM)dis->itemID, (LPARAM)name);
				wstring content;
				const int n = (int)macroText.size();
				const int srcIdx = n - 1 - (int)dis->itemID;
				if (srcIdx >= 0 && srcIdx < (int)macroContent.size()) {
					content = utf8ToWideString(macroContent[srcIdx]);
				}
				const int colX = rc.left + S(204);
				RECT rName = { rc.left + S(14), rc.top, colX - S(10), rc.bottom };
				RECT rContent = { colX, rc.top, rc.right - S(12), rc.bottom };
				UIStyle::drawText(hdc, name, rName, p.text, UIStyle::fontSemibold(),
					DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
				UIStyle::drawText(hdc, content.c_str(), rContent, p.textSecondary, UIStyle::fontRegular(),
					DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
			}
			return TRUE;
		}
		break;
	}
	case WM_COMMAND: {
		int wmId = LOWORD(wParam);
		switch (wmId) {
		case IDOK:
		case IDBUTTON_OK:
			AppDelegate::getInstance()->closeDialog(this);
			break;
		case IDC_BUTTON_ADD:
			onAddMacroButton();
			break;
		case IDC_BUTTON_DELETE:
			onDeleteMacroButton();
			break;
		case IDC_BUTTON_IMPORT_MACRO:
			onImportMacroButton();
			break;
		case IDC_BUTTON_EXPORT_MACRO:
			onExportMacrobutton();
			break;
		case IDC_LIST_MACRO_DATA: {
			const int code = HIWORD(wParam);
			if (code == LBN_SELCHANGE) {
				const int sel = (int)SendMessage(listMacro, LB_GETCURSEL, 0, 0);
				if (sel != LB_ERR) onSelectItem(sel);
			} else if (code == LBN_SETFOCUS) {
				listFocused = true;
				InvalidateRect(hDlg, &rcListField, FALSE);
			} else if (code == LBN_KILLFOCUS) {
				listFocused = false;
				InvalidateRect(hDlg, &rcListField, FALSE);
			}
			break;
		}
		default:
			if (HIWORD(wParam) == EN_CHANGE) {
				if ((HWND)lParam == hMacroName) {
					TCHAR buffer[128];
					GetWindowText(hMacroName, buffer, 128);
					wstring name = buffer;
					if (hasMacro(wideStringToUtf8(name))) {
						SetWindowText(hAddButton, tr(BTN_UPDATE_TEXT));
					} else {
						SetWindowText(hAddButton, tr(BTN_ADD_TEXT));
					}
				}
			} else if (HIWORD(wParam) == BN_CLICKED) {
				this->onCheckboxClicked((HWND)lParam);
			} else if (HIWORD(wParam) == EN_SETFOCUS) {
				if ((HWND)lParam == hMacroName || (HWND)lParam == hMacroContent) {
					focusedEdit = (HWND)lParam;
					InvalidateRect(hDlg, NULL, FALSE);
				}
			} else if (HIWORD(wParam) == EN_KILLFOCUS) {
				if ((HWND)lParam == focusedEdit) {
					focusedEdit = NULL;
					InvalidateRect(hDlg, NULL, FALSE);
				}
			}
			break;
		}
		break;
	}
	}
	return FALSE;
}

void MacroDialog::initDialog() {
	//dialog icon
	SET_DIALOG_ICON(IDI_APP_ICON);

	listMacro = GetDlgItem(hDlg, IDC_LIST_MACRO_DATA);
	hMacroName = GetDlgItem(hDlg, IDC_EDIT_MACRO_NAME);
	hMacroContent = GetDlgItem(hDlg, IDC_EDIT_MACRO_CONTENT);
	hAddButton = GetDlgItem(hDlg, IDC_BUTTON_ADD);
	hDeleteButton = GetDlgItem(hDlg, IDC_BUTTON_DELETE);
	hAutoCaps = GetDlgItem(hDlg, IDC_CHECK_AUTO_CAPS);
	lblName = GetDlgItem(hDlg, IDC_STATIC_MACRO_NAME);
	lblContent = GetDlgItem(hDlg, IDC_STATIC_MACRO_CONTENT);

	// uniform fonts / custom skin / colours before filling the list
	UIStyle::init();
	UIStyle::prepareDialog(hDlg, false);
	if (listMacro) SendMessage(listMacro, WM_SETFONT, (WPARAM)UIStyle::fontRegular(), FALSE);

	layout();
	applyTheme();
	fillData();
	localizeDialog(hDlg);
}

void MacroDialog::layout() {
	RECT wr = { 0, 0, S(660), S(470) };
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
		if (c) SetWindowPos(c, NULL, S(x), S(y), S(w), S(h), SWP_NOZORDER | SWP_NOACTIVATE);
	};
	mv(lblName, 22, 12, 160, 18);
	mv(lblContent, 190, 12, 260, 18);
	placeField(hMacroName, rcNameField, 20, 34, 160, 32);
	placeField(hMacroContent, rcContentField, 188, 34, 280, 32);
	mv(hAddButton, 476, 34, 82, 32);
	mv(hDeleteButton, 566, 34, 74, 32);
	placeField(listMacro, rcListField, 20, 80, 620, 320);
	if (listMacro) SendMessageW(listMacro, LB_SETITEMHEIGHT, 0, S(34));
	mv(GetDlgItem(hDlg, IDC_BUTTON_IMPORT_MACRO), 20, 414, 124, 32);
	mv(GetDlgItem(hDlg, IDC_BUTTON_EXPORT_MACRO), 152, 414, 124, 32);
	mv(hAutoCaps, 296, 414, 344, 32);
}

void MacroDialog::placeField(HWND ctrl, RECT& field, int x, int y, int w, int h) {
	if (!ctrl) return;
	LONG_PTR st = GetWindowLongPtr(ctrl, GWL_STYLE);
	st &= ~(LONG_PTR)WS_BORDER;
	SetWindowLongPtr(ctrl, GWL_STYLE, st);
	LONG_PTR ex = GetWindowLongPtr(ctrl, GWL_EXSTYLE);
	ex &= ~(LONG_PTR)WS_EX_CLIENTEDGE;
	SetWindowLongPtr(ctrl, GWL_EXSTYLE, ex);
	field = { S(x), S(y), S(x + w), S(y + h) };
	const int inset = S(4);
	// SWP_FRAMECHANGED is required so a removed WS_BORDER disappears from the
	// non-client cache even though the control keeps its position and size.
	SetWindowPos(ctrl, NULL, field.left + inset, field.top + inset,
		(field.right - field.left) - inset * 2, (field.bottom - field.top) - inset * 2,
		SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
	if (ctrl == hMacroName || ctrl == hMacroContent) {
		SendMessageW(ctrl, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(S(6), S(6)));
	}
}

void MacroDialog::applyTheme() {
	UITheme::apply(hDlg, UITheme::resolveDark(vDarkMode));
	if (listMacro) InvalidateRect(listMacro, NULL, TRUE);
	RedrawWindow(hDlg, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

void MacroDialog::fillData() {
	SendMessage(hAutoCaps, BM_SETCHECK, vAutoCapsMacro ? 1 : 0, 0);
	SendMessage(listMacro, LB_RESETCONTENT, 0, 0);
	getAllMacro(keys, macroText, macroContent);
	for (int i = (int)macroText.size() - 1; i >= 0; i--) {
		string text = macroText[i];
		wstring wtext = utf8ToWideString(text);
		SendMessageW(listMacro, LB_ADDSTRING, 0, (LPARAM)wtext.c_str());
	}
	InvalidateRect(listMacro, NULL, TRUE);
}

void MacroDialog::saveAndReload() {
	//save
	vector<Byte> macroData;
	getMacroSaveData(macroData);
	OpenKeyHelper::setRegBinary(_T("macroData"), macroData.data(), (int)macroData.size());

	//reload data
	fillData();
	saveConfigFile();
}

void MacroDialog::onSelectItem(const int & index) {
	const int n = (int)macroText.size();
	const int srcIdx = n - 1 - index;
	if (srcIdx < 0 || srcIdx >= n) return;
	SetWindowText(hMacroName, utf8ToWideString(macroText[srcIdx]).c_str());
	SetWindowText(hMacroContent, utf8ToWideString(macroContent[srcIdx]).c_str());
	SetWindowText(hAddButton, tr(BTN_UPDATE_TEXT));
}

void MacroDialog::onAddMacroButton() {
	TCHAR buffer[MAX_MACRO_BUFFER];
	GetWindowText(hMacroName, buffer, MAX_MACRO_BUFFER);
	wstring name = buffer;

	GetWindowText(hMacroContent, buffer, MAX_MACRO_BUFFER);
	wstring content = buffer;

	if (name.compare(L"") == 0 || content.compare(L"") == 0) {
		MessageBox(hDlg, tr(_T("Bạn hãy nhập từ cần gõ tắt!")), _T("ViKey"), MB_OK);
		return;
	}

	addMacro(wideStringToUtf8(name), wideStringToUtf8(content));
	SetWindowText(hMacroName, _T(""));
	SetWindowText(hMacroContent, _T(""));
	saveAndReload();
	SetWindowText(hAddButton, tr(BTN_ADD_TEXT));
	SetFocus(hMacroName);
}

void MacroDialog::onDeleteMacroButton() {
	TCHAR buffer[MAX_MACRO_BUFFER];
	GetWindowText(hMacroName, buffer, MAX_MACRO_BUFFER);
	wstring name = buffer;

	if (name.compare(L"") == 0) {
		MessageBox(hDlg, tr(_T("Bạn hãy chọn từ cần xoá!")), _T("ViKey"), MB_OK);
		return;
	}

	if (deleteMacro(wideStringToUtf8(name))) {
		saveAndReload();
		SetWindowText(hMacroName, _T(""));
		SetWindowText(hMacroContent, _T(""));
		SetFocus(hMacroName);
	}
	SetWindowText(hAddButton, tr(BTN_ADD_TEXT));
}

void MacroDialog::onImportMacroButton() {
	OPENFILENAME ofn;
	TCHAR szFile[MAX_PATH] = { 0 };
	ZeroMemory(&ofn, sizeof(ofn));
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = hDlg;
	ofn.lpstrFile = szFile;
	ofn.nMaxFile = sizeof(szFile);
	ofn.lpstrFilter = _T("Text file (*.txt)\0*.txt\0All (*.*)\0*.*\0");
	ofn.nFilterIndex = 1;
	ofn.lpstrFileTitle = NULL;
	ofn.nMaxFileTitle = 0;
	ofn.lpstrInitialDir = NULL;
	ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

	if (GetOpenFileName(&ofn) == TRUE) {
		int msgboxID = MessageBox(
			hDlg,
			tr(_T("Bạn có muốn giữ lại dữ liệu hiện tại không?")),
			tr(_T("Dữ liệu gõ tắt")),
			MB_ICONEXCLAMATION | MB_YESNO
		);
		wstring path = ofn.lpstrFile;
		readFromFile(wideStringToUtf8(path), msgboxID == IDYES);
		saveAndReload();
	}
}

void MacroDialog::onExportMacrobutton() {
	OPENFILENAME ofn;
	TCHAR szFile[MAX_PATH] = { 'V', 'i', 'K', 'e', 'y', 'M', 'a', 'c', 'r', 'o' };
	ZeroMemory(&ofn, sizeof(ofn));
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = hDlg;
	ofn.lpstrFile = szFile;
	ofn.nMaxFile = sizeof(szFile);
	ofn.lpstrFilter = _T("Text file (*.txt)\0*.txt\0");
	ofn.lpstrFileTitle = (LPTSTR)_T("lpstrFile");
	ofn.nFilterIndex = 1;
	ofn.lpstrFileTitle = NULL;
	ofn.nMaxFileTitle = 0;
	ofn.lpstrInitialDir = NULL;
	ofn.lpstrDefExt = (LPCWSTR)L"txt";
	ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
	if (GetSaveFileName(&ofn) == TRUE) {
		wstring path = ofn.lpstrFile;
		saveToFile(wideStringToUtf8(path));
	}
}

void MacroDialog::onCheckboxClicked(const HWND& hWnd) {
	if (hWnd == hAutoCaps) {
		int val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
		APP_SET_DATA(vAutoCapsMacro, val ? 1 : 0);
		saveConfigFile();
	}
}
