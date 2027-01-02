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

static const int kCheckIds[4] = {
	IDC_CHECK_TRAY_E_FILL, IDC_CHECK_TRAY_E_BORDER,
	IDC_CHECK_TRAY_V_FILL, IDC_CHECK_TRAY_V_BORDER
};
static const int kSwatchIds[4] = {
	IDC_BUTTON_TRAY_E_FILL_COLOR, IDC_BUTTON_TRAY_E_BORDER_COLOR,
	IDC_BUTTON_TRAY_V_FILL_COLOR, IDC_BUTTON_TRAY_V_BORDER_COLOR
};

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

	swatches[0] = { GetDlgItem(hDlg, kCheckIds[0]), GetDlgItem(hDlg, kSwatchIds[0]), &vTrayIconEFillOn, &vTrayIconEFillColor };
	swatches[1] = { GetDlgItem(hDlg, kCheckIds[1]), GetDlgItem(hDlg, kSwatchIds[1]), &vTrayIconEBorderOn, &vTrayIconEBorderColor };
	swatches[2] = { GetDlgItem(hDlg, kCheckIds[2]), GetDlgItem(hDlg, kSwatchIds[2]), &vTrayIconVFillOn, &vTrayIconVFillColor };
	swatches[3] = { GetDlgItem(hDlg, kCheckIds[3]), GetDlgItem(hDlg, kSwatchIds[3]), &vTrayIconVBorderOn, &vTrayIconVBorderColor };
	btnClose = GetDlgItem(hDlg, IDC_BUTTON_TRAY_CLOSE);

	UIStyle::prepareDialog(hDlg, false);
	createToolTip(swatches[0].swatch, L"Màu nền của biểu tượng E");
	createToolTip(swatches[1].swatch, L"Màu viền & chữ của biểu tượng E");
	createToolTip(swatches[2].swatch, L"Màu nền của biểu tượng V");
	createToolTip(swatches[3].swatch, L"Màu viền & chữ của biểu tượng V");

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
	for (int f = 0; f < 2; f++) {
		const int fx = frameX[f];
		mv(swatches[f * 2].check, fx + 22, 16 + 106, 110, 26);
		mv(swatches[f * 2].swatch, fx + 148, 16 + 106, 48, 26);
		mv(swatches[f * 2 + 1].check, fx + 22, 16 + 140, 110, 26);
		mv(swatches[f * 2 + 1].swatch, fx + 148, 16 + 140, 48, 26);
	}
	mv(btnClose, 390, 236, 70, 32);
}

void TrayIconDialog::applyTheme() {
	UITheme::apply(hDlg, UITheme::resolveDark(vDarkMode));
	RedrawWindow(hDlg, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

void TrayIconDialog::refreshSwatch(int index) {
	if (index < 0 || index > 3) return;
	SwatchCtl& sw = swatches[index];
	if (sw.swatch) {
		SetPropW(sw.swatch, L"ViColor", (HANDLE)(DWORD_PTR)((DWORD)(*sw.color) + 1));
		InvalidateRect(sw.swatch, NULL, TRUE);
	}
}

void TrayIconDialog::syncControls() {
	for (int i = 0; i < 4; i++) {
		SwatchCtl& sw = swatches[i];
		if (sw.check) SendMessageW(sw.check, BM_SETCHECK, (*sw.on) ? BST_CHECKED : BST_UNCHECKED, 0);
		if (sw.swatch) EnableWindow(sw.swatch, (*sw.on) ? TRUE : FALSE);
		refreshSwatch(i);
	}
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
	if (index < 0 || index > 3) return;
	SwatchCtl& sw = swatches[index];
	static COLORREF customColors[16] = { 0 };
	CHOOSECOLORW cc = { 0 };
	cc.lStructSize = sizeof(cc);
	cc.hwndOwner = hDlg;
	cc.rgbResult = (COLORREF)(*sw.color);
	cc.lpCustColors = customColors;
	cc.Flags = CC_FULLOPEN | CC_RGBINIT;
	if (!ChooseColorW(&cc)) return;
	*sw.color = (int)(cc.rgbResult & 0x00FFFFFF);
	persistSettings();
	refreshSwatch(index);
	InvalidateRect(hDlg, NULL, FALSE);
	SystemTrayHelper::updateData();
}

void TrayIconDialog::onCheckToggled(int index) {
	if (index < 0 || index > 3) return;
	SwatchCtl& sw = swatches[index];
	const bool checked = sw.check && SendMessageW(sw.check, BM_GETCHECK, 0, 0) == BST_CHECKED;
	*sw.on = checked ? 1 : 0;
	persistSettings();
	if (sw.swatch) EnableWindow(sw.swatch, checked ? TRUE : FALSE);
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
			// preview tile
			const int psz = S(62);
			const int px0 = S(frameX[f] + 105) - psz / 2;
			const int py0 = S(48);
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
		bool handled = false;
		for (int i = 0; i < 4; i++) {
			if (wmId == kCheckIds[i] && code == BN_CLICKED) {
				onCheckToggled(i);
				handled = true;
				break;
			}
			if (wmId == kSwatchIds[i] && code == BN_CLICKED) {
				pickColor(i);
				handled = true;
				break;
			}
		}
		(void)handled;
		break;
	}
	}
	return FALSE;
}
