// Checks the strings used to register OpenKey to start with Windows.
// Issue #344 (bug 9): paths containing spaces must stay quoted both in the
// HKCU\...\Run value and in the schtasks /tr argument.
//
// Build & run: tests\startup_cmd_test\run.bat

#include <windows.h>
#include <cstdio>
#include <string>

#include "../../Sources/OpenKey/win32/OpenKey/OpenKey/OpenKeyHelper.h"

// Stubs normally provided by the app / engine.
wchar_t _logBuffer[1024];
int vRunAsAdmin = 0;

int vLanguage = 1, vInputType = 0, vFreeMark = 0, vCodeTable = 0, vCheckSpelling = 1;
int vUseModernOrthography = 0, vQuickTelex = 0, vSwitchKeyStatus = 0, vRestoreIfWrongSpelling = 1;
int vFixRecommendBrowser = 0, vUseMacro = 0, vUseMacroInEnglishMode = 0, vAutoCapsMacro = 0;
int vUseSmartSwitchKey = 0, vUpperCaseFirstChar = 0, vTempOffSpelling = 0, vAllowConsonantZFWJ = 0;
int vQuickStartConsonant = 0, vQuickEndConsonant = 0, vRememberCode = 0, vOtherLanguage = 0, vTempOffOpenKey = 0;

static int failures = 0;

static void expectEq(const wchar_t* name, const std::wstring& actual, const std::wstring& expected) {
	if (actual == expected) {
		wprintf(L"PASS %s\n", name);
	} else {
		failures++;
		wprintf(L"FAIL %s\n  expected: %s\n  actual  : %s\n", name, expected.c_str(), actual.c_str());
	}
}

int main() {
	SetConsoleOutputCP(65001);
	const std::wstring plain = L"C:\\OpenKey\\OpenKey64.exe";
	const std::wstring spaced = L"C:\\Program Files\\OpenKey\\OpenKey64.exe";
	const std::wstring unicode = L"D:\\Ứng dụng\\Từ điển\\OpenKey64.exe";

	// HKCU\Software\Microsoft\Windows\CurrentVersion\Run value
	expectEq(L"run value (no spaces)", OpenKeyHelper::buildRunOnStartupValue(plain),
		L"\"C:\\OpenKey\\OpenKey64.exe\"");
	expectEq(L"run value (with spaces)", OpenKeyHelper::buildRunOnStartupValue(spaced),
		L"\"C:\\Program Files\\OpenKey\\OpenKey64.exe\"");
	expectEq(L"run value (unicode)", OpenKeyHelper::buildRunOnStartupValue(unicode),
		L"\"D:\\Ứng dụng\\Từ điển\\OpenKey64.exe\"");

	// schtasks /tr:  /tr "\"C:\Program Files\OpenKey\OpenKey64.exe\""
	expectEq(L"schtasks command (with spaces)", OpenKeyHelper::buildRunOnStartupTaskCommand(spaced),
		L"schtasks /create /sc onlogon /tn OpenKey /rl highest /tr \"\\\"C:\\Program Files\\OpenKey\\OpenKey64.exe\\\"\" /f");
	expectEq(L"schtasks command (no spaces)", OpenKeyHelper::buildRunOnStartupTaskCommand(plain),
		L"schtasks /create /sc onlogon /tn OpenKey /rl highest /tr \"\\\"C:\\OpenKey\\OpenKey64.exe\\\"\" /f");

	wprintf(L"\n%s\n", failures == 0 ? L"All startup registration tests passed." : L"Some tests FAILED.");
	return failures == 0 ? 0 : 1;
}
