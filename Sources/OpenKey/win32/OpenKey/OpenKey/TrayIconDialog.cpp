/*----------------------------------------------------------
ViKey - Bộ gõ Tiếng Việt nguồn mở (fork từ OpenKey)

TrayIconDialog: colour customisation for the tray icons.
-----------------------------------------------------------*/
#include "TrayIconDialog.h"
#include "stdafx.h"
#include "AppDelegate.h"
#include "UITheme.h"
#include "UIStyle.h"
#include "TrayIconPainter.h"
#include "SystemTrayHelper.h"
#include <commdlg.h>

#pragma comment(lib, "comdlg32.lib")

static inline int S(int v) { return UIStyle::scale(v); }

TrayIconDialog::TrayIconDialog(const HINSTANCE& hInstance, const int& resourceId)
	: BaseDialog(hInstance, resourceId) {
}

TrayIconDialog::~TrayIconDialog() {
}

void TrayIconDialog::fillData() {
}

void TrayIconDialog::initDialog() {
	UIStyle::init();
	SET_DIALOG_ICON(IDI_APP_ICON);

	swatchE = GetDlgItem(hDlg, IDC_BUTTON_TRAY_E_FILL_COLOR);
	swatchV = GetDlgItem(hDlg, IDC_BUTTON_TRAY_V_FILL_COLOR);
	lblE = GetDlgItem(hDlg, IDC_STATIC_TRAY_E_LABEL);
	lblV = GetDlgItem(hDlg, IDC_STATIC_TRAY_V_LABEL);
	btnClose = GetDlgItem(hDlg, IDC_BUTTON_TRAY_CLOSE);

	UIStyle::prepareDialog(hDlg, false);
	createToolTip(swatchE, L"Màu biểu tượng E");
	createToolTip(swatchV, L"Màu biểu tượng V");

	layout();
	syncControls();
	applyTheme();
	localizeDialog(hDlg);
}

void TrayIconDialog::layout() {
	RECT wr = { 0, 0, S(480), S(286) };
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
	const int frameX[2] = { 20, 250 };
	mv(lblE, frameX[0] + 22, 136, 96, 28);
	mv(swatchE, frameX[0] + 124, 136, 48, 28);
	mv(lblV, frameX[1] + 22, 136, 96, 28);
	mv(swatchV, frameX[1] + 124, 136, 48, 28);
	mv(btnClose, 390, 236, 70, 32);
}

void TrayIconDialog::applyTheme() {
	UITheme::apply(hDlg, UITheme::resolveDark(vDarkMode));
	RedrawWindow(hDlg, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

void TrayIconDialog::refreshSwatch(int index) {
	HWND sw = swatchAt(index);
	if (!sw) return;
	const COLORREF c = TrayIconPainter::color(index == 1);
	SetPropW(sw, L"ViColor", (HANDLE)(DWORD_PTR)((DWORD)c + 1));
	InvalidateRect(sw, NULL, TRUE);
}

void TrayIconDialog::syncControls() {
	for (int i = 0; i < 2; i++) refreshSwatch(i);
	InvalidateRect(hDlg, NULL, FALSE);
}

void TrayIconDialog::persistSettings() {
	APP_SET_DATA(vTrayIconEFillOn, vTrayIconEFillOn);
	APP_SET_DATA(vTrayIconEFillColor, vTrayIconEFillColor);
	APP_SET_DATA(vTrayIconEBorderOn, vTrayIconEBorderOn);
	APP_SET_DATA(vTrayIconEBorderColor, vTrayIconEBorderColor);
	APP_SET_DATA(vTrayIconVFillOn, vTrayIconVFillOn);
	APP_SET_DATA(vTrayIconVFillColor, vTrayIconVFillColor);
	APP_SET_DATA(vTrayIconVBorderOn, vTrayIconVBorderOn);
	APP_SET_DATA(vTrayIconVBorderColor, vTrayIconVBorderColor);
	saveConfigFile();
}

void TrayIconDialog::pickColor(int index) {
	static COLORREF customColors[16] = { 0 };
	CHOOSECOLORW cc = { 0 };
	cc.lStructSize = sizeof(cc);
	cc.hwndOwner = hDlg;
	cc.rgbResult = TrayIconPainter::color(index == 1);
	cc.lpCustColors = customColors;
	cc.Flags = CC_FULLOPEN | CC_RGBINIT;
	if (!ChooseColorW(&cc)) return;
	const int c = (int)(cc.rgbResult & 0x00FFFFFF);
	if (index == 0) {
		vTrayIconEFillOn = 1;
		vTrayIconEFillColor = c;
		vTrayIconEBorderOn = 1;
		vTrayIconEBorderColor = c;
	} else {
		vTrayIconVFillOn = 1;
		vTrayIconVFillColor = c;
		vTrayIconVBorderOn = 1;
		vTrayIconVBorderColor = c;
	}
	persistSettings();
	refreshSwatch(index);
	InvalidateRect(hDlg, NULL, FALSE);
	SystemTrayHelper::updateData();
}

INT_PTR TrayIconDialog::eventProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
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
		RECT rc;
		GetClientRect(hDlg, &rc);
		const UIStyle::Palette& p = UIStyle::palette();
		FillRect(hdc, &ps.rcPaint, UIStyle::windowBgBrush());
		const float px = (float)UIStyle::dpi() / 96.0f;

		const int frameX[2] = { 20, 250 };
		const wchar_t* captions[2] = { tr(L"Biểu tượng E"), tr(L"Biểu tượng V") };
		for (int f = 0; f < 2; f++) {
			const RECT frame = { S(frameX[f]), S(28), S(frameX[f] + 210), S(190) };
			UIStyle::fillRoundRect(hdc, frame, S(8), UIStyle::NO_COLOR, p.cardBorder, 1.0f * px);
			// caption interrupts the top border
			const wchar_t* cap = captions[f];
			UIStyle::drawText(hdc, cap, RECT{ S(frameX[f] + 14), S(18), S(frameX[f] + 160), S(38) },
				p.textSecondary, UIStyle::fontRegular(), DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
			// preview: the tray glyph itself, no badge/frame, on the dialog background
			const int psz = S(72);
			const int px0 = S(frameX[f] + 105) - psz / 2;
			const int py0 = S(46);
			TrayIconPainter::draw(hdc, px0, py0, psz, f == 1);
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
	case WM_COMMAND: {
		const int wmId = LOWORD(wParam);
		const int code = HIWORD(wParam);
		if (wmId == IDCANCEL || wmId == IDC_BUTTON_TRAY_CLOSE) {
			if (code == BN_CLICKED || wmId == IDCANCEL) {
				AppDelegate::getInstance()->closeDialog(this);
			}
			break;
		}
		if (code == BN_CLICKED) {
			if (wmId == IDC_BUTTON_TRAY_E_FILL_COLOR) {
				pickColor(0);
			} else if (wmId == IDC_BUTTON_TRAY_V_FILL_COLOR) {
				pickColor(1);
			}
		}
		break;
	}
	}
	return FALSE;
}
