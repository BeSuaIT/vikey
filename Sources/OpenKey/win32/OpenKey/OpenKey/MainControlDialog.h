/*----------------------------------------------------------
ViKey - Bộ gõ Tiếng Việt nguồn mở (fork từ OpenKey)

Copyright (C) 2019 Mai Vu Tuyen
Github: https://github.com/tuyenvm/OpenKey
ViKey fork: https://github.com/BeSuaIT/vikey

This file is belong to the ViKey project, Win32 version
which is released under GPL license.
You can fork, modify, improve this program. If you
redistribute your new version, it MUST be open source.
-----------------------------------------------------------*/
#pragma once
#include "BaseDialog.h"

class MainControlDialog : public BaseDialog {
private:
	HWND hTab, hTabPage1, hTabPage2, hTabPage3, hTabPage4;
	HWND comboBoxInputType;
	HWND comboBoxTableCode;
	//"Phím tắt" tab: language switch hotkey
	HWND checkCtrl, checkAlt, checkWin, checkShift, textSwitchKey, checkBeep;
	//"Phím tắt" tab: quick convert hotkey
	HWND checkConvertCtrl, checkConvertAlt, checkConvertWin, checkConvertShift, textConvertKey;
	//top "Điều khiển" group: current hotkey summary
	HWND staticHotkeySummary;
	HWND checkVietnamese, checkEnglish;
	//"Cơ bản" tab
	HWND checkModernOrthorgraphy, checkFixRecommendBrowser,
		checkSpelling, checkRestoreIfWrongSpelling,
		checkAllowZWJF, checkTempOffSpelling, checkQuickTelex, checkUseMacro, checkUseMacroInEnglish;
	HWND checkSmartSwitchKey, checkCapsFirstChar, checkQuickStartConsonant, checkQuickEndConsonant;
	HWND checkRememberTableCode, checkTempOffOpenKey, checkAllowOtherLanguages, checkMacroAutoCaps;
	//"Hệ thống" tab
	HWND checkShowOnStartup, checkRunWithWindows, checkCreateDesktopShortcut, checkRunAsAdmin,
		checkCheckNewVersion, checkSupportMetroApp, checkUseClipboard, checkModernIcon, checkFixChromium;
	HWND checkDarkMode;
	HWND hUpdateButton;
	//"Loại trừ" tab
	HWND listExcludedApps, checkAutoExclude;
private:
	void initDialog();
	void onComboBoxSelected(const HWND& hCombobox, const int& comboboxId);
	void onCheckboxClicked(const HWND& hWnd);
	void onCharacter(const HWND& hWnd, const UINT16& keyCode);
	void setSwitchKeyText(const HWND& hWnd, const UINT16& keyCode);
	void updateHotkeySummary();
	void refreshExcludedList();
	void onAddExcludedFile();
	void onAddForegroundApp();
	void onRemoveExcludedApp();
	void applyTheme();
	void onTabIndexChanged();
	void onUpdateButton();
	void requestRestartAsAdmin();
protected:
	INT_PTR eventProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
	static INT_PTR CALLBACK tabPageEventProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
public:
	MainControlDialog(const HINSTANCE& hInstance, const int& resourceId);
	virtual ~MainControlDialog();
	virtual void fillData() override;
	void setSwitchKey(const unsigned short& code);

	friend INT_PTR CALLBACK tabPageEventProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
};
