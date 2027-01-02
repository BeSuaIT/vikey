/*----------------------------------------------------------
OpenKey - The Cross platform Open source Vietnamese Keyboard application.

Copyright (C) 2019 Mai Vu Tuyen
Contact: maivutuyen.91@gmail.com
Github: https://github.com/tuyenvm/OpenKey
Fanpage: https://www.facebook.com/OpenKeyVN

This file is belong to the OpenKey project, Win32 version
which is released under GPL license.
You can fork, modify, improve this program. If you
redistribute your new version, it MUST be open source.
-----------------------------------------------------------*/
#include "OpenKeyManager.h"
#include <shlobj.h>
#include <cstdio>

static vector<LPCTSTR> _inputType = {
	_T("Telex"),
	_T("VNI"),
	_T("Telex đơn giản"),
	_T("Telex đơn giản 2"),
};

static vector<LPCTSTR> _tableCode = {
	_T("Unicode"),
	_T("TCVN3 (ABC)"),
	_T("VNI Windows"),
	_T("Unicode tổ hợp"),
	_T("Vietnamese Locale CP 1258"),
	_T("VISCII"),
	_T("VPS"),
	_T("BK HCM 1"),
	_T("BK HCM 2"),
	_T("Vietware X"),
	_T("Vietware F"),
};

/*-----------------------------------------------------------------------*/

extern void OpenKeyInit();
extern void OpenKeyFree();

unsigned short  OpenKeyManager::_lastKeyCode = 0;

vector<LPCTSTR>& OpenKeyManager::getInputType() {
	return _inputType;
}

vector<LPCTSTR>& OpenKeyManager::getTableCode() {
	return _tableCode;
}

void OpenKeyManager::initEngine() {
	OpenKeyInit();
}

void OpenKeyManager::freeEngine() {
	OpenKeyFree();
}

bool OpenKeyManager::checkUpdate(string& newVersion) {
	wstring dataW = OpenKeyHelper::getContentOfUrl(L"https://raw.githubusercontent.com/BeSuaIT/vikey/main/version.json");
	string data = wideStringToUtf8(dataW);

	//simple parse
	constexpr char versionNameStr[] = "\"versionName\":";
	constexpr char versionCodeStr[] = "\"versionCode\":";
	constexpr char numbers[] = "0123456789";
	size_t posBegin = string::npos;
	size_t posEnd = string::npos;

	posBegin = data.find("latestWinVersion");
	posBegin = data.find(versionNameStr, posBegin);
	posBegin += (sizeof(versionNameStr) - 1);
	posBegin = data.find('\"', posBegin);
	posBegin = data.find_first_of(numbers, posBegin);

	posEnd = data.find('\"', posBegin);

	if (posBegin == string::npos || posEnd == string::npos) {
		return false;
	}

	newVersion = data.substr(posBegin, posEnd - posBegin);

	// Compare dotted version names first (e.g. 2.5.0 > 2.4.1), so patch
	// releases work too; the numeric versionCode below is only a fallback.
	{
		int nmaj = 0, nmin = 0, npat = 0;
		if (sscanf_s(newVersion.c_str(), "%d.%d.%d", &nmaj, &nmin, &npat) >= 2) {
			const DWORD cur = OpenKeyHelper::getVersionNumber();
			const int cmaj = (int)(cur & 0xFF);
			const int cmin = (int)((cur >> 8) & 0xFF);
			const int cpat = (int)((cur >> 16) & 0xFF);
			if (nmaj != cmaj) return nmaj > cmaj;
			if (nmin != cmin) return nmin > cmin;
			return npat > cpat;
		}
	}

	posBegin = posEnd;
	posBegin = data.find(versionCodeStr, posBegin);
	posBegin += (sizeof(versionCodeStr) - 1);

	posEnd = data.find("}", posBegin);

	if (posBegin == string::npos || posEnd == string::npos) {
		return false;
	}

	auto shiftVersion = [](DWORD version) {
		return (version << 16) | (version & 0x00FF00) | (version >> 16 & 0xFF);
		};

	string newVersionCodeStr = data.substr(posBegin, posEnd - posBegin);
	DWORD newVersionCode = (DWORD)atoi(newVersionCodeStr.data());
	newVersionCode = shiftVersion(newVersionCode);

	DWORD currentVersionCode = OpenKeyHelper::getVersionNumber();
	currentVersionCode = shiftVersion(currentVersionCode);

	return newVersionCode > currentVersionCode;
}

static bool getDesktopDir(wchar_t* desktopPath, int count) {
	if (desktopPath == NULL || count <= 0) return false;
	desktopPath[0] = 0;
	if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_DESKTOPDIRECTORY, NULL, 0, desktopPath)) && desktopPath[0] != 0) {
		return true;
	}
	// Fallback for rare shells without a known desktop folder.
	SHGetFolderPathW(NULL, CSIDL_DESKTOP, NULL, 0, desktopPath);
	return desktopPath[0] != 0;
}

void OpenKeyManager::createDesktopShortcut() {
	CoInitialize(NULL);
	IShellLink* pShellLink = NULL;
	HRESULT hres;
	hres = CoCreateInstance(CLSID_ShellLink, NULL, CLSCTX_ALL,
							IID_IShellLink, (void**)&pShellLink);
	if (SUCCEEDED(hres)) {
		wstring path = OpenKeyHelper::getFullPath();
		pShellLink->SetPath(path.c_str());
		pShellLink->SetDescription(_T("ViKey - Bộ gõ Tiếng Việt"));
		pShellLink->SetIconLocation(path.c_str(), 0);

		IPersistFile* pPersistFile;
		hres = pShellLink->QueryInterface(IID_IPersistFile, (void**)&pPersistFile);

		if (SUCCEEDED(hres)) {
			wchar_t desktopPath[MAX_PATH + 1];
			wchar_t savePath[MAX_PATH + 16];
			if (getDesktopDir(desktopPath, MAX_PATH + 1)) {
				// Remove the shortcut created by older builds under the old name.
				wsprintfW(savePath, L"%s\\OpenKey.lnk", desktopPath);
				DeleteFileW(savePath);
				wsprintfW(savePath, L"%s\\ViKey.lnk", desktopPath);
				pPersistFile->Save(savePath, TRUE);
			}
			pPersistFile->Release();
		}
		pShellLink->Release();
	}
}

void OpenKeyManager::removeDesktopShortcut() {
	wchar_t desktopPath[MAX_PATH + 1];
	wchar_t savePath[MAX_PATH + 16];
	if (!getDesktopDir(desktopPath, MAX_PATH + 1)) return;
	wsprintfW(savePath, L"%s\\ViKey.lnk", desktopPath);
	DeleteFileW(savePath);
	// Also remove the legacy shortcut name used by older builds.
	wsprintfW(savePath, L"%s\\OpenKey.lnk", desktopPath);
	DeleteFileW(savePath);
}

namespace {
	CRITICAL_SECTION g_shortcutCs;
	bool g_shortcutInit = false;
	HANDLE g_shortcutEvent = NULL;
	std::vector<int> g_shortcutQueue;

	DWORD WINAPI shortcutWorker(LPVOID) {
		CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
		for (;;) {
			WaitForSingleObject(g_shortcutEvent, INFINITE);
			for (;;) {
				int create = -1;
				EnterCriticalSection(&g_shortcutCs);
				if (!g_shortcutQueue.empty()) {
					create = g_shortcutQueue.front();
					g_shortcutQueue.erase(g_shortcutQueue.begin());
				}
				LeaveCriticalSection(&g_shortcutCs);
				if (create < 0) break;
				if (create) OpenKeyManager::createDesktopShortcut();
				else OpenKeyManager::removeDesktopShortcut();
			}
		}
		return 0;
	}
}

void OpenKeyManager::updateDesktopShortcut(bool enable) {
	if (!g_shortcutInit) {
		InitializeCriticalSection(&g_shortcutCs);
		g_shortcutEvent = CreateEventW(NULL, FALSE, FALSE, NULL);
		HANDLE worker = CreateThread(NULL, 0, shortcutWorker, NULL, 0, NULL);
		if (worker) CloseHandle(worker);
		g_shortcutInit = true;
	}
	EnterCriticalSection(&g_shortcutCs);
	g_shortcutQueue.push_back(enable ? 1 : 0);
	LeaveCriticalSection(&g_shortcutCs);
	SetEvent(g_shortcutEvent);
}
