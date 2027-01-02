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
#include "stdafx.h"
#include "AppDelegate.h"
#include "OpenKeyKeyRules.h" // MASK_*, isUpperCaseKey(), engineCapsStatus(), isNonTextKey()

#pragma comment(lib, "imm32")
#define IMC_GETOPENSTATUS 0x0005

#define OTHER_CONTROL_KEY (_flag & MASK_ALT) || (_flag & MASK_CONTROL)
#define DYNA_DATA(macro, pos) (macro ? pData->macroData[pos] : pData->charData[pos])
#define EMPTY_HOTKEY 0xFE0000FE

static vector<string> _chromiumBrowser = {
	"chrome.exe", "brave.exe", "msedge.exe"
};

extern int vSendKeyStepByStep;
extern int vUseGrayIcon;
extern int vShowOnStartUp;
extern int vRunWithWindows;

static HHOOK hKeyboardHook;
static HHOOK hMouseHook;
static HWINEVENTHOOK hSystemEvent;
static KBDLLHOOKSTRUCT* keyboardData;
static MSLLHOOKSTRUCT* mouseData;
static vKeyHookState* pData;
static vector<Uint16> _syncKey;
static Uint32 _flag = 0, _lastFlag = 0, _privateFlag;
static bool _flagChanged = false, _isFlagKey;
static Uint16 _keycode;
static Uint16 _newChar, _newCharHi;

static vector<Uint16> _newCharString;
static Uint16 _newCharSize;
static bool _willSendControlKey = false;

static Uint16 _uniChar[2];
static int _i, _j, _k;
static Uint32 _tempChar;

static string macroText, macroContent;
static int _languageTemp = 0; //use for smart switch key
static vector<Byte> savedSmartSwitchKeyData; ////use for smart switch key

static bool _hasJustUsedHotKey = false;

static INPUT backspaceEvent[2];
static INPUT keyEvent[2];

// Re-read the modifier keys from the real keyboard state. Key-up events can be
// lost (Win+L, Ctrl+Alt+Del, UAC prompt, elevated windows), which left Ctrl/Alt
// stuck in _flag and made every hotkey (switch language, quick convert, ...)
// fail until OpenKey was restarted.
static void syncModifierState() {
	// Only clear modifiers that are really released. Newly pressed modifiers are
	// still applied explicitly by SetModifierMask() below, so this can never add
	// a bit for a synthetic key (e.g. the Shift used to send Shift+Insert).
	if (!(GetAsyncKeyState(VK_LSHIFT) & 0x8000) && !(GetAsyncKeyState(VK_RSHIFT) & 0x8000)) _flag &= ~MASK_SHIFT;
	if (!(GetAsyncKeyState(VK_LCONTROL) & 0x8000) && !(GetAsyncKeyState(VK_RCONTROL) & 0x8000)) _flag &= ~MASK_CONTROL;
	if (!(GetAsyncKeyState(VK_LMENU) & 0x8000) && !(GetAsyncKeyState(VK_RMENU) & 0x8000)) _flag &= ~MASK_ALT;
	if (!(GetAsyncKeyState(VK_LWIN) & 0x8000) && !(GetAsyncKeyState(VK_RWIN) & 0x8000)) _flag &= ~MASK_WIN;
	if (GetKeyState(VK_CAPITAL) & 1) _flag |= MASK_CAPITAL; else _flag &= ~MASK_CAPITAL;
	if (GetKeyState(VK_NUMLOCK) & 1) _flag |= MASK_NUMLOCK; else _flag &= ~MASK_NUMLOCK;
	if (GetKeyState(VK_SCROLL) & 1) _flag |= MASK_SCROLL; else _flag &= ~MASK_SCROLL;
}

LRESULT CALLBACK keyboardHookProcess(int nCode, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK mouseHookProcess(int nCode, WPARAM wParam, LPARAM lParam);
VOID CALLBACK winEventProcCallback(HWINEVENTHOOK hWinEventHook, DWORD dwEvent, HWND hwnd, LONG idObject, LONG idChild, DWORD dwEventThread, DWORD dwmsEventTime);

void OpenKeyFree() {
	UnhookWindowsHookEx(hMouseHook);
	UnhookWindowsHookEx(hKeyboardHook);
	UnhookWinEvent(hSystemEvent);
}

//---------------------------------------------------------------------------
// Special cases: per-application overrides (language, code table, input type,
// key sending mechanism). Stored as newline separated records in the registry:
//   exe|lang|code|input|mech   (-1 = use default)
// The older "excludedApps" list (applications that always type English) is
// migrated automatically and kept in sync for backwards compatibility.
//---------------------------------------------------------------------------
static vector<SpecialCase> _specialCases;
static string _lastForegroundExe; // last external foreground application
static bool _langForced = false;
static int _langBeforeSpecial = -1;
static bool _codeForced = false;
static int _codeBeforeSpecial = -1;
static bool _inputForced = false;
static int _inputBeforeSpecial = -1;
static bool _mechForced = false;
static int _mechBeforeSpecial = -1;

static bool isOwnAppName(const string& exeName) {
	return exeName.empty() || _stricmp(exeName.c_str(), "ViKey64.exe") == 0 ||
		_stricmp(exeName.c_str(), "ViKey32.exe") == 0 ||
		_stricmp(exeName.c_str(), "ViKeyUpdate.exe") == 0 ||
		_stricmp(exeName.c_str(), "OpenKey64.exe") == 0 ||
		_stricmp(exeName.c_str(), "OpenKey32.exe") == 0 ||
		_stricmp(exeName.c_str(), "OpenKeyUpdate.exe") == 0 ||
		_stricmp(exeName.c_str(), "TheOpenKeyProject") == 0 ||
		_stricmp(exeName.c_str(), "UnknownProgram") == 0;
}

static void addLegacyExcluded(const string& exeName) {
	if (isOwnAppName(exeName)) return;
	for (size_t i = 0; i < _specialCases.size(); i++) {
		if (_stricmp(_specialCases[i].exe.c_str(), exeName.c_str()) == 0) return;
	}
	SpecialCase sc;
	sc.exe = exeName;
	sc.lang = 0;
	sc.code = -1;
	sc.input = -1;
	sc.mech = -1;
	_specialCases.push_back(sc);
}

static void parseSpecialCasesString(const string& utf8) {
	size_t start = 0;
	while (start <= utf8.size()) {
		size_t end = utf8.find('\n', start);
		if (end == string::npos) end = utf8.size();
		string line = utf8.substr(start, end - start);
		if (!line.empty() && line.back() == '\r') line.pop_back();
		if (!line.empty()) {
			vector<string> parts;
			size_t p = 0;
			while (true) {
				size_t q = line.find('|', p);
				if (q == string::npos) {
					parts.push_back(line.substr(p));
					break;
				}
				parts.push_back(line.substr(p, q - p));
				p = q + 1;
			}
			SpecialCase sc;
			sc.exe = parts.size() > 0 ? parts[0] : "";
			sc.lang = -1;
			sc.code = -1;
			sc.input = -1;
			sc.mech = -1;
			if (parts.size() > 1) sc.lang = atoi(parts[1].c_str());
			if (parts.size() > 2) sc.code = atoi(parts[2].c_str());
			if (parts.size() > 3) sc.input = atoi(parts[3].c_str());
			if (parts.size() > 4) sc.mech = atoi(parts[4].c_str());
			if (!sc.exe.empty() && !isOwnAppName(sc.exe)) _specialCases.push_back(sc);
		}
		if (end == utf8.size()) break;
		start = end + 1;
	}
}

string getSpecialCasesSerialized() {
	string out;
	for (size_t i = 0; i < _specialCases.size(); i++) {
		const SpecialCase& sc = _specialCases[i];
		if (sc.exe.empty() || isOwnAppName(sc.exe)) continue;
		char buf[64];
		sprintf_s(buf, "|%d|%d|%d|%d\n", sc.lang, sc.code, sc.input, sc.mech);
		out += sc.exe;
		out += buf;
	}
	return out;
}

void setSpecialCasesFromSerialized(const string& data) {
	_specialCases.clear();
	parseSpecialCasesString(data);
	saveSpecialCases();
}

static void loadSpecialCases() {
	_specialCases.clear();
	wstring data = OpenKeyHelper::getRegString(_T("specialCases"));
	parseSpecialCasesString(wideStringToUtf8(data));
	// migrate the old exclusion list (always type English)
	wstring legacy = OpenKeyHelper::getRegString(_T("excludedApps"));
	string legacyUtf8 = wideStringToUtf8(legacy);
	size_t start = 0;
	while (start <= legacyUtf8.size()) {
		size_t end = legacyUtf8.find('\n', start);
		if (end == string::npos) end = legacyUtf8.size();
		string item = legacyUtf8.substr(start, end - start);
		if (!item.empty() && item.back() == '\r') item.pop_back();
		if (!item.empty()) addLegacyExcluded(item);
		if (end == legacyUtf8.size()) break;
		start = end + 1;
	}
}

void saveSpecialCases() {
	wstring data;
	wstring legacy;
	for (size_t i = 0; i < _specialCases.size(); i++) {
		const SpecialCase& sc = _specialCases[i];
		if (sc.exe.empty() || isOwnAppName(sc.exe)) continue;
		wchar_t buf[700];
		wsprintfW(buf, L"%s|%d|%d|%d|%d\n", utf8ToWideString(sc.exe).c_str(), sc.lang, sc.code, sc.input, sc.mech);
		data += buf;
		if (sc.lang == 0) {
			legacy += utf8ToWideString(sc.exe);
			legacy += L'\n';
		}
	}
	OpenKeyHelper::setRegString(_T("specialCases"), data);
	OpenKeyHelper::setRegString(_T("excludedApps"), legacy);
}

vector<SpecialCase>& getSpecialCases() {
	return _specialCases;
}

int findSpecialCase(const string& exeName) {
	if (exeName.empty()) return -1;
	for (size_t i = 0; i < _specialCases.size(); i++) {
		if (_stricmp(_specialCases[i].exe.c_str(), exeName.c_str()) == 0) return (int)i;
	}
	return -1;
}

bool upsertSpecialCase(const SpecialCase& sc) {
	if (isOwnAppName(sc.exe)) return false;
	const int idx = findSpecialCase(sc.exe);
	if (idx >= 0) _specialCases[idx] = sc;
	else _specialCases.push_back(sc);
	saveSpecialCases();
	return true;
}

bool removeSpecialCase(const string& exeName) {
	const int idx = findSpecialCase(exeName);
	if (idx < 0) return false;
	_specialCases.erase(_specialCases.begin() + idx);
	saveSpecialCases();
	return true;
}

bool isExcludedApp(const string& exeName) {
	if (isOwnAppName(exeName)) return false;
	const int idx = findSpecialCase(exeName);
	return idx >= 0 && _specialCases[idx].lang == 0;
}

bool addExcludedApp(const string& exeName) {
	if (isOwnAppName(exeName)) return false;
	const int idx = findSpecialCase(exeName);
	if (idx >= 0) {
		if (_specialCases[idx].lang == 0) return false;
		_specialCases[idx].lang = 0;
	} else {
		SpecialCase sc;
		sc.exe = exeName;
		sc.lang = 0;
		sc.code = -1;
		sc.input = -1;
		sc.mech = -1;
		_specialCases.push_back(sc);
	}
	saveSpecialCases();
	return true;
}

bool removeExcludedApp(const string& exeName) {
	const int idx = findSpecialCase(exeName);
	if (idx < 0) return false;
	SpecialCase& sc = _specialCases[idx];
	if (sc.lang != 0) return false;
	if (sc.code < 0 && sc.input < 0 && sc.mech < 0) {
		_specialCases.erase(_specialCases.begin() + idx);
	} else {
		sc.lang = -1;
	}
	saveSpecialCases();
	return true;
}

// Applies the special-case rules for the foreground application. Values that
// were in effect before entering a special app are restored when leaving it.
const string& getLastForegroundExe() {
	return _lastForegroundExe;
}

// Called when the user changes the code table while "Tự ghi nhớ bảng mã theo
// ứng dụng" is enabled: the choice is stored as a special case of the last
// active application.
void rememberCodeForLastApp(int code) {
	if (!vSpecialCasesEnabled) return;
	const string& app = _lastForegroundExe;
	if (app.empty() || isOwnAppName(app)) return;
	SpecialCase sc;
	const int idx = findSpecialCase(app);
	if (idx >= 0) {
		sc = _specialCases[idx];
	} else {
		sc.exe = app;
		sc.lang = -1;
		sc.code = -1;
		sc.input = -1;
		sc.mech = -1;
	}
	sc.exe = app;
	sc.code = code;
	upsertSpecialCase(sc);
}

static void applySpecialCaseRules(const string& exe, bool startup) {
	const int idx = vSpecialCasesEnabled ? findSpecialCase(exe) : -1;
	const SpecialCase* sc = (idx >= 0) ? &_specialCases[idx] : nullptr;

	// language
	if (sc && sc->lang >= 0) {
		if (!_langForced) {
			_langBeforeSpecial = vLanguage;
			_langForced = true;
		}
		if (vLanguage != sc->lang) {
			vLanguage = sc->lang;
			if (!startup) AppDelegate::getInstance()->onInputMethodChangedFromHotKey();
		}
	} else if (_langForced) {
		const int restore = _langBeforeSpecial;
		_langForced = false;
		_langBeforeSpecial = -1;
		if (restore >= 0 && vLanguage != restore) {
			vLanguage = restore;
			if (!startup) AppDelegate::getInstance()->onInputMethodChangedFromHotKey();
		}
	}

	// code table
	if (sc && sc->code >= 0) {
		if (!_codeForced) {
			_codeBeforeSpecial = vCodeTable;
			_codeForced = true;
		}
		if (vCodeTable != sc->code) {
			vCodeTable = sc->code;
			if (!startup) AppDelegate::getInstance()->onOverrideSettingsChanged();
		}
	} else if (_codeForced) {
		const int restore = _codeBeforeSpecial;
		_codeForced = false;
		_codeBeforeSpecial = -1;
		if (restore >= 0 && vCodeTable != restore) {
			vCodeTable = restore;
			if (!startup) AppDelegate::getInstance()->onOverrideSettingsChanged();
		}
	}

	// input type
	if (sc && sc->input >= 0) {
		if (!_inputForced) {
			_inputBeforeSpecial = vInputType;
			_inputForced = true;
		}
		if (vInputType != sc->input) {
			vInputType = sc->input;
			if (!startup) AppDelegate::getInstance()->onOverrideSettingsChanged();
		}
	} else if (_inputForced) {
		const int restore = _inputBeforeSpecial;
		_inputForced = false;
		_inputBeforeSpecial = -1;
		if (restore >= 0 && vInputType != restore) {
			vInputType = restore;
			if (!startup) AppDelegate::getInstance()->onOverrideSettingsChanged();
		}
	}

	// mechanism (clipboard / step by step)
	if (sc && sc->mech >= 0) {
		if (!_mechForced) {
			_mechBeforeSpecial = vSendKeyStepByStep;
			_mechForced = true;
		}
		vSendKeyStepByStep = sc->mech;
	} else if (_mechForced) {
		vSendKeyStepByStep = _mechBeforeSpecial;
		_mechForced = false;
	}
}

// Called when the user switches the typing language (hotkey / tray).
// With "auto exclude" enabled, switching to English adds the foreground app to
// the exclusion list and switching back to Vietnamese removes it again.
void onLanguageChangedForExcludedApps(const int& language) {
	if (!vSpecialCasesEnabled || !vAutoExcludeOnEnglish) return;
	const string exe = OpenKeyHelper::getFrontMostAppExecuteName();
	if (isOwnAppName(exe)) return;
	if (language == 0) addExcludedApp(exe);
	else removeExcludedApp(exe);
}

void OpenKeyInit() {
	APP_GET_DATA(vLanguage, 1);
	APP_GET_DATA(vInputType, 0);
	vFreeMark = 0;
	APP_GET_DATA(vCodeTable, 0);
	APP_GET_DATA(vCheckSpelling, 1);
	APP_GET_DATA(vUseModernOrthography, 0);
	APP_GET_DATA(vQuickTelex, 0);
	// Default hotkey is Ctrl + Shift (no letter key)
	APP_GET_DATA(vSwitchKeyStatus, DEFAULT_SWITCH_STATUS);
	APP_GET_DATA(vRestoreIfWrongSpelling, 1);
	APP_GET_DATA(vFixRecommendBrowser, 1);
	APP_GET_DATA(vUseMacro, 1);
	APP_GET_DATA(vUseMacroInEnglishMode, 0);
	APP_GET_DATA(vAutoCapsMacro, 0);
	APP_GET_DATA(vSendKeyStepByStep, 1);
	APP_GET_DATA(vUseGrayIcon, 0);
	APP_GET_DATA(vShowOnStartUp, 1);
	APP_GET_DATA(vRunWithWindows, 1);
	APP_GET_DATA(vUseSmartSwitchKey, 1);
	APP_GET_DATA(vUpperCaseFirstChar, 0);
	APP_GET_DATA(vAllowConsonantZFWJ, 0);
	APP_GET_DATA(vTempOffSpelling, 0);
	APP_GET_DATA(vQuickStartConsonant, 0);
	APP_GET_DATA(vQuickEndConsonant, 0);
	APP_GET_DATA(vSupportMetroApp, 0);
	APP_GET_DATA(vRunAsAdmin, 0);
	APP_GET_DATA(vCreateDesktopShortcut, 0);
	APP_GET_DATA(vCheckNewVersion, 0);
	APP_GET_DATA(vRememberCode, 1);
	APP_GET_DATA(vOtherLanguage, 1);
	APP_GET_DATA(vTempOffOpenKey, 0);
	APP_GET_DATA(vFixChromiumBrowser, 0);
	APP_GET_DATA(vDarkMode, 0);
	APP_GET_DATA(vAutoExcludeOnEnglish, 0);
	APP_GET_DATA(vSpecialCasesEnabled, 1);
	APP_GET_DATA(vTrayIconEFillOn, 1);
	APP_GET_DATA(vTrayIconEFillColor, (int)RGB(47, 176, 220));
	APP_GET_DATA(vTrayIconEBorderOn, 1);
	APP_GET_DATA(vTrayIconEBorderColor, (int)RGB(47, 176, 220));
	APP_GET_DATA(vTrayIconVFillOn, 1);
	APP_GET_DATA(vTrayIconVFillColor, (int)RGB(246, 103, 103));
	APP_GET_DATA(vTrayIconVBorderOn, 1);
	APP_GET_DATA(vTrayIconVBorderColor, (int)RGB(246, 103, 103));
	APP_GET_DATA(vEnglishInterface, 0);
	loadSpecialCases();

	//init convert tool
	APP_GET_DATA(convertToolDontAlertWhenCompleted, 0);
	APP_GET_DATA(convertToolToAllCaps, 0);
	APP_GET_DATA(convertToolToAllNonCaps, 0);
	APP_GET_DATA(convertToolToCapsFirstLetter, 0);
	APP_GET_DATA(convertToolToCapsEachWord, 0);
	APP_GET_DATA(convertToolRemoveMark, 0);
	APP_GET_DATA(convertToolFromCode, 0);
	APP_GET_DATA(convertToolToCode, 0);
	APP_GET_DATA(convertToolHotKey, EMPTY_HOTKEY);
	if (convertToolHotKey == 0) {
		convertToolHotKey = EMPTY_HOTKEY;
	}

	// Portable configuration next to the executable: ViKey.ini overrides the
	// registry settings when present, then the current settings are written back.
	loadConfigFile();

	// Register the startup entry only after vRunAsAdmin/vRunWithWindows have been
	// loaded: the admin mode uses a scheduled task, the normal mode uses the Run key.
	OpenKeyHelper::registerRunOnStartup(vRunWithWindows);

	pData = (vKeyHookState*)vKeyInit();

	//pre-create back key
	backspaceEvent[0].type = INPUT_KEYBOARD;
	backspaceEvent[0].ki.dwFlags = 0;
	backspaceEvent[0].ki.wVk = VK_BACK;
	backspaceEvent[0].ki.wScan = 0;
	backspaceEvent[0].ki.time = 0;
	backspaceEvent[0].ki.dwExtraInfo = 1;

	backspaceEvent[1].type = INPUT_KEYBOARD;
	backspaceEvent[1].ki.dwFlags = KEYEVENTF_KEYUP;
	backspaceEvent[1].ki.wVk = VK_BACK;
	backspaceEvent[1].ki.wScan = 0;
	backspaceEvent[1].ki.time = 0;
	backspaceEvent[1].ki.dwExtraInfo = 1;

	//get key state
	_flag = 0;
	if (GetKeyState(VK_LSHIFT) < 0 || GetKeyState(VK_RSHIFT) < 0) _flag |= MASK_SHIFT;
	if (GetKeyState(VK_LCONTROL) < 0 || GetKeyState(VK_RCONTROL) < 0) _flag |= MASK_CONTROL;
	if (GetKeyState(VK_LMENU) < 0 || GetKeyState(VK_RMENU) < 0) _flag |= MASK_ALT;
	if (GetKeyState(VK_LWIN) < 0 || GetKeyState(VK_RWIN) < 0) _flag |= MASK_WIN;
	if (GetKeyState(VK_NUMLOCK) < 0) _flag |= MASK_NUMLOCK;
	if (GetKeyState(VK_CAPITAL) == 1) _flag |= MASK_CAPITAL;
	if (GetKeyState(VK_SCROLL) < 0) _flag |= MASK_SCROLL;

	//init and load macro data
	DWORD macroDataSize;
	BYTE* macroData = OpenKeyHelper::getRegBinary(_T("macroData"), macroDataSize);
	initMacroMap((Byte*)macroData, (int)macroDataSize);

	//init and load smart switch key data
	DWORD smartSwitchKeySize;
	BYTE* data = OpenKeyHelper::getRegBinary(_T("smartSwitchKey"), smartSwitchKeySize);
	initSmartSwitchKey((Byte*)data, (int)smartSwitchKeySize);

	//init hook
	HINSTANCE hInstance = GetModuleHandle(NULL);
	hKeyboardHook = SetWindowsHookEx(WH_KEYBOARD_LL, keyboardHookProcess, hInstance, 0);
	hMouseHook = SetWindowsHookEx(WH_MOUSE_LL, mouseHookProcess, hInstance, 0);
	hSystemEvent = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, NULL, winEventProcCallback, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);

	// If the application in the foreground when ViKey starts has a special-case
	// rule, apply it right away (it is restored when leaving the application).
	const string startupApp = OpenKeyHelper::getFrontMostAppExecuteName();
	if (!isOwnAppName(startupApp)) _lastForegroundExe = startupApp;
	applySpecialCaseRules(startupApp, true);

	// Always keep ViKey.ini next to the executable up to date.
	saveConfigFile();
}

void saveSmartSwitchKeyData() {
	getSmartSwitchKeySaveData(savedSmartSwitchKeyData);
	OpenKeyHelper::setRegBinary(_T("smartSwitchKey"), savedSmartSwitchKeyData.data(), (int)savedSmartSwitchKeyData.size());
}

static void InsertKeyLength(const Uint8& len) {
	_syncKey.push_back(len);
}

static inline void prepareKeyEvent(INPUT& input, const Uint16& keycode, const bool& isPress, const DWORD& flag=0) {
	input.type = INPUT_KEYBOARD;
	input.ki.dwFlags = isPress ? flag : flag|KEYEVENTF_KEYUP;
	input.ki.wVk = keycode;
	input.ki.wScan = 0;
	input.ki.time = 0;
	input.ki.dwExtraInfo = 1;
}

static inline void prepareUnicodeEvent(INPUT& input, const Uint16& unicode, const bool& isPress) {
	input.type = INPUT_KEYBOARD;
	input.ki.wVk = 0;
	input.ki.wScan = unicode;
	input.ki.time = 0;
	input.ki.dwFlags = (isPress ? 0 : KEYEVENTF_KEYUP) | KEYEVENTF_UNICODE;
	input.ki.dwExtraInfo = 1;
}

static void SendCombineKey(const Uint16& key1, const Uint16& key2, const DWORD& flagKey1=0, const DWORD& flagKey2 = 0) {
	prepareKeyEvent(keyEvent[0], key1, true, flagKey1);
	SendInput(1, keyEvent, sizeof(INPUT));

	prepareKeyEvent(keyEvent[0], key2, true, flagKey2);
	prepareKeyEvent(keyEvent[1], key2, false, flagKey2);
	SendInput(2, keyEvent, sizeof(INPUT));

	prepareKeyEvent(keyEvent[0], key1, false, flagKey1);
	SendInput(1, keyEvent, sizeof(INPUT));
}

static void SendKeyCode(Uint32 data) {
	_newChar = (Uint16)data;
	if (!(data & CHAR_CODE_MASK)) {
		if (IS_DOUBLE_CODE(vCodeTable)) //VNI
			InsertKeyLength(1);

		_newChar = keyCodeToCharacter(data);
		if (_newChar == 0) {
			_newChar = (Uint16)data;
			prepareKeyEvent(keyEvent[0], _newChar, true);
			prepareKeyEvent(keyEvent[1], _newChar, false);
			SendInput(2, keyEvent, sizeof(INPUT));
		} else {
			prepareUnicodeEvent(keyEvent[0], _newChar, true);
			prepareUnicodeEvent(keyEvent[1], _newChar, false);
			SendInput(2, keyEvent, sizeof(INPUT));
		}
	} else {
		if (vCodeTable == 0) { //unicode 2 bytes code
			prepareUnicodeEvent(keyEvent[0], _newChar, true);
			prepareUnicodeEvent(keyEvent[1], _newChar, false);
			SendInput(2, keyEvent, sizeof(INPUT));
		} else if (vCodeTable != 3) { //legacy tables: single byte or two-byte (VNI, CP1258, BK HCM 2, Vietware X, ...)
			_newCharHi = HIBYTE(_newChar);
			_newChar = LOBYTE(_newChar);

			prepareUnicodeEvent(keyEvent[0], _newChar, true);
			prepareUnicodeEvent(keyEvent[1], _newChar, false);
			SendInput(2, keyEvent, sizeof(INPUT));

			if (_newCharHi > 32) {
				if (IS_DOUBLE_CODE(vCodeTable))
					InsertKeyLength(2);
				prepareUnicodeEvent(keyEvent[0], _newCharHi, true);
				prepareUnicodeEvent(keyEvent[1], _newCharHi, false);
				SendInput(2, keyEvent, sizeof(INPUT));
			} else {
				if (IS_DOUBLE_CODE(vCodeTable))
					InsertKeyLength(1);
			}
		} else if (vCodeTable == 3) { //Unicode Compound
			_newCharHi = (_newChar >> 13);
			_newChar &= 0x1FFF;
			_uniChar[0] = _newChar;
			_uniChar[1] = _newCharHi > 0 ? (_unicodeCompoundMark[_newCharHi - 1]) : 0;
			InsertKeyLength(_newCharHi > 0 ? 2 : 1);
			prepareUnicodeEvent(keyEvent[0], _uniChar[0], true);
			prepareUnicodeEvent(keyEvent[1], _uniChar[0], false);
			SendInput(2, keyEvent, sizeof(INPUT));
			if (_newCharHi > 0) {
				prepareUnicodeEvent(keyEvent[0], _uniChar[1], true);
				prepareUnicodeEvent(keyEvent[1], _uniChar[1], false);
				SendInput(2, keyEvent, sizeof(INPUT));
			}
		}
	}
}

static void SendBackspace() {
	SendInput(2, backspaceEvent, sizeof(INPUT));
	if (vSupportMetroApp && OpenKeyHelper::getLastAppExecuteName().compare("ApplicationFrameHost.exe") == 0) {//Metro App
		SendMessage(HWND_BROADCAST, WM_CHAR, VK_BACK, 0L);
		SendMessage(HWND_BROADCAST, WM_CHAR, VK_BACK, 0L);
	}
	if (IS_DOUBLE_CODE(vCodeTable)) { //VNI or Unicode Compound
		if (_syncKey.back() > 1) {
			/*if (!(vCodeTable == 3 && containUnicodeCompoundApp(FRONT_APP))) {
				SendInput(2, backspaceEvent, sizeof(INPUT));
			}*/
			SendInput(2, backspaceEvent, sizeof(INPUT));
			if (vSupportMetroApp && OpenKeyHelper::getLastAppExecuteName().compare("ApplicationFrameHost.exe") == 0) {//Metro App
				SendMessage(HWND_BROADCAST, WM_CHAR, VK_BACK, 0L);
				SendMessage(HWND_BROADCAST, WM_CHAR, VK_BACK, 0L);
			}
		}
		_syncKey.pop_back();
	}
}

static void SendEmptyCharacter() {
	if (IS_DOUBLE_CODE(vCodeTable)) //VNI or Unicode Compound
		InsertKeyLength(1);

	_newChar = 0x202F; //empty char

	prepareUnicodeEvent(keyEvent[0], _newChar, true);
	prepareUnicodeEvent(keyEvent[1], _newChar, false);
	SendInput(2, keyEvent, sizeof(INPUT));
}

static void SendNewCharString(const bool& dataFromMacro = false) {
	_j = 0;
	_newCharSize = dataFromMacro ? (Uint16)pData->macroData.size() : pData->newCharCount;
	if (_newCharString.size() < _newCharSize) {
		_newCharString.resize(_newCharSize);
	}
	_willSendControlKey = false;
	
	if (_newCharSize > 0) {
		for (_k = dataFromMacro ? 0 : pData->newCharCount - 1;
			dataFromMacro ? _k < pData->macroData.size() : _k >= 0;
			dataFromMacro ? _k++ : _k--) {

			_tempChar = DYNA_DATA(dataFromMacro, _k);
			if (_tempChar & PURE_CHARACTER_MASK) {
				_newCharString[_j++] = _tempChar;
				if (IS_DOUBLE_CODE(vCodeTable)) {
					InsertKeyLength(1);
				}
			} else if (!(_tempChar & CHAR_CODE_MASK)) {
				if (IS_DOUBLE_CODE(vCodeTable)) //VNI
					InsertKeyLength(1);
				_newCharString[_j++] = keyCodeToCharacter(_tempChar);
			} else {
				_newChar = _tempChar;
				if (vCodeTable == 0) {  //unicode 2 bytes code
					_newCharString[_j++] = _newChar;
				} else if (vCodeTable != 3) { //legacy tables: single byte or two-byte (VNI, CP1258, BK HCM 2, Vietware X, ...)
					_newCharHi = HIBYTE(_newChar);
					_newChar = LOBYTE(_newChar);
					_newCharString[_j++] = _newChar;

					if (_newCharHi > 32) {
						if (IS_DOUBLE_CODE(vCodeTable))
							InsertKeyLength(2);
						_newCharString[_j++] = _newCharHi;
						_newCharSize++;
					}
					else {
						if (IS_DOUBLE_CODE(vCodeTable))
							InsertKeyLength(1);
					}
				} else if (vCodeTable == 3) { //Unicode Compound
					_newCharHi = (_newChar >> 13);
					_newChar &= 0x1FFF;

					InsertKeyLength(_newCharHi > 0 ? 2 : 1);
					_newCharString[_j++] = _newChar;
					if (_newCharHi > 0) {
						_newCharSize++;
						_newCharString[_j++] = _unicodeCompoundMark[_newCharHi - 1];
					}

				}
			}
		}//end for
	}

	if (pData->code == vRestore || pData->code == vRestoreAndStartNewSession) { //if is restore
		if (keyCodeToCharacter(_keycode) != 0) {
			_newCharSize++;
			_newCharString[_j++] = keyCodeToCharacter(_keycode | (isUpperCaseKey(_keycode, _flag) ? CAPS_MASK : 0));
		} else {
			_willSendControlKey = true;
		}
	}
	if (pData->code == vRestoreAndStartNewSession) {
		startNewSession();
	}

	OpenKeyHelper::setClipboardText((LPCTSTR)_newCharString.data(), _newCharSize + 1, CF_UNICODETEXT);

	//Send shift + insert
	SendCombineKey(KEY_LEFT_SHIFT, VK_INSERT, 0, KEYEVENTF_EXTENDEDKEY);
	
	//the case when hCode is vRestore or vRestoreAndStartNewSession,
	//the word is invalid and last key is control key such as TAB, LEFT ARROW, RIGHT ARROW,...
	if (_willSendControlKey) {
		SendKeyCode(_keycode);
	}
}

bool checkHotKey(int hotKeyData, bool checkKeyCode = true) {
	if ((hotKeyData & (~0x8000)) == EMPTY_HOTKEY)
		return false;
	if (HAS_CONTROL(hotKeyData) ^ GET_BOOL(_lastFlag & MASK_CONTROL))
		return false;
	if (HAS_OPTION(hotKeyData) ^ GET_BOOL(_lastFlag & MASK_ALT))
		return false;
	if (HAS_COMMAND(hotKeyData) ^ GET_BOOL(_lastFlag & MASK_WIN))
		return false;
	if (HAS_SHIFT(hotKeyData) ^ GET_BOOL(_lastFlag & MASK_SHIFT))
		return false;
	if (checkKeyCode) {
		if (GET_SWITCH_KEY(hotKeyData) != _keycode)
			return false;
	}
	return true;
}

void switchLanguage() {
	if (vLanguage == 0)
		vLanguage = 1;
	else
		vLanguage = 0;
	onLanguageChangedForExcludedApps(vLanguage);
	if (HAS_BEEP(vSwitchKeyStatus))
		MessageBeep(MB_OK);
	AppDelegate::getInstance()->onInputMethodChangedFromHotKey();
	if (vUseSmartSwitchKey) {
		setAppInputMethodStatus(OpenKeyHelper::getFrontMostAppExecuteName(), vLanguage | (vCodeTable << 1));
		saveSmartSwitchKeyData();
	}
	startNewSession();
}

static void SendPureCharacter(const Uint16& ch) {
	if (ch < 128)
		SendKeyCode(ch);
	else {
		prepareUnicodeEvent(keyEvent[0], ch, true);
		prepareUnicodeEvent(keyEvent[1], ch, false);
		SendInput(2, keyEvent, sizeof(INPUT));
		if (IS_DOUBLE_CODE(vCodeTable)) {
			InsertKeyLength(1);
		}
	}
}

static void handleMacro() {
	//fix autocomplete
	if (vFixRecommendBrowser) {
		SendEmptyCharacter();
		pData->backspaceCount++;
	}

	//send backspace
	if (pData->backspaceCount > 0) {
		for (int i = 0; i < pData->backspaceCount; i++) {
			SendBackspace();
		}
	}
	//send real data
	if (!vSendKeyStepByStep) {
		SendNewCharString(true);
	} else {
		for (int i = 0; i < pData->macroData.size(); i++) {
			if (pData->macroData[i] & PURE_CHARACTER_MASK) {
				SendPureCharacter(pData->macroData[i]);
			} else {
				SendKeyCode(pData->macroData[i]);
			}
		}
	}
	SendKeyCode(_keycode | (_flag & MASK_SHIFT ? CAPS_MASK : 0));
}

static bool SetModifierMask(const Uint16& vkCode) {
	// For caps lock case, toggling the flag isn't enough. We need to check the actual state, which should be done before each key press.
	// Example: the caps lock state can be changed without the key being pressed, or the key toggle is made with admin privilege, making the app not able to detect the change.
	if (GetKeyState(VK_CAPITAL) == 1) _flag |= MASK_CAPITAL;
	else _flag &= ~MASK_CAPITAL;

	if (vkCode == VK_LSHIFT || vkCode == VK_RSHIFT) _flag |= MASK_SHIFT;
	else if (vkCode == VK_LCONTROL || vkCode == VK_RCONTROL) _flag |= MASK_CONTROL;
	else if (vkCode == VK_LMENU || vkCode == VK_RMENU) _flag |= MASK_ALT;
	else if (vkCode == VK_LWIN || vkCode == VK_RWIN) _flag |= MASK_WIN;
	else if (vkCode == VK_NUMLOCK) _flag |= MASK_NUMLOCK;
	else if (vkCode == VK_SCROLL) _flag |= MASK_SCROLL;
	else { 
		_isFlagKey = false;
		return false; 
	}
	_isFlagKey = true;
	return true;
}

static bool UnsetModifierMask(const Uint16& vkCode) {
	if (vkCode == VK_LSHIFT || vkCode == VK_RSHIFT) _flag &= ~MASK_SHIFT;
	else if (vkCode == VK_LCONTROL || vkCode == VK_RCONTROL) _flag &= ~MASK_CONTROL;
	else if (vkCode == VK_LMENU || vkCode == VK_RMENU) _flag &= ~MASK_ALT;
	else if (vkCode == VK_LWIN || vkCode == VK_RWIN) _flag &= ~MASK_WIN;
	else if (vkCode == VK_NUMLOCK) _flag &= ~MASK_NUMLOCK;
	else if (vkCode == VK_SCROLL) _flag &= ~MASK_SCROLL;
	else { 
		_isFlagKey = false;
		return false; 
	}
	_isFlagKey = true;
	return true;
}

LRESULT CALLBACK keyboardHookProcess(int nCode, WPARAM wParam, LPARAM lParam) {
	keyboardData = (KBDLLHOOKSTRUCT *)lParam;
	//ignore my event
	if (keyboardData->dwExtraInfo != 0) {
		return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
	}
	
	//ignore if IME pad is open when typing Japanese/Chinese...
	HWND hWnd = GetForegroundWindow();
	HWND hIME = ImmGetDefaultIMEWnd(hWnd);
	LRESULT isImeON = SendMessage(hIME, WM_IME_CONTROL, IMC_GETOPENSTATUS, 0);
	if (isImeON) {
		return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
	}
	
	// Re-read the real modifier state first: key-up events can be missed when the
	// screen is locked, UAC is shown or an elevated window has focus.
	syncModifierState();

	//check modifier key
	if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) {
		//LOG(L"Key down: %d\n", keyboardData->vkCode);
		SetModifierMask((Uint16)keyboardData->vkCode);
	} else if (wParam == WM_KEYUP || wParam == WM_SYSKEYUP) {
		//LOG(L"Key up: %d\n", keyboardData->vkCode);
		UnsetModifierMask((Uint16)keyboardData->vkCode);
	}

	// Caps Lock only toggles a modifier: never send it to the engine (it is not a
	// character and does not move the caret, so the current word can continue) and
	// never treat it as a hotkey key.
	if (keyboardData->vkCode == VK_CAPITAL) {
		_keycode = 0;
		_isFlagKey = false;
		return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
	}

	if (!_isFlagKey && wParam != WM_KEYUP && wParam != WM_SYSKEYUP)
		_keycode = (Uint16)keyboardData->vkCode;

	// A modifier recorded in _lastFlag but no longer held (its key-up was lost)
	// must not be matched against hotkeys.
	if (!_isFlagKey)
		_lastFlag &= _flag | ~(MASK_SHIFT | MASK_CONTROL | MASK_ALT | MASK_WIN);
	
	//switch language shortcut; convert hotkey
	if ((wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) && !_isFlagKey && _keycode != 0) {
		if (GET_SWITCH_KEY(vSwitchKeyStatus) != _keycode && GET_SWITCH_KEY(convertToolHotKey) != _keycode) {
			_lastFlag = 0;
		} else {
			if (GET_SWITCH_KEY(vSwitchKeyStatus) == _keycode && checkHotKey(vSwitchKeyStatus, GET_SWITCH_KEY(vSwitchKeyStatus) != 0xFE)) {
				switchLanguage();
				_hasJustUsedHotKey = true;
				_keycode = 0;
				return -1;
			}
			if (GET_SWITCH_KEY(convertToolHotKey) == _keycode && checkHotKey(convertToolHotKey, GET_SWITCH_KEY(convertToolHotKey) != 0xFE)) {
				AppDelegate::getInstance()->onQuickConvert();
				_hasJustUsedHotKey = true;
				_keycode = 0;
				return -1;
			}
		}
		_hasJustUsedHotKey = _lastFlag != 0;
	} else if (_isFlagKey) {
		if (_lastFlag == 0 || _lastFlag < _flag)
			_lastFlag = _flag;
		else if (_lastFlag > _flag) {
			//check switch
			if (checkHotKey(vSwitchKeyStatus, GET_SWITCH_KEY(vSwitchKeyStatus) != 0xFE)) {
				switchLanguage();
				_hasJustUsedHotKey = true;
			}
			if (checkHotKey(convertToolHotKey, GET_SWITCH_KEY(convertToolHotKey) != 0xFE)) {
				AppDelegate::getInstance()->onQuickConvert();
				_hasJustUsedHotKey = true;
			}
			//check temporarily turn off spell checking
			if (vTempOffSpelling && !_hasJustUsedHotKey && _lastFlag & MASK_CONTROL) {
				vTempOffSpellChecking();
			}
			if (vTempOffOpenKey && !_hasJustUsedHotKey && _lastFlag & MASK_ALT) {
				vTempOffEngine();
			}
			_lastFlag = _flag;
			_hasJustUsedHotKey = false;
		}
		_keycode = 0;
		return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
	}

	// Function keys, media keys, numpad keys... are not text input: end the
	// current word instead of feeding their virtual key code to the engine.
	if (isNonTextKey(_keycode)) {
		if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN)
			startNewSession();
		return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
	}

	//if is in english mode
	if (vLanguage == 0) {
		if (vUseMacro && vUseMacroInEnglishMode && (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN)) {
			vEnglishMode(((wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) ? vKeyEventState::KeyDown : vKeyEventState::MouseDown),
				_keycode,
				isUpperCaseKey(_keycode, _flag),
				OTHER_CONTROL_KEY);

			if (pData->code == vReplaceMaro) { //handle macro in english mode
				handleMacro();
				return NULL;
			}
		}
		return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
	}

	//handle keyboard
	if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) {
		//send event signal to Engine
		vKeyHandleEvent(vKeyEvent::Keyboard,
						vKeyEventState::KeyDown,
						_keycode,
						engineCapsStatus(_keycode, _flag),
						OTHER_CONTROL_KEY);
		if (pData->code == vDoNothing) { //do nothing
			if (IS_DOUBLE_CODE(vCodeTable)) { //VNI
				if (pData->extCode == 1) { //break key
					_syncKey.clear();
				} else if (pData->extCode == 2) { //delete key
					if (_syncKey.size() > 0) {
						if (_syncKey.back() > 1 && IS_DOUBLE_CODE(vCodeTable)) {
							//send one more backspace
							SendInput(2, backspaceEvent, sizeof(INPUT));
						}
						_syncKey.pop_back();
					}
				} else if (pData->extCode == 3) { //normal key
					InsertKeyLength(1);
				}
			}
			return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
		} else if (pData->code == vWillProcess || pData->code == vRestore || pData->code == vRestoreAndStartNewSession) { //handle result signal
			//fix autocomplete
			if (vFixRecommendBrowser && pData->extCode != 4) {
				if (vFixChromiumBrowser && 
					std::find(_chromiumBrowser.begin(), _chromiumBrowser.end(), OpenKeyHelper::getLastAppExecuteName()) != _chromiumBrowser.end()) {
					SendCombineKey(KEY_LEFT_SHIFT, KEY_LEFT, 0, KEYEVENTF_EXTENDEDKEY);
					if (pData->backspaceCount == 1)
						pData->backspaceCount--;
				} else {
					SendEmptyCharacter();
					pData->backspaceCount++;
				}
			}
			
			//send backspace
			if (pData->backspaceCount > 0 && pData->backspaceCount < MAX_BUFF) {
				for (_i = 0; _i < pData->backspaceCount; _i++) {
					SendBackspace();
				}
			}

			//send new character
			if (!vSendKeyStepByStep) {
				SendNewCharString();
			} else {
				if (pData->newCharCount > 0 && pData->newCharCount <= MAX_BUFF) {
					for (int i = pData->newCharCount - 1; i >= 0; i--) {
						SendKeyCode(pData->charData[i]);
					}
				}
				if (pData->code == vRestore || pData->code == vRestoreAndStartNewSession) {
					SendKeyCode(_keycode | (isUpperCaseKey(_keycode, _flag) ? CAPS_MASK : 0));
				}
				if (pData->code == vRestoreAndStartNewSession) {
					startNewSession();
				}
			}
		} else if (pData->code == vReplaceMaro) { //MACRO
			handleMacro();
		}
		return -1; //consume event
	}
	return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
}

LRESULT CALLBACK mouseHookProcess(int nCode, WPARAM wParam, LPARAM lParam) {
	mouseData = (MSLLHOOKSTRUCT *)lParam;
	switch (wParam) {
	case WM_LBUTTONDOWN:
	
	case WM_RBUTTONDOWN:
	case WM_MBUTTONDOWN:
	case WM_XBUTTONDOWN:
	case WM_NCXBUTTONDOWN:
	case WM_LBUTTONUP:
	case WM_RBUTTONUP:
	case WM_MBUTTONUP:
	case WM_XBUTTONUP:
	case WM_NCXBUTTONUP:
		//send event signal to Engine
		vKeyHandleEvent(vKeyEvent::Mouse, vKeyEventState::MouseDown, 0);
		if (IS_DOUBLE_CODE(vCodeTable)) { //VNI
			_syncKey.clear();
		}
		break;
	}
	return CallNextHookEx(hMouseHook, nCode, wParam, lParam);
}

VOID CALLBACK winEventProcCallback(HWINEVENTHOOK hWinEventHook, DWORD dwEvent, HWND hwnd, LONG idObject, LONG idChild, DWORD dwEventThread, DWORD dwmsEventTime) {
	string& exe = OpenKeyHelper::getFrontMostAppExecuteName();

	if (!isOwnAppName(exe)) _lastForegroundExe = exe;

	// Special cases (per-application language / code table / input type / mechanism).
	// This replaces the old per-application smart-switch memory; everything is
	// configured through the "Trường hợp đặc biệt" window.
	applySpecialCaseRules(exe, false);
	vTempOffEngine(false);
	startNewSession();
	if (vSupportMetroApp && exe.compare("ApplicationFrameHost.exe") == 0) {//Metro App
		SendMessage(HWND_BROADCAST, WM_CHAR, VK_BACK, 0L);
		SendMessage(HWND_BROADCAST, WM_CHAR, VK_BACK, 0L);
	}
}
