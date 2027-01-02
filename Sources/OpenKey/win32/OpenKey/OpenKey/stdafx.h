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

// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//

#pragma once

#include "targetver.h"

#define WIN32_LEAN_AND_MEAN             // Exclude rarely-used stuff from Windows headers

// Windows Header Files
#include <windows.h>

// C RunTime Header Files
#include <stdlib.h>
#include <malloc.h>
#include <memory.h>
#include <tchar.h>
#include <string>
#include <vector>

#include <shellapi.h>
#include <Commctrl.h>
#include <psapi.h>

#include "resource.h"

#include "../../../engine/Engine.h"

#include "OpenKeyManager.h"
#include "OpenKeyHelper.h"
#include "SystemTrayHelper.h"

using namespace std;

extern wchar_t _logBuffer[1024];
#define LOG(...)  wsprintfW(_logBuffer, __VA_ARGS__); \
					OutputDebugString(_logBuffer);

#define APP_SET_DATA(KEY, VAL) KEY = VAL; OpenKeyHelper::setRegInt(_T(#KEY), KEY)
#define APP_GET_DATA(KEY, DEFAULT_VAL) KEY = OpenKeyHelper::getRegInt(_T(#KEY), DEFAULT_VAL)

#define APP_CLASS _T("OpenKeyVietnameseInputMethod")

extern void saveSmartSwitchKeyData();

extern int vLanguage;
extern int vInputType;
extern int vFreeMark;
extern int vCodeTable;
extern int vCheckSpelling;
extern int vUseModernOrthography;
extern int vQuickTelex;
extern int vSwitchKeyStatus;
extern int vRestoreIfWrongSpelling;
extern int vFixRecommendBrowser;
extern int vUseMacro;
extern int vUseMacroInEnglishMode;
extern int vAutoCapsMacro;
extern int vSendKeyStepByStep;
extern int vUseSmartSwitchKey;
extern int vUpperCaseFirstChar;
extern int vUseGrayIcon;
extern int vShowOnStartUp;
extern int vRunWithWindows;
extern int vSupportMetroApp;
extern int vCreateDesktopShortcut;
extern int vRunAsAdmin;
extern int vCheckNewVersion;
extern int vRememberCode;
extern int vOtherLanguage;
extern int vTempOffOpenKey;
extern int vFixChromiumBrowser;
extern int vDarkMode;
extern int vAutoExcludeOnEnglish;
extern int vSpecialCasesEnabled;
extern int vTrayIconEFillOn;
extern int vTrayIconEFillColor;
extern int vTrayIconEBorderOn;
extern int vTrayIconEBorderColor;
extern int vTrayIconVFillOn;
extern int vTrayIconVFillColor;
extern int vTrayIconVBorderOn;
extern int vTrayIconVBorderColor;
extern int vEnglishInterface;   // 1 = English UI, 0 = Vietnamese UI
extern const string& getLastForegroundExe();
extern void rememberCodeForLastApp(int code);
extern string getSpecialCasesSerialized();
extern void setSpecialCasesFromSerialized(const string& data);
// portable configuration file (ViKey.ini next to the executable)
extern void loadConfigFile();
extern void saveConfigFile();

// Special cases: per-application overrides (language, code table, input type,
// key sending mechanism), implemented in OpenKey.cpp. -1 means "use default".
struct SpecialCase {
	string exe;
	int lang;   // -1 default, 0 always English, 1 always Vietnamese
	int code;   // -1 default, else code table index
	int input;  // -1 default, else input type index
	int mech;   // -1 default, 0 clipboard, 1 send keys step by step
};
extern vector<SpecialCase>& getSpecialCases();
extern int findSpecialCase(const string& exeName);
extern bool upsertSpecialCase(const SpecialCase& sc);
extern bool removeSpecialCase(const string& exeName);
extern void saveSpecialCases();
extern bool isExcludedApp(const string& exeName);
extern bool addExcludedApp(const string& exeName);
extern bool removeExcludedApp(const string& exeName);
extern void onLanguageChangedForExcludedApps(const int& language);

#include "I18n.h"