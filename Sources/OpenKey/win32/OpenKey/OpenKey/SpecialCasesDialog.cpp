/*----------------------------------------------------------
ViKey - Bộ gõ Tiếng Việt nguồn mở (fork từ OpenKey)

SpecialCasesDialog: "Trường hợp đặc biệt" settings window.
-----------------------------------------------------------*/
#include "SpecialCasesDialog.h"
#include "stdafx.h"
#include "AppDelegate.h"
#include "UITheme.h"
#include "UIStyle.h"
#include "ViDropdown.h"
#include <Shlobj.h>
#include <commdlg.h>
#include <windowsx.h>
#include <winver.h>
#include <tlhelp32.h>
#include <algorithm>
#include <vector>

#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "version.lib")

static inline int S(int v) { return UIStyle::scale(v); }

static const wchar_t* kPickFrameClass = L"ViKeyPickFrame";

static std::wstring exeBaseName(const std::wstring& path) {
	size_t p = path.find_last_of(L"\\/");
	return (p == std::wstring::npos) ? path : path.substr(p + 1);
}

static bool isOwnExe(const std::wstring& exe) {
	return _wcsicmp(exe.c_str(), L"ViKey64.exe") == 0 ||
		_wcsicmp(exe.c_str(), L"ViKey32.exe") == 0 ||
		_wcsicmp(exe.c_str(), L"ViKeyUpdate.exe") == 0 ||
		_wcsicmp(exe.c_str(), L"OpenKey64.exe") == 0 ||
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

struct ProcInfo {
	std::wstring exe;
	std::wstring path;
};

static BOOL CALLBACK collectVisibleAppsProc(HWND hwnd, LPARAM lParam) {
	std::vector<ProcInfo>* out = (std::vector<ProcInfo>*)lParam;
	if (!IsWindowVisible(hwnd)) return TRUE;
	wchar_t title[256] = { 0 };
	GetWindowTextW(hwnd, title, 256);
	if (!title[0]) return TRUE;
	DWORD pid = 0;
	GetWindowThreadProcessId(hwnd, &pid);
	if (!pid) return TRUE;
	const std::wstring path = processExePath(pid);
	if (path.empty()) return TRUE;
	ProcInfo pi;
	pi.exe = exeBaseName(path);
	pi.path = path;
	out->push_back(pi);
	return TRUE;
}

// Enumerates every running process (including background apps/services), like EVKey.
static void collectAllProcesses(std::vector<ProcInfo>& out) {
	HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	if (snap != INVALID_HANDLE_VALUE) {
		PROCESSENTRY32W pe = { 0 };
		pe.dwSize = sizeof(pe);
		if (Process32FirstW(snap, &pe)) {
			do {
				if (pe.th32ProcessID == 0 || pe.th32ProcessID == 4) continue;
				std::wstring exe = pe.szExeFile;
				if (exe.empty()) continue;
				if (_wcsicmp(exe.c_str(), L"System") == 0 || _wcsicmp(exe.c_str(), L"Registry") == 0 ||
					_wcsicmp(exe.c_str(), L"Memory Compression") == 0 || _wcsicmp(exe.c_str(), L"Secure System") == 0 ||
					_wcsicmp(exe.c_str(), L"Idle") == 0) {
					continue;
				}
				if (isOwnExe(exe)) continue;
				ProcInfo pi;
				pi.exe = exe;
				pi.path = processExePath(pe.th32ProcessID);
				out.push_back(pi);
			} while (Process32NextW(snap, &pe));
		}
		CloseHandle(snap);
	}
	if (out.empty()) {
		EnumWindows(collectVisibleAppsProc, (LPARAM)&out);
	}
}

static std::wstring getFileDescription(const std::wstring& path) {
	if (path.empty()) return L"";
	DWORD dummy = 0;
	const DWORD size = GetFileVersionInfoSizeW(path.c_str(), &dummy);
	if (!size) return L"";
	std::vector<BYTE> data(size);
	if (!GetFileVersionInfoW(path.c_str(), 0, size, data.data())) return L"";
	struct LangAndCodePage { WORD language; WORD codePage; };
	LangAndCodePage* lang = nullptr;
	UINT cb = 0;
	if (!VerQueryValueW(data.data(), L"\\VarFileInfo\\Translation", (LPVOID*)&lang, &cb) || cb < sizeof(LangAndCodePage) || !lang) {
		return L"";
	}
	wchar_t key[128];
	swprintf_s(key, L"\\StringFileInfo\\%04x%04x\\FileDescription", lang[0].language, lang[0].codePage);
	wchar_t* desc = nullptr;
	UINT len = 0;
	if (VerQueryValueW(data.data(), key, (LPVOID*)&desc, &len) && desc && len > 1) {
		std::wstring s(desc);
		while (!s.empty() && (s.back() == L' ' || s.back() == L'\t' || s.back() == L'\r' || s.back() == L'\n')) s.pop_back();
		return s;
	}
	return L"";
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
	if (hlwnd && IsWindow(hlwnd)) DestroyWindow(hlwnd);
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

int SpecialCasesDialog::findAppIndexByExe(const std::wstring& exe) const {
	for (size_t i = 0; i < appItems.size(); i++) {
		if (_wcsicmp(appItems[i].exe.c_str(), exe.c_str()) == 0) return (int)i;
	}
	return -1;
}

std::wstring SpecialCasesDialog::displayForExe(const std::wstring& exe) const {
	const int idx = findAppIndexByExe(exe);
	if (idx >= 0 && !appItems[idx].display.empty()) return appItems[idx].display;
	return exe;
}

std::wstring SpecialCasesDialog::selectedAppExe() const {
	if (!comboApp) return L"";
	const int sel = (int)SendMessageW(comboApp, CB_GETCURSEL, 0, 0);
	if (sel == CB_ERR) return L"";
	const int idx = (int)SendMessageW(comboApp, CB_GETITEMDATA, (WPARAM)sel, 0);
	if (idx >= 0 && idx < (int)appItems.size()) return appItems[idx].exe;
	return comboText(comboApp);
}

HICON SpecialCasesDialog::appIcon(const std::wstring& exe, const std::wstring& path) {
	auto it = iconCache.find(exe);
	if (it != iconCache.end()) return it->second;
	SHFILEINFOW sfi = { 0 };
	HICON icon = NULL;
	if (!path.empty()) {
		if (SHGetFileInfoW(path.c_str(), 0, &sfi, sizeof(sfi), SHGFI_ICON | SHGFI_SMALLICON)) icon = sfi.hIcon;
	}
	if (!icon) {
		wchar_t full[MAX_PATH] = { 0 };
		if (SearchPathW(NULL, exe.c_str(), NULL, MAX_PATH, full, NULL)) {
			if (SHGetFileInfoW(full, 0, &sfi, sizeof(sfi), SHGFI_ICON | SHGFI_SMALLICON)) icon = sfi.hIcon;
		}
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

void SpecialCasesDialog::fillAppCombo(const std::wstring& keepExe) {
	if (!comboApp) return;
	SendMessageW(comboApp, CB_RESETCONTENT, 0, 0);
	int sel = -1;
	for (int i = 0; i < (int)appItems.size(); i++) {
		SendMessageW(comboApp, CB_ADDSTRING, 0, (LPARAM)appItems[i].display.c_str());
		SendMessageW(comboApp, ViDropdown::DDM_SETITEMICON, (WPARAM)i, (LPARAM)appItems[i].icon);
		SendMessageW(comboApp, CB_SETITEMDATA, (WPARAM)i, (LPARAM)i);
		if (!keepExe.empty() && _wcsicmp(appItems[i].exe.c_str(), keepExe.c_str()) == 0) sel = i;
	}
	if (sel < 0 && !appItems.empty()) sel = 0;
	SendMessageW(comboApp, CB_SETCURSEL, (WPARAM)sel, 0);
}

void SpecialCasesDialog::populateApps(const std::wstring& keepExe) {
	std::vector<ProcInfo> procs;
	collectAllProcesses(procs);

	std::vector<AppItem> items;
	auto addItem = [&](const std::wstring& exe, const std::wstring& path) {
		if (exe.empty() || isOwnExe(exe)) return;
		for (auto& it : items) {
			if (_wcsicmp(it.exe.c_str(), exe.c_str()) == 0) {
				if (it.path.empty() && !path.empty()) it.path = path;
				return;
			}
		}
		AppItem it;
		it.exe = exe;
		it.path = path;
		const std::wstring desc = getFileDescription(path);
		if (desc.empty() || _wcsicmp(desc.c_str(), exe.c_str()) == 0) it.display = exe;
		else it.display = desc + L" (" + exe + L")";
		it.icon = appIcon(exe, path);
		items.push_back(it);
	};

	for (const auto& p : procs) addItem(p.exe, p.path);
	for (const SpecialCase& sc : getSpecialCases()) addItem(utf8ToWideString(sc.exe), L"");

	std::sort(items.begin(), items.end(), [](const AppItem& a, const AppItem& b) {
		int c = _wcsicmp(a.display.c_str(), b.display.c_str());
		if (c == 0) c = _wcsicmp(a.exe.c_str(), b.exe.c_str());
		return c < 0;
	});
	appItems.swap(items);
	fillAppCombo(keepExe);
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
	if (!comboApp || exe.empty() || isOwnExe(exe)) return;
	const int idx = findAppIndexByExe(exe);
	if (idx >= 0) {
		SendMessageW(comboApp, CB_SETCURSEL, (WPARAM)idx, 0);
		return;
	}
	AppItem it;
	it.exe = exe;
	wchar_t full[MAX_PATH] = { 0 };
	if (SearchPathW(NULL, exe.c_str(), NULL, MAX_PATH, full, NULL)) it.path = full;
	const std::wstring desc = getFileDescription(it.path);
	if (desc.empty() || _wcsicmp(desc.c_str(), exe.c_str()) == 0) it.display = exe;
	else it.display = desc + L" (" + exe + L")";
	it.icon = appIcon(exe, it.path);
	appItems.push_back(it);
	std::sort(appItems.begin(), appItems.end(), [](const AppItem& a, const AppItem& b) {
		int c = _wcsicmp(a.display.c_str(), b.display.c_str());
		if (c == 0) c = _wcsicmp(a.exe.c_str(), b.exe.c_str());
		return c < 0;
	});
	fillAppCombo(exe);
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
	populateApps(selectedAppExe());
}

void SpecialCasesDialog::onBrowse() {
	wchar_t file[MAX_PATH] = { 0 };
	OPENFILENAMEW ofn = { 0 };
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = hDlg;
	ofn.lpstrFilter = vEnglishInterface
		? L"Applications (*.exe)\0*.exe\0All files (*.*)\0*.*\0"
		: L"Ứng dụng (*.exe)\0*.exe\0Tất cả tệp (*.*)\0*.*\0";
	ofn.lpstrFile = file;
	ofn.nMaxFile = MAX_PATH;
	ofn.lpstrTitle = tr(L"Chọn ứng dụng");
	ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER;
	if (!GetOpenFileNameW(&ofn)) return;
	const std::wstring exe = exeBaseName(file);
	selectOrAddApp(exe);
}

void SpecialCasesDialog::onPick() {
	// kept as a fallback for programmatic BM_CLICK: behaves like click-to-arm picking
	beginPickDrag();
}

// ---------------------------------------------------------------------------
// Drag & drop window picker
// ---------------------------------------------------------------------------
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

void SpecialCasesDialog::ensurePickFrameClass() {
	static bool registered = false;
	if (registered) return;
	WNDCLASSEXW wc = { sizeof(wc) };
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = pickFrameProc;
	wc.hInstance = GetModuleHandleW(NULL);
	wc.hCursor = LoadCursor(NULL, IDC_CROSS);
	wc.hbrBackground = NULL;
	wc.lpszClassName = kPickFrameClass;
	RegisterClassExW(&wc);
	registered = true;
}

LRESULT CALLBACK SpecialCasesDialog::pickFrameProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_ERASEBKGND:
		return 1;
	case WM_PAINT: {
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(hwnd, &ps);
		RECT rc;
		GetClientRect(hwnd, &rc);
		UIStyle::fillSolid(hdc, rc, UIStyle::palette().accent);
		EndPaint(hwnd, &ps);
		return 0;
	}
	}
	return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT CALLBACK SpecialCasesDialog::pickButtonProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR refData) {
	SpecialCasesDialog* self = (SpecialCasesDialog*)refData;
	if (msg == WM_LBUTTONDOWN) {
		if (self) self->beginPickDrag();
		return 0;
	}
	if (msg == WM_LBUTTONUP) {
		return 0;
	}
	if (msg == WM_NCDESTROY) {
		RemoveWindowSubclass(hwnd, pickButtonProc, id);
	}
	return DefSubclassProc(hwnd, msg, wParam, lParam);
}

bool SpecialCasesDialog::appFromScreenPoint(POINT pt, std::wstring& exe, RECT* winRect) const {
	HWND hit = WindowFromPoint(pt);
	if (!hit) return false;
	if (hit == hlwnd) {
		// the layered highlight is click-through, but be defensive: look at the next window below it
		HWND below = GetWindow(hit, GW_HWNDNEXT);
		while (below && below == hlwnd) below = GetWindow(below, GW_HWNDNEXT);
		if (below) hit = below;
	}
	HWND root = GetAncestor(hit, GA_ROOT);
	if (!root) return false;
	DWORD pid = 0;
	GetWindowThreadProcessId(root, &pid);
	if (!pid || pid == GetCurrentProcessId()) return false;
	const std::wstring path = processExePath(pid);
	if (path.empty()) return false;
	const std::wstring base = exeBaseName(path);
	if (base.empty() || isOwnExe(base)) return false;
	exe = base;
	if (winRect) GetWindowRect(root, winRect);
	return true;
}

void SpecialCasesDialog::beginPickDrag() {
	if (pickMode) return;
	pickMode = true;
	pickArmed = false;
	ensurePickFrameClass();
	if (!hlwnd) {
		hlwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE,
			kPickFrameClass, L"", WS_POPUP, 0, 0, 10, 10, hDlg, NULL, GetModuleHandleW(NULL), NULL);
		if (hlwnd) SetLayeredWindowAttributes(hlwnd, 0, 215, LWA_ALPHA);
	}
	SetCapture(hDlg);
	SetCursor(LoadCursor(NULL, IDC_CROSS));
	SetTimer(hDlg, 0x51, 30, NULL);
	updatePickHighlight();
}

void SpecialCasesDialog::endPickDrag(bool apply) {
	if (!pickMode) return;
	if (hDlg) KillTimer(hDlg, 0x51);
	if (apply) {
		POINT pt;
		GetCursorPos(&pt);
		std::wstring exe;
		if (appFromScreenPoint(pt, exe, NULL)) {
			selectOrAddApp(exe);
		}
	}
	pickMode = false;
	pickArmed = false;
	if (GetCapture() == hDlg) ReleaseCapture();
	if (hlwnd) ShowWindow(hlwnd, SW_HIDE);
	SetCursor(LoadCursor(NULL, IDC_ARROW));
}

void SpecialCasesDialog::updatePickHighlight() {
	if (!pickMode || !hlwnd) return;
	POINT pt;
	GetCursorPos(&pt);
	SetCursor(LoadCursor(NULL, IDC_CROSS));
	std::wstring exe;
	RECT wr;
	if (!appFromScreenPoint(pt, exe, &wr)) {
		if (IsWindowVisible(hlwnd)) ShowWindow(hlwnd, SW_HIDE);
		return;
	}
	const int w = wr.right - wr.left;
	const int h = wr.bottom - wr.top;
	if (w <= 0 || h <= 0) {
		ShowWindow(hlwnd, SW_HIDE);
		return;
	}
	const int t = S(5);
	HRGN outer = CreateRectRgn(0, 0, w, h);
	HRGN inner = CreateRectRgn(t, t, w - t, h - t);
	CombineRgn(outer, outer, inner, RGN_DIFF);
	DeleteObject(inner);
	SetWindowRgn(hlwnd, outer, TRUE);
	SetWindowPos(hlwnd, HWND_TOPMOST, wr.left, wr.top, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
	SetLayeredWindowAttributes(hlwnd, 0, 215, LWA_ALPHA);
}

// Polled while picking so the highlight follows the cursor and the target is
// selected even if mouse capture was lost for any reason.
void SpecialCasesDialog::pollPick() {
	if (!pickMode) {
		KillTimer(hDlg, 0x51);
		return;
	}
	SetCursor(LoadCursor(NULL, IDC_CROSS));
	const bool leftDown = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
	const bool rightDown = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
	const bool escDown = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;
	if (rightDown || escDown) {
		endPickDrag(false);
		return;
	}
	const bool overOwn = [this]() -> bool {
		POINT pt;
		GetCursorPos(&pt);
		HWND hit = WindowFromPoint(pt);
		if (!hit) return false;
		HWND root = GetAncestor(hit, GA_ROOT);
		DWORD pid = 0;
		if (root) GetWindowThreadProcessId(root, &pid);
		return pid == GetCurrentProcessId();
	}();
	if (!pickArmed) {
		if (leftDown) {
			updatePickHighlight();
		} else {
			// button released: pick the window below the cursor, or stay armed if still on our dialog
			if (overOwn) {
				pickArmed = true;
				if (hlwnd) ShowWindow(hlwnd, SW_HIDE);
			} else {
				endPickDrag(true);
			}
		}
	} else {
		updatePickHighlight();
		if (leftDown) {
			if (overOwn) endPickDrag(false);
			else endPickDrag(true);
		}
	}
}

// ---------------------------------------------------------------------------
// Dialog
// ---------------------------------------------------------------------------
void SpecialCasesDialog::onAdd() {
	const std::wstring exe = selectedAppExe();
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
	saveConfigFile();
}

void SpecialCasesDialog::onRemove() {
	const std::wstring exe = selectedListExe();
	if (exe.empty()) return;
	if (removeSpecialCase(wideStringToUtf8(exe))) {
		refreshList();
		resetFields();
		saveConfigFile();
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
	SendMessageW(comboLang, CB_ADDSTRING, 0, (LPARAM)tr(L"Mặc định"));
	SendMessageW(comboLang, CB_ADDSTRING, 0, (LPARAM)tr(L"Luôn Tắt"));
	SendMessageW(comboLang, CB_ADDSTRING, 0, (LPARAM)tr(L"Luôn Bật"));
	// code table
	SendMessageW(comboCode, CB_ADDSTRING, 0, (LPARAM)tr(L"Mặc định"));
	{
		vector<LPCTSTR>& codes = OpenKeyManager::getTableCode();
		for (size_t i = 0; i < codes.size(); i++) {
			wstring text = tr(wstring(codes[i]));
			SendMessageW(comboCode, CB_ADDSTRING, 0, (LPARAM)text.c_str());
		}
	}
	// input type
	SendMessageW(comboInput, CB_ADDSTRING, 0, (LPARAM)tr(L"Mặc định"));
	{
		vector<LPCTSTR>& inputs = OpenKeyManager::getInputType();
		for (size_t i = 0; i < inputs.size(); i++) {
			wstring text = tr(wstring(inputs[i]));
			SendMessageW(comboInput, CB_ADDSTRING, 0, (LPARAM)text.c_str());
		}
	}
	// mechanism
	SendMessageW(comboMech, CB_ADDSTRING, 0, (LPARAM)tr(L"Mặc định"));
	SendMessageW(comboMech, CB_ADDSTRING, 0, (LPARAM)L"Clipboard");
	SendMessageW(comboMech, CB_ADDSTRING, 0, (LPARAM)tr(L"Gửi phím"));
	resetFields();
	populateApps();

	// the crosshair button drags a picker onto any window
	if (btnPick) SetWindowSubclass(btnPick, pickButtonProc, 0x51, (DWORD_PTR)this);

	createToolTip(btnRefresh, L"Tải lại danh sách ứng dụng đang chạy");
	createToolTip(btnBrowse, L"Chọn tệp .exe...");
	createToolTip(btnPick, L"Kéo từ nút này thả lên cửa sổ ứng dụng cần chọn (hoặc bấm rồi bấm vào cửa sổ)");
	createToolTip(btnAdd, L"Thêm mới hoặc cập nhật trường hợp đặc biệt");
	createToolTip(btnRemove, L"Xóa trường hợp đang chọn");

	layout();
	refreshList();
	applyTheme();
	localizeDialog(hDlg);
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
	if (vEnglishInterface) {
		// "Typing method" and "Mechanism" are wider than the Vietnamese labels
		mvText(L"Kiểu gõ", 402, 186, 100, 18);
		mvText(L"Cơ chế", 505, 186, 72, 18);
	} else {
		mvText(L"Kiểu gõ", 440, 186, 70, 18);
		mvText(L"Cơ chế", 512, 186, 64, 18);
	}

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
	case WM_DESTROY:
		KillTimer(hDlg, 0x51);
		if (hlwnd && IsWindow(hlwnd)) {
			DestroyWindow(hlwnd);
			hlwnd = NULL;
		}
		break;
	case WM_TIMER:
		if (wParam == 0x51) {
			pollPick();
			return 0;
		}
		break;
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
	case WM_SETCURSOR:
		if (pickMode && LOWORD(lParam) == HTCLIENT) {
			SetCursor(LoadCursor(NULL, IDC_CROSS));
			return TRUE;
		}
		break;
	case WM_MOUSEMOVE:
		if (pickMode) {
			updatePickHighlight();
			return 0;
		}
		break;
	case WM_LBUTTONDOWN:
		if (pickMode) {
			if (hlwnd) ShowWindow(hlwnd, SW_HIDE);
			POINT pt;
			GetCursorPos(&pt);
			std::wstring exe;
			const bool ok = appFromScreenPoint(pt, exe, NULL);
			endPickDrag(ok);
			return 0;
		}
		break;
	case WM_LBUTTONUP:
		if (pickMode) {
			if (hlwnd) ShowWindow(hlwnd, SW_HIDE);
			POINT pt;
			GetCursorPos(&pt);
			std::wstring exe;
			RECT wr;
			if (appFromScreenPoint(pt, exe, &wr)) {
				endPickDrag(true);
			} else {
				// released over our own dialog: stay "armed"; the user can click a target window
				HWND hit = WindowFromPoint(pt);
				HWND root = hit ? GetAncestor(hit, GA_ROOT) : NULL;
				DWORD pid = 0;
				if (root) GetWindowThreadProcessId(root, &pid);
				if (pid != GetCurrentProcessId()) {
					endPickDrag(false);
				} else {
					if (hlwnd) ShowWindow(hlwnd, SW_HIDE);
					SetCursor(LoadCursor(NULL, IDC_CROSS));
				}
			}
			return 0;
		}
		break;
	case WM_RBUTTONDOWN:
		if (pickMode) {
			endPickDrag(false);
			return 0;
		}
		break;
	case WM_CAPTURECHANGED:
		if (pickMode && (HWND)lParam != hDlg) {
			pickMode = false;
			if (hlwnd) ShowWindow(hlwnd, SW_HIDE);
			SetCursor(LoadCursor(NULL, IDC_ARROW));
		}
		return 0;
	case WM_CANCELMODE:
		if (pickMode) {
			endPickDrag(false);
			return 0;
		}
		break;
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
				const int ai = findAppIndexByExe(exe);
				HICON icon = appIcon(exe, ai >= 0 ? appItems[ai].path : L"");
				if (icon) {
					DrawIconEx(hdc, rc.left + S(8), rc.top + ((rc.bottom - rc.top) - iconSize) / 2, icon, iconSize, iconSize, 0, NULL, DI_NORMAL);
				}
				const std::wstring name = displayForExe(exe);
				RECT nameRc = { rc.left + S(28), rc.top, rc.left + S(220), rc.bottom };
				UIStyle::drawText(hdc, name.c_str(), nameRc, p.text, UIStyle::fontRegular(),
					DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);

				auto colText = [&](int colX, int colW, const wchar_t* txt, bool isDefault) {
					RECT r = { rc.left + S(colX), rc.top, rc.left + S(colX + colW), rc.bottom };
					UIStyle::drawText(hdc, txt, r, isDefault ? p.textSecondary : p.text, UIStyle::fontRegular(),
						DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
				};
				const int lang = sc ? sc->lang : -1;
				const wchar_t* langTxt = lang == 0 ? tr(L"Luôn Tắt") : (lang == 1 ? tr(L"Luôn Bật") : tr(L"Mặc định"));
				colText(224, 80, langTxt, lang < 0);

				std::wstring codeTxt = tr(L"Mặc định");
				bool codeDef = true;
				if (sc && sc->code >= 0) {
					vector<LPCTSTR>& codes = OpenKeyManager::getTableCode();
					if (sc->code < (int)codes.size()) {
						codeTxt = tr(wstring(codes[sc->code]));
						codeDef = false;
					}
				}
				colText(308, 100, codeTxt.c_str(), codeDef);

				std::wstring inputTxt = tr(L"Mặc định");
				bool inputDef = true;
				if (sc && sc->input >= 0) {
					vector<LPCTSTR>& inputs = OpenKeyManager::getInputType();
					if (sc->input < (int)inputs.size()) {
						inputTxt = tr(wstring(inputs[sc->input]));
						inputDef = false;
					}
				}
				colText(412, 68, inputTxt.c_str(), inputDef);

				const wchar_t* mechTxt = tr(L"Mặc định");
				bool mechDef = true;
				if (sc && sc->mech == 0) { mechTxt = L"Clipboard"; mechDef = false; }
				else if (sc && sc->mech == 1) { mechTxt = tr(L"Gửi phím"); mechDef = false; }
				colText(484, 58, mechTxt, mechDef);
			}
			return TRUE;
		}
		break;
	}
	}
	return FALSE;
}
