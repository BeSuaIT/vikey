/*----------------------------------------------------------
ViKey - Bộ gõ Tiếng Việt nguồn mở (fork từ OpenKey)

Portable configuration file: ViKey.ini stored next to the executable.
- On start-up, if ViKey.ini exists it is loaded (overrides the registry), so
  the file can be copied together with the exe to another folder/machine.
- The current settings are written back to ViKey.ini on start-up and whenever
  the user changes them.
-----------------------------------------------------------*/
#include "stdafx.h"
#include "../../../engine/ConvertTool.h"
#include <fstream>
#include <string>
#include <vector>

static std::wstring configFilePath() {
	wchar_t path[MAX_PATH * 4] = { 0 };
	GetModuleFileNameW(NULL, path, MAX_PATH * 4 - 1);
	std::wstring p = path;
	size_t slash = p.find_last_of(L"\\/");
	if (slash != std::wstring::npos) p = p.substr(0, slash + 1);
	else p.clear();
	return p + L"ViKey.ini";
}

static std::string escapeValue(const std::string& v) {
	std::string out;
	out.reserve(v.size() + 8);
	for (size_t i = 0; i < v.size(); i++) {
		const char c = v[i];
		if (c == '\\') out += "\\\\";
		else if (c == '\n') out += "\\n";
		else if (c == '\r') out += "\\r";
		else out += c;
	}
	return out;
}

static std::string unescapeValue(const std::string& v) {
	std::string out;
	out.reserve(v.size());
	for (size_t i = 0; i < v.size(); i++) {
		const char c = v[i];
		if (c == '\\' && i + 1 < v.size()) {
			const char n = v[++i];
			if (n == 'n') out += '\n';
			else if (n == 'r') out += '\r';
			else if (n == '\\') out += '\\';
			else { out += '\\'; out += n; }
		} else {
			out += c;
		}
	}
	return out;
}

struct IntSetting {
	const char* key;
	int* value;
};

static std::vector<IntSetting> intSettings() {
	return {
		{ "vLanguage", &vLanguage },
		{ "vInputType", &vInputType },
		{ "vCodeTable", &vCodeTable },
		{ "vCheckSpelling", &vCheckSpelling },
		{ "vUseModernOrthography", &vUseModernOrthography },
		{ "vQuickTelex", &vQuickTelex },
		{ "vSwitchKeyStatus", &vSwitchKeyStatus },
		{ "vRestoreIfWrongSpelling", &vRestoreIfWrongSpelling },
		{ "vFixRecommendBrowser", &vFixRecommendBrowser },
		{ "vUseMacro", &vUseMacro },
		{ "vUseMacroInEnglishMode", &vUseMacroInEnglishMode },
		{ "vAutoCapsMacro", &vAutoCapsMacro },
		{ "vSendKeyStepByStep", &vSendKeyStepByStep },
		{ "vUseGrayIcon", &vUseGrayIcon },
		{ "vShowOnStartUp", &vShowOnStartUp },
		{ "vRunWithWindows", &vRunWithWindows },
		{ "vUpperCaseFirstChar", &vUpperCaseFirstChar },
		{ "vAllowConsonantZFWJ", &vAllowConsonantZFWJ },
		{ "vTempOffSpelling", &vTempOffSpelling },
		{ "vQuickStartConsonant", &vQuickStartConsonant },
		{ "vQuickEndConsonant", &vQuickEndConsonant },
		{ "vSupportMetroApp", &vSupportMetroApp },
		{ "vRunAsAdmin", &vRunAsAdmin },
		{ "vCreateDesktopShortcut", &vCreateDesktopShortcut },
		{ "vCheckNewVersion", &vCheckNewVersion },
		{ "vRememberCode", &vRememberCode },
		{ "vOtherLanguage", &vOtherLanguage },
		{ "vTempOffOpenKey", &vTempOffOpenKey },
		{ "vFixChromiumBrowser", &vFixChromiumBrowser },
		{ "vDarkMode", &vDarkMode },
		{ "vAutoExcludeOnEnglish", &vAutoExcludeOnEnglish },
		{ "vSpecialCasesEnabled", &vSpecialCasesEnabled },
		{ "vTrayIconEFillOn", &vTrayIconEFillOn },
		{ "vTrayIconEFillColor", &vTrayIconEFillColor },
		{ "vTrayIconEBorderOn", &vTrayIconEBorderOn },
		{ "vTrayIconEBorderColor", &vTrayIconEBorderColor },
		{ "vTrayIconVFillOn", &vTrayIconVFillOn },
		{ "vTrayIconVFillColor", &vTrayIconVFillColor },
		{ "vTrayIconVBorderOn", &vTrayIconVBorderOn },
		{ "vTrayIconVBorderColor", &vTrayIconVBorderColor },
		{ "vEnglishInterface", &vEnglishInterface },
		{ "convertToolHotKey", &convertToolHotKey },
	};
}

struct BoolSetting {
	const char* key;
	bool* value;
};

static std::vector<BoolSetting> boolSettings() {
	return {
		{ "convertToolDontAlertWhenCompleted", &convertToolDontAlertWhenCompleted },
		{ "convertToolToAllCaps", &convertToolToAllCaps },
		{ "convertToolToAllNonCaps", &convertToolToAllNonCaps },
		{ "convertToolToCapsFirstLetter", &convertToolToCapsFirstLetter },
		{ "convertToolToCapsEachWord", &convertToolToCapsEachWord },
		{ "convertToolRemoveMark", &convertToolRemoveMark },
	};
}

struct ByteSetting {
	const char* key;
	Uint8* value;
};

static std::vector<ByteSetting> byteSettings() {
	return {
		{ "convertToolFromCode", &convertToolFromCode },
		{ "convertToolToCode", &convertToolToCode },
	};
}

void saveConfigFile() {
	std::ofstream f(configFilePath().c_str(), std::ios::binary | std::ios::trunc);
	if (!f) return; // folder not writable: silently ignore
	f << "\xEF\xBB\xBF";
	f << "# ViKey configuration file (ViKey.ini).\r\n";
	f << "# This file is read on start-up and kept next to the executable so it can be copied or moved.\r\n";
	for (const auto& s : intSettings()) {
		f << s.key << "=" << (*s.value) << "\r\n";
	}
	for (const auto& s : boolSettings()) {
		f << s.key << "=" << (*s.value ? 1 : 0) << "\r\n";
	}
	for (const auto& s : byteSettings()) {
		f << s.key << "=" << (int)(*s.value) << "\r\n";
	}
	f << "specialCases=" << escapeValue(getSpecialCasesSerialized()) << "\r\n";

	// macro table (binary data in the registry) as hex
	DWORD macroSize = 0;
	BYTE* macroData = OpenKeyHelper::getRegBinary(_T("macroData"), macroSize);
	f << "macroData=";
	if (macroData && macroSize > 0) {
		static const char* hex = "0123456789ABCDEF";
		for (DWORD i = 0; i < macroSize; i++) {
			f << hex[(macroData[i] >> 4) & 0x0F] << hex[macroData[i] & 0x0F];
		}
	}
	f << "\r\n";
	f.flush();
}

static int hexNibble(char c) {
	if (c >= '0' && c <= '9') return c - '0';
	if (c >= 'a' && c <= 'f') return c - 'a' + 10;
	if (c >= 'A' && c <= 'F') return c - 'A' + 10;
	return -1;
}

void loadConfigFile() {
	std::ifstream f(configFilePath().c_str(), std::ios::binary);
	if (!f) return;
	std::string line;
	bool first = true;
	while (std::getline(f, line)) {
		if (first) {
			first = false;
			if (line.size() >= 3 && (unsigned char)line[0] == 0xEF && (unsigned char)line[1] == 0xBB && (unsigned char)line[2] == 0xBF) {
				line.erase(0, 3);
			}
		}
		if (!line.empty() && line.back() == '\r') line.pop_back();
		if (line.empty() || line[0] == '#' || line[0] == ';') continue;
		const size_t eq = line.find('=');
		if (eq == std::string::npos) continue;
		std::string key = line.substr(0, eq);
		std::string val = line.substr(eq + 1);
		while (!key.empty() && (key.back() == ' ' || key.back() == '\t')) key.pop_back();
		while (!val.empty() && (val.front() == ' ' || val.front() == '\t')) val.erase(val.begin());

		bool applied = false;
		for (const auto& s : intSettings()) {
			if (key == s.key) {
				*(s.value) = atoi(val.c_str());
				applied = true;
				break;
			}
		}
		if (applied) continue;
		for (const auto& s : boolSettings()) {
			if (key == s.key) {
				*(s.value) = atoi(val.c_str()) != 0;
				applied = true;
				break;
			}
		}
		if (applied) continue;
		for (const auto& s : byteSettings()) {
			if (key == s.key) {
				int v = atoi(val.c_str());
				if (v < 0) v = 0;
				if (v > 255) v = 255;
				*(s.value) = (Uint8)v;
				applied = true;
				break;
			}
		}
		if (applied) continue;

		if (key == "specialCases") {
			setSpecialCasesFromSerialized(unescapeValue(val));
		} else if (key == "macroData") {
			std::vector<BYTE> bytes;
			if (val.size() >= 2 && (val.size() % 2) == 0) {
				for (size_t i = 0; i + 1 < val.size(); i += 2) {
					const int hi = hexNibble(val[i]);
					const int lo = hexNibble(val[i + 1]);
					if (hi < 0 || lo < 0) { bytes.clear(); break; }
					bytes.push_back((BYTE)((hi << 4) | lo));
				}
			}
			const BYTE empty = 0;
			OpenKeyHelper::setRegBinary(_T("macroData"), bytes.empty() ? &empty : bytes.data(), (int)bytes.size());
		}
	}
}
