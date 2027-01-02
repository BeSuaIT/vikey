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
#include <vector>

class MainControlDialog : public BaseDialog {
private:
	struct FieldBox {
		RECT rc;
		HWND ctrl;
	};
	struct PageDecor {
		std::vector<RECT> dividers;   // separator lines, page pixel coords
		std::vector<FieldBox> fields; // rounded input frames (edit / list), page pixel coords
	};
	HWND hTabPage1, hTabPage2, hTabPage3;
	int currentTab = 0;
	int hoverTab = -1;
	bool pageStale[3] = { false, false, false }; // page texts not yet relocalized
	bool linkHover = false;
	RECT linkRect = { 0, 0, 0, 0 };
	RECT rcHeaderCard = { 0, 0, 0, 0 };
	RECT rcTabsTrack = { 0, 0, 0, 0 };
	RECT rcContentCard = { 0, 0, 0, 0 };
	RECT tabRects[3] = { { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } };
	PageDecor pageDecor[3];
	HWND focusedField = NULL;
	HWND comboBoxInputType;
	HWND comboBoxTableCode;
	//"Phím tắt" tab: language switch hotkey
	HWND checkCtrl, checkAlt, checkWin, checkShift, textSwitchKey, checkBeep;
	//"Phím tắt" tab: quick convert hotkey
	HWND checkConvertCtrl, checkConvertAlt, checkConvertWin, checkConvertShift, textConvertKey;
	//top header card: current hotkey summary
	HWND staticHotkeySummary;
	HWND checkVietnamese, checkEnglish;
	//"Cơ bản" tab
	HWND checkModernOrthorgraphy, checkFixRecommendBrowser,
		checkSpelling, checkRestoreIfWrongSpelling,
		checkAllowZWJF, checkTempOffSpelling, checkQuickTelex, checkUseMacro, checkUseMacroInEnglish;
	HWND checkCapsFirstChar, checkQuickStartConsonant, checkQuickEndConsonant;
	HWND checkTempOffOpenKey, checkAllowOtherLanguages, checkMacroAutoCaps;
	//"Hệ thống" tab
	HWND checkShowOnStartup, checkRunWithWindows, checkCreateDesktopShortcut, checkRunAsAdmin,
		checkCheckNewVersion, checkSupportMetroApp, checkUseClipboard, checkModernIcon, checkFixChromium;
	HWND checkAutoExclude;
	HWND checkSpecialCases;
	HWND checkEnglishInterface;
	HWND checkRememberTableCode;
	HWND comboThemeMode;
	HWND btnSpecialCases;
	HWND btnTrayCustom;
	HWND hUpdateButton;
private:
	void initDialog();
	HWND pageHwnd(int index) const;
	int pageIndexFor(HWND page) const;
	void layoutAll();
	void layoutGeneralPage();
	void layoutHotkeyPage();
	void layoutSystemPage();
	void moveCtrl(HWND ctrl, int x, int y, int w, int h);
	void placeField(int pageIndex, HWND ctrl, int x, int y, int w, int h);
	void setFocusedField(HWND ctrl);
	HWND findStatic(HWND page, const LPCWSTR textPrefix);
	void selectTab(int index);
	int hitTestTab(int x, int y) const;
	void drawMain(HDC hdc, const RECT& clip);
	void drawPage(HDC hdc, int pageIndex, const RECT& clip);
	void redrawAll();
	bool isMutedStatic(HWND ctrl) const;
	void onComboBoxSelected(const HWND& hCombobox, const int& comboboxId);
	void onCheckboxClicked(const HWND& hWnd);
	void onCharacter(const HWND& hWnd, const UINT16& keyCode);
	void setSwitchKeyText(const HWND& hWnd, const UINT16& keyCode);
	void updateHotkeySummary();
	void updateSpecialDependents();
	void applyTheme();
	void applyLanguage();
	void rebuildLanguageCombos();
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
