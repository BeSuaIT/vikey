/*----------------------------------------------------------
ViKey - Bộ gõ Tiếng Việt nguồn mở (fork từ OpenKey)

TrayIconDialog: "Tùy chỉnh Tray icon" window. Lets the user pick the fill
and border colours of the Vietnamese (V) and English (E) tray icons.
-----------------------------------------------------------*/
#pragma once
#include "BaseDialog.h"

class TrayIconDialog : public BaseDialog {
private:
	struct SwatchCtl {
		HWND check;
		HWND swatch;
		int* on;
		int* color;
	};
	HWND btnClose = NULL;
	SwatchCtl swatches[4] = {};
	void initDialog();
	void layout();
	void applyTheme();
	void syncControls();
	void refreshSwatch(int index);
	void persistSettings();
	void pickColor(int index);
	void onCheckToggled(int index);
protected:
	INT_PTR eventProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
public:
	TrayIconDialog(const HINSTANCE& hInstance, const int& resourceId);
	virtual ~TrayIconDialog();
	virtual void fillData() override;
};
