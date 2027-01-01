/*----------------------------------------------------------
ViKey - Bộ gõ Tiếng Việt nguồn mở (fork từ OpenKey)

SpecialCasesDialog: "Trường hợp đặc biệt" settings window. Lets the user
assign per-application overrides (language, code table, input type and key
sending mechanism) for individual *.exe programs, similar to EVKey.
-----------------------------------------------------------*/
#pragma once
#include "BaseDialog.h"
#include <map>
#include <vector>

class SpecialCasesDialog : public BaseDialog {
private:
	struct AppItem {
		std::wstring exe;
		std::wstring path;
		std::wstring display;
		HICON icon;
	};
	HWND comboApp = NULL, comboLang = NULL, comboCode = NULL, comboInput = NULL, comboMech = NULL;
	HWND btnRefresh = NULL, btnBrowse = NULL, btnPick = NULL, btnAdd = NULL, btnRemove = NULL, btnClose = NULL;
	HWND listApps = NULL;
	RECT rcListField = { 0, 0, 0, 0 };
	bool listFocused = false;
	bool pickMode = false;
	bool pickArmed = false;
	HWND hlwnd = NULL;
	std::vector<AppItem> appItems;
	std::map<std::wstring, HICON> iconCache;

	void initDialog();
	void layout();
	void applyTheme();
	void populateApps(const std::wstring& keepExe = L"");
	void fillAppCombo(const std::wstring& keepExe);
	void refreshList();
	void loadSelectionIntoFields();
	void resetFields();
	void selectOrAddApp(const std::wstring& exe);
	int findAppIndexByExe(const std::wstring& exe) const;
	std::wstring selectedAppExe() const;
	std::wstring selectedListExe() const;
	std::wstring displayForExe(const std::wstring& exe) const;
	std::wstring comboText(HWND combo) const;
	HICON appIcon(const std::wstring& exe, const std::wstring& path);
	static HWND findStaticExact(HWND parent, const wchar_t* text);
	void onAdd();
	void onRemove();
	void onBrowse();
	void onPick();
	void onRefresh();
	// window picker (drag from the crosshair button onto a window)
	void beginPickDrag();
	void endPickDrag(bool apply);
	void updatePickHighlight();
	void pollPick();
	bool appFromScreenPoint(POINT pt, std::wstring& exe, RECT* winRect) const;
	static void ensurePickFrameClass();
	static LRESULT CALLBACK pickFrameProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
	static LRESULT CALLBACK pickButtonProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR refData);
protected:
	INT_PTR eventProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
public:
	SpecialCasesDialog(const HINSTANCE& hInstance, const int& resourceId);
	virtual ~SpecialCasesDialog();
	virtual void fillData() override;
};
