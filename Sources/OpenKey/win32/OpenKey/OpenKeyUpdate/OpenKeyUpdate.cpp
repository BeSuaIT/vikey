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

#include "framework.h"
#include "OpenKeyUpdate.h"
#include <Urlmon.h>
#include <fstream>
#include <sstream>
#include <string>
#pragma comment(lib, "Urlmon.lib")

using namespace std;

INT_PTR CALLBACK MainDialogProcess(HWND, UINT, WPARAM, LPARAM);
void StartUpdate();
HWND hDlg;
int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

	hDlg = CreateDialogParam(hInstance, MAKEINTRESOURCE(IDD_DIALOG_UPDATER), 0, MainDialogProcess, 0);
	ShowWindow(hDlg, SW_SHOWNORMAL);
 
	MSG msg;
	// Main message loop:
	while (GetMessage(&msg, nullptr, 0, 0)) {
		if (!IsDialogMessage(hDlg, &msg)) {
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}
	return 0;
}

// Message handler for about box.
INT_PTR CALLBACK MainDialogProcess(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
	switch (message) {
	case WM_INITDIALOG:{
		HICON hIcon = LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_OPENKEYUPDATE));
		if (hIcon) {
			SendMessage(hDlg, WM_SETICON, ICON_BIG, (LPARAM)hIcon);
		}
		StartUpdate();
		return (INT_PTR)TRUE;
	}
    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

DWORD WINAPI UpdateThreadFunction(LPVOID lpParam) {
	WCHAR currentDir[MAX_PATH];
	GetCurrentDirectory(MAX_PATH, currentDir);
	WCHAR path[MAX_PATH];
	wsprintf(path, TEXT("%s\\_ViKey.temp"), currentDir);
	HRESULT res = URLDownloadToFile(NULL, L"https://raw.githubusercontent.com/BeSuaIT/vikey/main/version.json", path, 0, NULL);

	wstring data;
	if (res == S_OK) {
		std::wifstream t(path);
		std::wstringstream buffer;
		buffer << t.rdbuf();
		t.close();
		DeleteFile(path);
		data = buffer.str();
	} else {
		MessageBox(hDlg, _T("Không thể kiểm tra bản cập nhật. Vui lòng thử lại sau!"), _T("ViKey Update"), MB_OK);
		ExitProcess(0);
		return 0;
	}

	//simple parse
	size_t pos = data.find(L"latestWinVersion");
	if (pos == wstring::npos) {
		data = data.substr(data.find(L"latestVersion"));
	} else {
		data = data.substr(pos);
	}
	pos = data.find(L"\"versionName\":");
	if (pos == wstring::npos) {
		MessageBox(hDlg, _T("Không thể đọc thông tin phiên bản mới."), _T("ViKey Update"), MB_OK);
		ExitProcess(0);
		return 0;
	}
	data = data.substr(pos);
	data = data.substr(data.find(L":") + 1);
	data = data.substr(data.find(L"\"") + 1);
	wstring versionName = data.substr(0, data.find(L"\""));

#ifdef _WIN64
	const wchar_t* arch = L"x64";
	const wchar_t* mainExe = L"ViKey64.exe";
#else
	const wchar_t* arch = L"x86";
	const wchar_t* mainExe = L"ViKey32.exe";
#endif
	WCHAR updateUrl[MAX_PATH * 2];
	wsprintf(updateUrl, TEXT("https://github.com/BeSuaIT/vikey/releases/download/v%s/ViKey-%s-Windows-%s.zip"),
		versionName.c_str(), versionName.c_str(), arch);
	wsprintf(path, TEXT("%s\\_ViKeyUpdate.zip"), currentDir);
	res = URLDownloadToFile(NULL, updateUrl, path, 0, NULL);

	if (res == S_OK) {
		//remove old main executables (new ViKey names and legacy OpenKey names)
		DeleteFile(mainExe);
		DeleteFile(L"OpenKey64.exe");
		DeleteFile(L"OpenKey32.exe");
		//extract zip file
		WinExec("powershell.exe -NoP -NonI -Command \"Expand-Archive '.\\_ViKeyUpdate.zip' '.\\_ViKeyUpdate' -Force\" ", SW_HIDE);
		Sleep(5000);
		WCHAR src[MAX_PATH];
		wsprintf(src, TEXT("_ViKeyUpdate\\%s"), mainExe);
		MoveFileEx(src, mainExe, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
		DeleteFile(path);
		DeleteFile(L"_ViKeyUpdate\\ViKeyUpdate.exe");
		DeleteFile(L"_ViKeyUpdate\\ViKey64.exe");
		DeleteFile(L"_ViKeyUpdate\\ViKey32.exe");
		DeleteFile(L"_ViKeyUpdate\\OpenKeyUpdate.exe");
		DeleteFile(L"OpenKeyUpdate.exe");
		RemoveDirectory(L".\\_ViKeyUpdate");
		MessageBox(hDlg, _T("ViKey đã được cập nhật lên bản mới nhất!"), _T("ViKey Update"), MB_OK);
		ExitProcess(0);
	} else {
		MessageBox(hDlg, _T("Không thể tải bản cập nhật. Vui lòng thử lại sau!"), _T("ViKey Update"), MB_OK);
		ExitProcess(0);
	}
	return 0;
}

void StartUpdate() {
	DWORD hThread;
	HANDLE t = CreateThread(
							NULL,                   // default security attributes
							0,                      // use default stack size  
							UpdateThreadFunction,       // thread function name
							0,          // argument to thread function 
							0,                      // use default creation flags 
							&hThread);   // returns the thread identifier 
}