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
#include "stdafx.h"
#include "AboutDialog.h"
#include "AppDelegate.h"
#include "UITheme.h"
#include "UIStyle.h"
#include <windowsx.h>

static const wchar_t* kLinks[3] = {
	L"https://github.com/BeSuaIT/vikey",
	L"https://github.com/BeSuaIT/vikey/releases",
	L"https://github.com/tuyenvm/OpenKey"
};
static const wchar_t* kLinkLabels[3] = { L"Trang chủ", L"Phiên bản mới", L"Bản gốc" };
static const int kLinkY[3] = { 142, 168, 194 };

static inline int SA(int v) { return UIStyle::scale(v); }

AboutDialog::AboutDialog(const HINSTANCE & hInstance, const int & resourceId)
	: BaseDialog(hInstance, resourceId) {
}

AboutDialog::~AboutDialog() {
}

void AboutDialog::fillData() {
}

void AboutDialog::layout() {
	RECT wr = { 0, 0, SA(440), SA(320) };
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

	rcCard = { SA(16), SA(16), SA(424), SA(304) };
	SetWindowPos(hUpdateButton, NULL, SA(44), SA(256), SA(156), SA(32), SWP_NOZORDER | SWP_NOACTIVATE);
	SetWindowPos(hCloseButton, NULL, SA(320), SA(256), SA(76), SA(32), SWP_NOZORDER | SWP_NOACTIVATE);

	HDC hdc = GetDC(hDlg);
	for (int i = 0; i < 3; i++) {
		SIZE sz = UIStyle::measureText(hdc, kLinks[i], UIStyle::fontRegular());
		rcLinks[i] = { SA(146), SA(kLinkY[i] - 2), SA(146) + sz.cx + SA(8), SA(kLinkY[i] + 20) };
	}
	ReleaseDC(hDlg, hdc);
}

void AboutDialog::initDialog() {
	UIStyle::init();
	SET_DIALOG_ICON(IDI_APP_ICON);

	hUpdateButton = GetDlgItem(hDlg, IDC_BUTTON_CHECK_VERSION);
	hCloseButton = GetDlgItem(hDlg, IDC_BUTTON_ABOUT_CLOSE);
	UIStyle::skin(hUpdateButton, true);
	UIStyle::skin(hCloseButton, true);
	layout();
	applyTheme();
	localizeDialog(hDlg);
}

void AboutDialog::applyTheme() {
	UITheme::apply(hDlg, UITheme::resolveDark(vDarkMode));
	RedrawWindow(hDlg, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

void AboutDialog::draw(HDC hdc, const RECT& clip) {
	const UIStyle::Palette& p = UIStyle::palette();
	RECT client;
	GetClientRect(hDlg, &client);
	if (client.right <= 0 || client.bottom <= 0) return;

	HDC mem = CreateCompatibleDC(hdc);
	HBITMAP bmp = CreateCompatibleBitmap(hdc, client.right, client.bottom);
	HGDIOBJ oldBmp = SelectObject(mem, bmp);
	UIStyle::fillSolid(mem, client, p.windowBg);
	UIStyle::fillRoundRect(mem, rcCard, SA(14), p.cardBg, p.cardBorder, 1.0f);

	// app icon
	HICON icon = (HICON)LoadImage(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_APP_ICON), IMAGE_ICON, SA(48), SA(48), LR_DEFAULTCOLOR);
	if (icon) {
		DrawIconEx(mem, SA(44), SA(40), icon, SA(48), SA(48), 0, NULL, DI_NORMAL);
		DestroyIcon(icon);
	}

	// title / subtitle / version
	RECT titleRc = { SA(106), SA(30), SA(404), SA(70) };
	UIStyle::drawText(mem, L"ViKey", titleRc, p.text, UIStyle::fontTitle(), DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
	RECT subRc = { SA(108), SA(68), SA(404), SA(88) };
	UIStyle::drawText(mem, tr(L"Bộ gõ Tiếng Việt nguồn mở cho Windows"), subRc, p.textSecondary, UIStyle::fontSubtitle(), DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
	wstring ver = tr(wstring(L"Phiên bản ")) + OpenKeyHelper::getVersionString();
	RECT verRc = { SA(108), SA(90), SA(404), SA(108) };
	UIStyle::drawText(mem, ver.c_str(), verRc, p.textSecondary, UIStyle::fontRegular(), DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

	RECT div = { SA(44), SA(124), SA(396), SA(125) };
	UIStyle::fillSolid(mem, div, p.cardBorder);

	HDC screen = GetDC(hDlg);
	for (int i = 0; i < 3; i++) {
		RECT lblRc = { SA(44), SA(kLinkY[i]), SA(140), SA(kLinkY[i] + 22) };
		UIStyle::drawText(mem, tr(kLinkLabels[i]), lblRc, p.textSecondary, UIStyle::fontRegular(), DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
		const bool hover = (hoverLink == i);
		if (hover) {
			UIStyle::fillRoundRect(mem, rcLinks[i], SA(6), p.hoverSoft, UIStyle::NO_COLOR);
		}
		SIZE sz = UIStyle::measureText(screen, kLinks[i], UIStyle::fontRegular());
		RECT linkRc = { SA(150), SA(kLinkY[i]), SA(150) + sz.cx + SA(4), SA(kLinkY[i] + 22) };
		UIStyle::drawText(mem, kLinks[i], linkRc, p.accent, UIStyle::fontRegular(), DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
		if (hover) {
			RECT ul = { SA(150), SA(kLinkY[i] + 17), SA(150) + sz.cx, SA(kLinkY[i] + 18) };
			UIStyle::fillSolid(mem, ul, p.accent);
		}
	}
	ReleaseDC(hDlg, screen);

	RECT copyRc = { SA(44), SA(224), SA(396), SA(242) };
	UIStyle::drawText(mem, L"Mai Vũ Tuyên © 2019 · ViKey fork © 2026 BeSuaIT", copyRc, p.textSecondary, UIStyle::fontRegular(), DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

	BitBlt(hdc, clip.left, clip.top, clip.right - clip.left, clip.bottom - clip.top, mem, clip.left, clip.top, SRCCOPY);
	SelectObject(mem, oldBmp);
	DeleteObject(bmp);
	DeleteDC(mem);
}

void AboutDialog::openLink(int index) {
	if (index < 0 || index > 2) return;
	ShellExecute(NULL, _T("open"), kLinks[index], NULL, NULL, SW_SHOWNORMAL);
}

INT_PTR AboutDialog::eventProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	switch (uMsg) {
	case WM_INITDIALOG:
		this->hDlg = hDlg;
		initDialog();
		return TRUE;
	case WM_CLOSE:
		AppDelegate::getInstance()->closeDialog(this);
		return TRUE;
	case WM_ERASEBKGND:
		return TRUE;
	case WM_PAINT: {
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(hDlg, &ps);
		draw(hdc, ps.rcPaint);
		EndPaint(hDlg, &ps);
		return TRUE;
	}
	case WM_MOUSEMOVE: {
		const int x = GET_X_LPARAM(lParam);
		const int y = GET_Y_LPARAM(lParam);
		int hit = -1;
		for (int i = 0; i < 3; i++) {
			if (x >= rcLinks[i].left && x < rcLinks[i].right && y >= rcLinks[i].top && y < rcLinks[i].bottom) hit = i;
		}
		if (hit != hoverLink) {
			hoverLink = hit;
			InvalidateRect(hDlg, NULL, FALSE);
		}
		TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hDlg, 0 };
		TrackMouseEvent(&tme);
		break;
	}
	case WM_MOUSELEAVE:
		if (hoverLink != -1) {
			hoverLink = -1;
			InvalidateRect(hDlg, NULL, FALSE);
		}
		break;
	case WM_LBUTTONUP: {
		const int x = GET_X_LPARAM(lParam);
		const int y = GET_Y_LPARAM(lParam);
		for (int i = 0; i < 3; i++) {
			if (x >= rcLinks[i].left && x < rcLinks[i].right && y >= rcLinks[i].top && y < rcLinks[i].bottom) {
				openLink(i);
				break;
			}
		}
		break;
	}
	case WM_SETCURSOR: {
		if (LOWORD(lParam) == HTCLIENT) {
			POINT pt;
			GetCursorPos(&pt);
			ScreenToClient(hDlg, &pt);
			for (int i = 0; i < 3; i++) {
				if (pt.x >= rcLinks[i].left && pt.x < rcLinks[i].right && pt.y >= rcLinks[i].top && pt.y < rcLinks[i].bottom) {
					SetCursor(LoadCursor(NULL, IDC_HAND));
					return TRUE;
				}
			}
		}
		break;
	}
	case WM_COMMAND: {
		int wmId = LOWORD(wParam);
		switch (wmId) {
		case IDM_EXIT:
		case IDOK:
		case IDCANCEL:
		case IDC_BUTTON_ABOUT_CLOSE:
			AppDelegate::getInstance()->closeDialog(this);
			break;
		case IDC_BUTTON_CHECK_VERSION:
			onUpdateButton();
			break;
		}
		break;
	}
	}
	return FALSE;
}

void AboutDialog::onUpdateButton() {
	EnableWindow(hUpdateButton, false);
	string newVersion;
	if (OpenKeyManager::checkUpdate(newVersion)) {
		WCHAR msg[256];
		wsprintf(msg,
			tr(TEXT("ViKey có phiên bản mới (%s), bạn có muốn cập nhật không?")),
			utf8ToWideString(newVersion).c_str());

		int msgboxID = MessageBox(
			hDlg,
			msg,
			_T("ViKey Update"),
			MB_ICONEXCLAMATION | MB_YESNO
		);
		if (msgboxID == IDYES) {
			//Call OpenKeyUpdate
			WCHAR path[MAX_PATH];
			GetCurrentDirectory(MAX_PATH, path);
			wsprintf(path, TEXT("%s\\ViKeyUpdate.exe"), path);
			if (GetFileAttributes(path) == INVALID_FILE_ATTRIBUTES)
			    wsprintf(path, TEXT("%s\\OpenKeyUpdate.exe"), path);
			ShellExecute(0, L"", path, 0, 0, SW_SHOWNORMAL);

			AppDelegate::getInstance()->onOpenKeyExit();
		}

	} else {
		MessageBox(hDlg, tr(_T("Bạn đang dùng phiên bản mới nhất!")), _T("ViKey Update"), MB_OK);
	}
	EnableWindow(hUpdateButton, true);
}
