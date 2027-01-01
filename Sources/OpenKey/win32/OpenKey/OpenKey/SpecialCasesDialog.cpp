/*----------------------------------------------------------
ViKey - Bộ gõ Tiếng Việt nguồn mở (fork từ OpenKey)

SpecialCasesDialog: "Trường hợp đặc biệt" settings window.
-----------------------------------------------------------*/
#include "SpecialCasesDialog.h"
#include "stdafx.h"
#include "AppDelegate.h"
#include "UITheme.h"
#include "UIStyle.h"
#include <Shlobj.h>
#include <commdlg.h>
#include <windowsx.h>
#include <algorithm>
#include <vector>

#pragma comment(lib, "comdlg32.lib")

static inline int S(int v) { return UIStyle::scale(v); }

static std::wstring exeBaseName(const std::wstring& path) {
	size_t p = path.find_last_of(L"\\/");
	return (p == std::wstring::npos) ? path : path.substr(p + 1);
}

static bool isOwnExe(const std::wstring& exe) {
	return _wcsicmp(exe.c_str(), L"OpenKey64.exe") == 0 ||
		_wcsicmp(exe.c_str(), L"OpenKey32.exe") == 0 ||
		_wcsicmp(exe.c_str(), L"OpenKeyUpdate.exe") == 0;
}

static std::wstring processExePath(DWORD pid) {
	HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
	if (!h) return L"";
	wchar_t path[MAX_PATH * 4] = { 0 };
	DWORD size = MAX_PATH * 4;
	const BOOL ok = QueryFullProcessImageNameW(h, 0, path, &size);
	CloseHandle(h);
	return ok ? std::wstring(path) : L"";
}

static void addUniqueExe(std::vector<std::wstring>& list, const std::wstring& exe) {
	if (exe.empty() || isOwnExe(exe)) return;
	for (const auto& e : list) {
		if (_wcsicmp(e.c_str(), exe.c_str()) == 0) return;
	}
	list.push_back(exe);
}

static BOOL CALLBACK collectAppsProc(HWND hwnd, LPARAM lParam) {
	std::vector<std::wstring>* out = (std::vector<std::wstring>*)lParam;
	if (!IsWindowVisible(hwnd)) return TRUE;
	wchar_t title[256] = { 0 };
	GetWindowTextW(hwnd, title, 256);
	if (!title[0]) return TRUE;
	DWORD pid = 0;
	GetWindowThreadProcessId(hwnd, &pid);
	if (!pid) return TRUE;
	const std::wstring path = processExePath(pid);
	if (path.empty()) return TRUE;
	const std::wstring exe = exeBaseName(path);
	if (_wcsicmp(exe.c_str(), L"ApplicationFrameHost.exe") == 0) return TRUE;
	addUniqueExe(*out, exe);
	return TRUE;
}

struct PickEntry {
	std::wstring title;
	std::wstring exe;
};

static BOOL CALLBACK pickAppsProc(HWND hwnd, LPARAM lParam) {
	std::vector<PickEntry>* out = (std::vector<PickEntry>*)lParam;
	if (!IsWindowVisible(hwnd)) return TRUE;
	wchar_t title[256] = { 0 };
	GetWindowTextW(hwnd, title, 256);
	if (!title[0]) return TRUE;
	DWORD pid = 0;
	GetWindowThreadProcessId(hwnd, &pid);
	if (!pid) return TRUE;
	const std::wstring path = processExePath(pid);
	if (path.empty()) return TRUE;
	const std::wstring exe = exeBaseName(path);
	if (isOwnExe(exe)) return TRUE;
	if (_wcsicmp(exe.c_str(), L"ApplicationFrameHost.exe") == 0) return TRUE;
	PickEntry e;
	e.title = title;
	e.exe = exe;
	out->push_back(e);
	return TRUE;
}

static int langIndexToValue(int idx) {
	if (idx == 1) return 0; // Luôn Tắt
	if (idx == 2) return 1; // Luôn Bật
	return -1;              // Mặc định
}
static int langValueToIndex(int v) {
	if (v == 0) return 1;
	if (v == 1) return 2;
	return 0;
}

SpecialCasesDialog::SpecialCasesDialog(const HINSTANCE& hInstance, const int& resourceId)
	: BaseDialog(hInstance, resourceId) {
}

SpecialCasesDialog::~SpecialCasesDialog() {
	for (auto& kv : iconCache) {
		if (kv.second) DestroyIcon(kv.second);
	}
	iconCache.clear();
}

void SpecialCasesDialog::fillData() {
}

HWND SpecialCasesDialog::findStaticExact(HWND parent, const wchar_t* text) {
	if (!parent || !text) return NULL;
	for (HWND c = GetWindow(parent, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) {
		wchar_t cls[32] = { 0 };
		GetClassNameW(c, cls, 32);
		if (_wcsicmp(cls, L"Static") != 0) continue;
		wchar_t txt[256] = { 0 };
		GetWindowTextW(c, txt, 255);
		if (wcscmp(txt, text) == 0) return c;
	}
	return NULL;
}

std::wstring SpecialCasesDialog::comboText(HWND combo) const {
	if (!combo) return L"";
	wchar_t buf[512] = { 0 };
	SendMessageW(combo, WM_GETTEXT, 512, (LPARAM)buf);
	return buf;
}

std::wstring SpecialCasesDialog::selectedListExe() const {
	if (!listApps) return L"";
	const int sel = (int)SendMessageW(listApps, LB_GETCURSEL, 0, 0);
	if (sel == LB_ERR) return L"";
	wchar_t buf[512] = { 0 };
	SendMessageW(listApps, LB_GETTEXT, sel, (LPARAM)buf);
	return buf;
}

HICON SpecialCasesDialog::appIcon(const std::wstring& exe) {
	auto it = iconCache.find(exe);
	if (it != iconCache.end()) return it->second;
	SHFILEINFOW sfi = { 0 };
	HICON icon = NULL;
	wchar_t full[MAX_PATH] = { 0 };
	if (SearchPathW(NULL, exe.c_str(), NULL, MAX_PATH, full, NULL)) {
		if (SHGetFileInfoW(full, 0, &sfi, sizeof(sfi), SHGFI_ICON | SHGFI_SMALLICON)) icon = sfi.hIcon;
	}
	if (!icon) {
		if (SHGetFileInfoW(L"application.exe", FILE_ATTRIBUTE_NORMAL, &sfi, sizeof(sfi),
			SHGFI_ICON | SHGFI_SMALLICON | SHGFI_USEFILEATTRIBUTES)) {
			icon = sfi.hIcon;
		}
	}
	iconCache[exe] = icon;
	return icon;
}

void SpecialCasesDialog::populateApps(const std::wstring& keepExe) {
	if (!comboApp) return;
	std::vector<std::wstring> apps;
	EnumWindows(collectAppsProc, (LPARAM)&apps);
	std::sort(apps.begin(), apps.end(), [](const std::wstring& a, const std::wstring& b) {
		return _wcsicmp(a.c_str(), b.c_str()) < 0;
	});
	for (const SpecialCase& sc : getSpecialCases()) {
		addUniqueExe(apps, utf8ToWideString(sc.exe));
	}
	std::sort(apps.begin(), apps.end(), [](const std::wstring& a, const std::wstring& b) {
		return _wcsicmp(a.c_str(), b.c_str()) < 0;
	});
	SendMessageW(comboApp, CB_RESETCONTENT, 0, 0);
	for (const auto& exe : apps) {
		SendMessageW(comboApp, CB_ADDSTRING, 0, (LPARAM)exe.c_str());
	}
	int sel = 0;
	if (!keepExe.empty()) {
		for (size_t i = 0; i < apps.size(); i++) {
			if (_wcsicmp(apps[i].c_str(), keepExe.c_str()) == 0) {
				sel = (int)i;
				break;
			}
		}
	}
	SendMessageW(comboApp, CB_SETCURSEL, apps.empty() ? -1 : sel, 0);
}

void SpecialCasesDialog::refreshList() {
	if (!listApps) return;
	SendMessageW(listApps, LB_RESETCONTENT, 0, 0);
	for (const SpecialCase& sc : getSpecialCases()) {
		const std::wstring exe = utf8ToWideString(sc.exe);
		SendMessageW(listApps, LB_ADDSTRING, 0, (LPARAM)exe.c_str());
	}
	InvalidateRect(listApps, NULL, TRUE);
}

void SpecialCasesDialog::resetFields() {
	if (comboLang) SendMessageW(comboLang, CB_SETCURSEL, 0, 0);
	if (comboCode) SendMessageW(comboCode, CB_SETCURSEL, 0, 0);
	if (comboInput) SendMessageW(comboInput, CB_SETCURSEL, 0, 0);
	if (comboMech) SendMessageW(comboMech, CB_SETCURSEL, 0, 0);
}

void SpecialCasesDialog::selectOrAddApp(const std::wstring& exe) {
	if (!comboApp || exe.empty()) return;
	const int count = (int)SendMessageW(comboApp, CB_GETCOUNT, 0, 0);
	for (int i = 0; i < count; i++) {
		wchar_t buf[512] = { 0 };
		SendMessageW(comboApp, CB_GETLBTEXT, i, (LPARAM)buf);
		if (_wcsicmp(buf, exe.c_str()) == 0) {
			SendMessageW(comboApp, CB_SETCURSEL, i, 0);
			return;
		}
	}
	const int idx = (int)SendMessageW(comboApp, CB_ADDSTRING, 0, (LPARAM)exe.c_str());
	SendMessageW(comboApp, CB_SETCURSEL, idx, 0);
}

void SpecialCasesDialog::loadSelectionIntoFields() {
	const std::wstring exe = selectedListExe();
	if (exe.empty()) return;
	selectOrAddApp(exe);
	const int idx = findSpecialCase(wideStringToUtf8(exe));
	if (idx < 0) {
		resetFields();
		return;
	}
	const SpecialCase& sc = getSpecialCases()[idx];
	SendMessageW(comboLang, CB_SETCURSEL, langValueToIndex(sc.lang), 0);
	SendMessageW(comboCode, CB_SETCURSEL, sc.code >= 0 ? sc.code + 1 : 0, 0);
	SendMessageW(comboInput, CB_SETCURSEL, sc.input >= 0 ? sc.input + 1 : 0, 0);
	SendMessageW(comboMech, CB_SETCURSEL, sc.mech >= 0 ? sc.mech + 1 : 0, 0);
}

void SpecialCasesDialog::onRefresh() {
	populateApps(comboText(comboApp));
}

void SpecialCasesDialog::onBrowse() {
	wchar_t file[MAX_PATH] = { 0 };
	OPENFILENAMEW ofn = { 0 };
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = hDlg;
	ofn.lpstrFilter = L"Ứng dụng (*.exe)\0*.exe\0Tất cả tệp (*.*)\0*.*\0";
	ofn.lpstrFile = file;
	ofn.nMaxFile = MAX_PATH;
	ofn.lpstrTitle = L"Chọn ứng dụng";
	ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER;
	if (!GetOpenFileNameW(&ofn)) return;
	selectOrAddApp(exeBaseName(file));
}

void SpecialCasesDialog::onPick() {
	std::vector<PickEntry> entries;
	EnumWindows(pickAppsProc, (LPARAM)&entries);
	HMENU menu = CreatePopupMenu();
	const size_t maxItems = 60;
	for (size_t i = 0; i < entries.size() && i < maxItems; i++) {
		std::wstring label = entries[i].title + L"   —   " + entries[i].exe;
		AppendMenuW(menu, MF_STRING, (UINT_PTR)(i + 1), label.c_str());
	}
	if (entries.empty()) {
		AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, L"(không có ứng dụng đang mở)");
	}
	POINT pt;
	GetCursorPos(&pt);
	SetForegroundWindow(hDlg);
	const int cmd = (int)TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_LEFTALIGN | TPM_TOPALIGN, pt.x, pt.y, 0, hDlg, NULL);
	DestroyMenu(menu);
	PostMessageW(hDlg, WM_NULL, 0, 0);
	if (cmd > 0 && cmd <= (int)entries.size()) {
		selectOrAddApp(entries[(size_t)cmd - 1].exe);
	}
}

void SpecialCasesDialog::onAdd() {
	const std::wstring exe = comboText(comboApp);
	if (exe.empty() || isOwnExe(exe)) return;
	SpecialCase sc;
	sc.exe = wideStringToUtf8(exe);
	sc.lang = langIndexToValue((int)SendMessageW(comboLang, CB_GETCURSEL, 0, 0));
	const int ci = (int)SendMessageW(comboCode, CB_GETCURSEL, 0, 0);
	sc.code = ci > 0 ? ci - 1 : -1;
	const int ii = (int)SendMessageW(comboInput, CB_GETCURSEL, 0, 0);
	sc.input = ii > 0 ? ii - 1 : -1;
	const int mi = (int)SendMessageW(comboMech, CB_GETCURSEL, 0, 0);
	sc.mech = mi > 0 ? mi - 1 : -1;
	if (!upsertSpecialCase(sc)) return;
	refreshList();
	const int count = (int)SendMessageW(listApps, LB_GETCOUNT, 0, 0);
	for (int i = 0; i < count; i++) {
		wchar_t buf[512] = { 0 };
		SendMessageW(listApps, LB_GETTEXT, i, (LPARAM)buf);
		if (_wcsicmp(buf, exe.c_str()) == 0) {
			SendMessageW(listApps, LB_SETCURSEL, i, 0);
			break;
		}
	}
	InvalidateRect(listApps, NULL, TRUE);
}

void SpecialCasesDialog::onRemove() {
	const std::wstring exe = selectedListExe();
	if (exe.empty()) return;
	if (removeSpecialCase(wideStringToUtf8(exe))) {
		refreshList();
		resetFields();
	}
}

void SpecialCasesDialog::initDialog() {
	UIStyle::init();
	SET_DIALOG_ICON(IDI_APP_ICON);

	comboApp = GetDlgItem(hDlg, IDC_COMBO_SPECIAL_APP);
	comboLang = GetDlgItem(hDlg, IDC_COMBO_SPECIAL_LANG);
	comboCode = GetDlgItem(hDlg, IDC_COMBO_SPECIAL_CODE);
	comboInput = GetDlgItem(hDlg, IDC_COMBO_SPECIAL_INPUT);
	comboMech = GetDlgItem(hDlg, IDC_COMBO_SPECIAL_MECH);
	btnRefresh = GetDlgItem(hDlg, IDC_BUTTON_SPECIAL_REFRESH);
	btnBrowse = GetDlgItem(hDlg, IDC_BUTTON_SPECIAL_BROWSE);
	btnPick = GetDlgItem(hDlg, IDC_BUTTON_SPECIAL_PICK);
	btnAdd = GetDlgItem(hDlg, IDC_BUTTON_SPECIAL_ADD);
	btnRemove = GetDlgItem(hDlg, IDC_BUTTON_SPECIAL_REMOVE);
	btnClose = GetDlgItem(hDlg, IDC_BUTTON_SPECIAL_CLOSE);
	listApps = GetDlgItem(hDlg, IDC_LIST_SPECIAL_APPS);

	UIStyle::prepareDialog(hDlg, false);

	// language
	SendMessageW(comboLang, CB_ADDSTRING, 0, (LPARAM)L"Mặc định");
	SendMessageW(comboLang, CB_ADDSTRING, 0, (LPARAM)L"Luôn Tắt");
	SendMessageW(comboLang, CB_ADDSTRING, 0, (LPARAM)L"Luôn Bật");
	// code table
	SendMessageW(comboCode, CB_ADDSTRING, 0, (LPARAM)L"Mặc định");
	{
		vector<LPCTSTR>& codes = OpenKeyManager::getTableCode();
		for (size_t i = 0; i < codes.size(); i++) {
			SendMessageW(comboCode, CB_ADDSTRING, 0, (LPARAM)codes[i]);
		}
	}
	// input type
	SendMessageW(comboInput, CB_ADDSTRING, 0, (LPARAM)L"Mặc định");
	{
		vector<LPCTSTR>& inputs = OpenKeyManager::getInputType();
		for (size_t i = 0; i < inputs.size(); i++) {
			SendMessageW(comboInput, CB_ADDSTRING, 0, (LPARAM)inputs[i]);
		}
	}
	// mechanism
	SendMessageW(comboMech, CB_ADDSTRING, 0, (LPARAM)L"Mặc định");
	SendMessageW(comboMech, CB_ADDSTRING, 0, (LPARAM)L"Clipboard");
	SendMessageW(comboMech, CB_ADDSTRING, 0, (LPARAM)L"Gửi phím");
	resetFields();
	populateApps();

	createToolTip(btnRefresh, L"Tải lại danh sách ứng dụng đang mở");
	createToolTip(btnBrowse, L"Chọn tệp .exe...");
	createToolTip(btnPick, L"Chọn từ cửa sổ ứng dụng đang mở");
	createToolTip(btnAdd, L"Thêm mới hoặc cập nhật trường hợp đặc biệt");
	createToolTip(btnRemove, L"Xóa trường hợp đang chọn");

	layout();
	refreshList();
	applyTheme();
}

void SpecialCasesDialog::layout() {
	RECT wr = { 0, 0, S(600), S(500) };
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
	auto mvText = [&](const wchar_t* text, int x, int y, int w, int h) {
		mv(findStaticExact(hDlg, text), x, y, w, h);
	};

	// row 1: application
	mvText(L"Ứng dụng:", 24, 18, 82, 30);
	mv(comboApp, 110, 18, 338, 30);
	mv(btnRefresh, 456, 18, 36, 30);
	mv(btnBrowse, 496, 18, 36, 30);
	mv(btnPick, 536, 18, 36, 30);
	// row 2
	mvText(L"Tiếng Việt:", 24, 62, 82, 30);
	mv(comboLang, 110, 62, 190, 30);
	mvText(L"Bảng mã:", 316, 62, 78, 30);
	mv(comboCode, 398, 62, 178, 30);
	// row 3
	mvText(L"Kiểu gõ:", 24, 100, 82, 30);
	mv(comboInput, 110, 100, 190, 30);
	mvText(L"Cơ chế:", 316, 100, 78, 30);
	mv(comboMech, 398, 100, 178, 30);
	// row 4
	mv(btnAdd, 110, 146, 92, 30);
	mv(btnRemove, 210, 146, 76, 30);
	mvText(L"Chọn ứng dụng, thiết lập rồi bấm + Thêm.", 300, 146, 276, 30);
	// table headers
	mvText(L"Ứng dụng", 32, 186, 120, 18);
	mvText(L"Tiếng Việt", 252, 186, 84, 18);
	mvText(L"Bảng mã", 336, 186, 96, 18);
	mvText(L"Kiểu gõ", 440, 186, 70, 18);
	mvText(L"Cơ chế", 512, 186, 64, 18);

	// table list box with rounded frame (child inset so the corners stay hidden)
	rcListField = { S(24), S(206), S(576), S(436) };
	if (listApps) {
		LONG_PTR st = GetWindowLongPtr(listApps, GWL_STYLE);
		st &= ~(LONG_PTR)WS_BORDER;
		SetWindowLongPtr(listApps, GWL_STYLE, st);
		LONG_PTR ex = GetWindowLongPtr(listApps, GWL_EXSTYLE);
		ex &= ~(LONG_PTR)WS_EX_CLIENTEDGE;
		SetWindowLongPtr(listApps, GWL_EXSTYLE, ex);
		const int inset = S(4);
		const int w = (rcListField.right - rcListField.left) - inset * 2;
		const int h = (rcListField.bottom - rcListField.top) - inset * 2;
		SetWindowPos(listApps, NULL, rcListField.left + inset, rcListField.top + inset, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
		SendMessageW(listApps, LB_SETITEMHEIGHT, 0, S(34));
	}

	// bottom button
	mv(btnClose, 494, 452, 82, 32);
}

void SpecialCasesDialog::applyTheme() {
	UITheme::apply(hDlg, UITheme::resolveDark(vDarkMode));
	RedrawWindow(hDlg, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

INT_PTR SpecialCasesDialog::eventProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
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
		FillRect(hdc, &ps.rcPaint, UIStyle::windowBgBrush());
		if (rcListField.right > rcListField.left) {
			const UIStyle::Palette& p = UIStyle::palette();
			const float px = (float)UIStyle::dpi() / 96.0f;
			UIStyle::fillRoundRect(hdc, rcListField, S(8), p.editBg,
				listFocused ? p.accent : p.controlBorder, listFocused ? 1.5f * px : 1.0f * px);
		}
		EndPaint(hDlg, &ps);
		return TRUE;
	}
	case WM_CTLCOLORSTATIC:
	case WM_CTLCOLORBTN: {
		const UIStyle::Palette& p = UIStyle::palette();
		HDC hdc = (HDC)wParam;
		SetBkMode(hdc, TRANSPARENT);
		SetTextColor(hdc, p.textSecondary);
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
	case WM_COMMAND: {
		const int wmId = LOWORD(wParam);
		switch (wmId) {
		case IDCANCEL:
		case IDC_BUTTON_SPECIAL_CLOSE:
			AppDelegate::getInstance()->closeDialog(this);
			break;
		case IDC_BUTTON_SPECIAL_REFRESH:
			onRefresh();
			break;
		case IDC_BUTTON_SPECIAL_BROWSE:
			onBrowse();
			break;
		case IDC_BUTTON_SPECIAL_PICK:
			onPick();
			break;
		case IDC_BUTTON_SPECIAL_ADD:
			onAdd();
			break;
		case IDC_BUTTON_SPECIAL_REMOVE:
			onRemove();
			break;
		case IDC_LIST_SPECIAL_APPS: {
			const int code = HIWORD(wParam);
			if (code == LBN_SELCHANGE) {
				loadSelectionIntoFields();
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
			break;
		}
		break;
	}
	case WM_DRAWITEM: {
		LPDRAWITEMSTRUCT dis = (LPDRAWITEMSTRUCT)lParam;
		if (dis && dis->CtlID == IDC_LIST_SPECIAL_APPS) {
			const UIStyle::Palette& p = UIStyle::palette();
			HDC hdc = dis->hDC;
			RECT rc = dis->rcItem;
			UIStyle::fillSolid(hdc, rc, p.editBg);
			const bool sel = (dis->itemState & ODS_SELECTED) != 0;
			if (sel) {
				RECT pr = { rc.left + S(4), rc.top + S(2), rc.right - S(4), rc.bottom - S(2) };
				UIStyle::fillRoundRect(hdc, pr, S(6), p.accentSoft, UIStyle::NO_COLOR);
			}
			RECT sep = { rc.left + S(8), rc.bottom - S(1), rc.right - S(8), rc.bottom };
			UIStyle::fillSolid(hdc, sep, p.cardBorder);
			if (dis->itemID != (UINT)-1) {
				wchar_t buf[512] = { 0 };
				SendMessageW(dis->hwndItem, LB_GETTEXT, dis->itemID, (LPARAM)buf);
				const std::wstring exe = buf;
				const int idx = findSpecialCase(wideStringToUtf8(exe));
				const SpecialCase* sc = (idx >= 0) ? &getSpecialCases()[idx] : nullptr;
				const int iconSize = S(16);
				HICON icon = appIcon(exe);
				if (icon) {
					DrawIconEx(hdc, rc.left + S(8), rc.top + ((rc.bottom - rc.top) - iconSize) / 2, icon, iconSize, iconSize, 0, NULL, DI_NORMAL);
				}
				RECT tr = { rc.left + S(28), rc.top, rc.left + S(220), rc.bottom };
				UIStyle::drawText(hdc, exe.c_str(), tr, p.text, UIStyle::fontRegular(),
					DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);

				auto colText = [&](int colX, int colW, const wchar_t* txt, bool isDefault) {
					RECT r = { rc.left + S(colX), rc.top, rc.left + S(colX + colW), rc.bottom };
					UIStyle::drawText(hdc, txt, r, isDefault ? p.textSecondary : p.text, UIStyle::fontRegular(),
						DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
				};
				const int lang = sc ? sc->lang : -1;
				const wchar_t* langTxt = lang == 0 ? L"Luôn Tắt" : (lang == 1 ? L"Luôn Bật" : L"Mặc định");
				colText(224, 80, langTxt, lang < 0);

				std::wstring codeTxt = L"Mặc định";
				bool codeDef = true;
				if (sc && sc->code >= 0) {
					vector<LPCTSTR>& codes = OpenKeyManager::getTableCode();
					if (sc->code < (int)codes.size()) {
						codeTxt = codes[sc->code];
						codeDef = false;
					}
				}
				colText(308, 100, codeTxt.c_str(), codeDef);

				std::wstring inputTxt = L"Mặc định";
				bool inputDef = true;
				if (sc && sc->input >= 0) {
					vector<LPCTSTR>& inputs = OpenKeyManager::getInputType();
					if (sc->input < (int)inputs.size()) {
						inputTxt = inputs[sc->input];
						inputDef = false;
					}
				}
				colText(412, 68, inputTxt.c_str(), inputDef);

				const wchar_t* mechTxt = L"Mặc định";
				bool mechDef = true;
				if (sc && sc->mech == 0) { mechTxt = L"Clipboard"; mechDef = false; }
				else if (sc && sc->mech == 1) { mechTxt = L"Gửi phím"; mechDef = false; }
				colText(484, 58, mechTxt, mechDef);
			}
			return TRUE;
		}
		break;
	}
	}
	return FALSE;
}
