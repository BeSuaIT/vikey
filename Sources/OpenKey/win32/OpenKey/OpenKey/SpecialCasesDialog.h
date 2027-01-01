/*----------------------------------------------------------
ViKey - Bộ gõ Tiếng Việt nguồn mở (fork từ OpenKey)

SpecialCasesDialog: "Trường hợp đặc biệt" settings window. Lets the user
assign per-application overrides (language, code table, input type and key
sending mechanism) for individual *.exe programs, similar to EVKey.
-----------------------------------------------------------*/
#pragma once
#include "BaseDialog.h"
#include <map>

class SpecialCasesDialog : public BaseDialog {
private:
	HWND comboApp = NULL, comboLang = NULL, comboCode = NULL, comboInput = NULL, comboMech = NULL;
	HWND btnRefresh = NULL, btnBrowse = NULL, btnPick = NULL, btnAdd = NULL, btnRemove = NULL, btnClose = NULL;
	HWND listApps = NULL;
	RECT rcListField = { 0, 0, 0, 0 };
	bool listFocused = false;
	std::map<std::wstring, HICON> iconCache;

	void initDialog();
	void layout();
	void applyTheme();
	void populateApps(const std::wstring& keepExe = L"");
	void refreshList();
	void loadSelectionIntoFields();
	void resetFields();
	void selectOrAddApp(const std::wstring& exe);
	std::wstring comboText(HWND combo) const;
	std::wstring selectedListExe() const;
	HICON appIcon(const std::wstring& exe);
	static HWND findStaticExact(HWND parent, const wchar_t* text);
	void onAdd();
	void onRemove();
	void onBrowse();
	void onPick();
	void onRefresh();
protected:
	INT_PTR eventProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
public:
	SpecialCasesDialog(const HINSTANCE& hInstance, const int& resourceId);
	virtual ~SpecialCasesDialog();
	virtual void fillData() override;
};
