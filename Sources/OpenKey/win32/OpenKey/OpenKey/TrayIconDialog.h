/*----------------------------------------------------------
ViKey - Bộ gõ Tiếng Việt nguồn mở (fork từ OpenKey)

TrayIconDialog: "Tùy chỉnh Tray icon" window. Lets the user pick the
colour of the Vietnamese (V) and English (E) tray icons.
-----------------------------------------------------------*/
#pragma once
#include "BaseDialog.h"

class TrayIconDialog : public BaseDialog {
private:
	HWND swatchE = NULL, swatchV = NULL;
	HWND lblE = NULL, lblV = NULL;
	HWND btnClose = NULL;
	void initDialog();
	void layout();
	void applyTheme();
	void syncControls();
	void refreshSwatch(int index);
	void persistSettings();
	void pickColor(int index);
	HWND swatchAt(int index) const { return index == 0 ? swatchE : swatchV; }
protected:
	INT_PTR eventProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
public:
	TrayIconDialog(const HINSTANCE& hInstance, const int& resourceId);
	virtual ~TrayIconDialog();
	virtual void fillData() override;
};
