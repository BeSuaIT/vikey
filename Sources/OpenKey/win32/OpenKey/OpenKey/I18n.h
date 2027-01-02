/*----------------------------------------------------------
ViKey - Bộ gõ Tiếng Việt nguồn mở (fork từ OpenKey)

English Interface: when vEnglishInterface is enabled, tr() maps the built-in
Vietnamese UI strings to English. Vietnamese remains the source language used
as the lookup key, so switching back only needs the reverse lookup.
-----------------------------------------------------------*/
#pragma once
#include "stdafx.h"
#include <string>

// Translate a Vietnamese UI string according to the current interface language.
const wchar_t* tr(const wchar_t* vi);
std::wstring tr(const std::wstring& vi);

// Translate a control text in either direction (used when the user toggles the
// interface language while a dialog is open).
const wchar_t* localizeText(const wchar_t* text);

// Localize the caption and the texts of all Button/Static descendants of a
// dialog, then refresh every tooltip created with BaseDialog::createToolTip.
void localizeDialog(HWND hDlg);
