/*----------------------------------------------------------
ViKey - Bộ gõ Tiếng Việt nguồn mở (fork từ OpenKey)

Copyright (C) 2019 Mai Vu Tuyen
Github: https://github.com/tuyenvm/OpenKey
ViKey fork: https://github.com/BeSuaIT/vikey

This file is belong to the ViKey project, Win32 version
which is released under GPL license.
You can fork, modify, improve this program. If you
redistribute your new version, it MUST be open source.
-----------------------------------------------------------*/
#include "MainControlDialog.h"
#include "AppDelegate.h"
#include "UITheme.h"
#include "UIStyle.h"
#include <Shlobj.h>
#include <Uxtheme.h>
#include <commdlg.h>
#include <windowsx.h>

#pragma comment(lib, "UxTheme.lib")
#pragma comment(lib, "comdlg32.lib")

static const TCHAR* VIKEY_URL = _T("https://github.com/BeSuaIT/vikey");
static const TCHAR* VIKEY_HELP_URL = _T("https://github.com/BeSuaIT/vikey/blob/main/README.md");

static Uint16 _lastKeyCode;

// ---------------------------------------------------------------------------
// Layout constants (logical 96-dpi pixels)
// ---------------------------------------------------------------------------
namespace Layout {
    const int CLIENT_W = 640;
    const int CLIENT_H = 560;
    const int PAGE_W = 576;
    const int PAGE_H = 264;
    const int COL1_X = 8;
    const int COL1_W = 272;
    const int COL2_X = 288;
    const int COL2_W = 280;
    const int ROW_H = 22;
    // hotkey page
    const int HK_ROW_A = 18;
    const int HK_ROW_B = 108;
    const int HK_ROW_C = 200;
    const int HK_FIELD_X = 320;
    const int HK_FIELD_W = 84;
    const int HK_FIELD_H = 28;
    const int HK_PLUS_X = 300;
    const int HK_PLUS_W = 18;
}

static inline int S(int v) { return UIStyle::scale(v); }

static bool pointInRect(const RECT& rc, int x, int y) {
    return x >= rc.left && x < rc.right && y >= rc.top && y < rc.bottom;
}

MainControlDialog::MainControlDialog(const HINSTANCE& hInstance, const int& resourceId)
    : BaseDialog(hInstance, resourceId) {
}

MainControlDialog::~MainControlDialog() {
}

HWND MainControlDialog::pageHwnd(int index) const {
    switch (index) {
    case 0: return hTabPage1;
    case 1: return hTabPage2;
    case 2: return hTabPage3;
    case 3: return hTabPage4;
    }
    return NULL;
}

int MainControlDialog::pageIndexFor(HWND page) const {
    if (!page) return -1;
    if (page == hTabPage1) return 0;
    if (page == hTabPage2) return 1;
    if (page == hTabPage3) return 2;
    if (page == hTabPage4) return 3;
    return -1;
}

void MainControlDialog::initDialog() {
    UIStyle::init();
    HINSTANCE hIns = GetModuleHandleW(NULL);
    //dialog icon
    SET_DIALOG_ICON(IDI_APP_ICON);

    //set title version
    TCHAR title[256];
    TCHAR titleBuffer[256];
    LoadString(hIns, IDS_MAIN_DIALOG_TITLE, title, 256);
    wsprintfW(titleBuffer, title, OpenKeyHelper::getVersionString().c_str());
    SetWindowText(hDlg, titleBuffer);

    //input type
    comboBoxInputType = GetDlgItem(hDlg, IDC_COMBO_INPUT_TYPE);
    vector<LPCTSTR>& inputType = OpenKeyManager::getInputType();
    for (int i = 0; i < inputType.size(); i++) {
        SendMessage(comboBoxInputType, CB_ADDSTRING, i, reinterpret_cast<LPARAM>(inputType[i]));
    }
    createToolTip(comboBoxInputType, IDS_STRING_INPUT);

    //code table
    comboBoxTableCode = GetDlgItem(hDlg, IDC_COMBO_TABLE_CODE);
    vector<LPCTSTR>& tableCode = OpenKeyManager::getTableCode();
    for (int i = 0; i < tableCode.size(); i++) {
        SendMessage(comboBoxTableCode, CB_ADDSTRING, i, reinterpret_cast<LPARAM>(tableCode[i]));
    }
    createToolTip(comboBoxTableCode, IDS_STRING_CODE);

    //---- header card: mode and hotkey summary ----
    checkVietnamese = GetDlgItem(hDlg, IDC_RADIO_METHOD_VIETNAMESE);
    createToolTip(checkVietnamese, IDS_STRING_VIET);

    checkEnglish = GetDlgItem(hDlg, IDC_RADIO_METHOD_ENGLISH);
    createToolTip(checkEnglish, IDS_STRING_ENG);

    staticHotkeySummary = GetDlgItem(hDlg, IDC_STATIC_HOTKEY_SUMMARY);

    //create tab pages
    hTabPage1 = CreateDialogParam(hIns, MAKEINTRESOURCE(IDD_DIALOG_TAB_GENERAL), hDlg, tabPageEventProc, (LPARAM)this);
    hTabPage2 = CreateDialogParam(hIns, MAKEINTRESOURCE(IDD_DIALOG_TAB_HOTKEY), hDlg, tabPageEventProc, (LPARAM)this);
    hTabPage3 = CreateDialogParam(hIns, MAKEINTRESOURCE(IDD_DIALOG_TAB_SYSTEM), hDlg, tabPageEventProc, (LPARAM)this);
    hTabPage4 = CreateDialogParam(hIns, MAKEINTRESOURCE(IDD_DIALOG_TAB_EXCLUDE), hDlg, tabPageEventProc, (LPARAM)this);

    /*------------ tab "Cơ bản" -------------*/
    checkSpelling = GetDlgItem(hTabPage1, IDC_CHECK_SPELLING);
    createToolTip(checkSpelling, IDS_STRING_SPELLING_CHECK);

    checkRestoreIfWrongSpelling = GetDlgItem(hTabPage1, IDC_CHECK_RESTORE_IF_WRONG_SPELLING);
    createToolTip(checkRestoreIfWrongSpelling, IDS_STRING_RESTORE_IF_WRONG_SPELLING);

    checkTempOffSpelling = GetDlgItem(hTabPage1, IDC_CHECK_TEMP_OFF_SPELLING);
    createToolTip(checkTempOffSpelling, IDS_STRING_TEMP_OFF_SPELLING);

    checkModernOrthorgraphy = GetDlgItem(hTabPage1, IDC_CHECK_MODERN_ORTHORGRAPHY);
    createToolTip(checkModernOrthorgraphy, IDS_STRING_MORDEN_ORTHORGRAPHY);

    checkAllowZWJF = GetDlgItem(hTabPage1, IDC_CHECK_ALLOW_ZJWF);
    createToolTip(checkAllowZWJF, IDS_STRING_ALLOW_ZWFJ);

    checkCapsFirstChar = GetDlgItem(hTabPage1, IDC_CHECK_CAPS_FIRST_CHAR);
    createToolTip(checkCapsFirstChar, IDS_STRING_CAPS_FIRST_CHAR);

    checkTempOffOpenKey = GetDlgItem(hTabPage1, IDC_CHECK_TEMP_OFF_OPEN_KEY);
    createToolTip(checkTempOffOpenKey, IDS_STRING_TEMP_OFF_OPENKEY);

    checkFixRecommendBrowser = GetDlgItem(hTabPage1, IDC_CHECK_FIX_RECOMMEND_BROWSER);
    createToolTip(checkFixRecommendBrowser, IDS_STRING_FIX_BROWSER);

    checkAllowOtherLanguages = GetDlgItem(hTabPage1, IDC_CHECK_OTHER_LANGUAGES);
    createToolTip(checkAllowOtherLanguages, IDS_STRING_OTHER_LANGUAGES);

    checkSmartSwitchKey = GetDlgItem(hTabPage1, IDC_CHECK_SMART_SWITCH_KEY);
    createToolTip(checkSmartSwitchKey, IDS_STRING_SMART_SWITCH_KEY);

    checkRememberTableCode = GetDlgItem(hTabPage1, IDC_CHECK_SMART_SWITCH_CODE);
    createToolTip(checkRememberTableCode, IDS_STRING_REMEMBER_TABLE_CODE);

    checkQuickTelex = GetDlgItem(hTabPage1, IDC_CHECK_QUICK_TELEX);
    createToolTip(checkQuickTelex, IDS_STRING_QUICK_TELEX);

    checkQuickStartConsonant = GetDlgItem(hTabPage1, IDC_CHECK_QUICK_START_CONSONANT);
    createToolTip(checkQuickStartConsonant, IDS_STRING_START_CONSONANT);

    checkQuickEndConsonant = GetDlgItem(hTabPage1, IDC_CHECK_QUICK_END_CONSONANT);
    createToolTip(checkQuickEndConsonant, IDS_STRING_END_CONSONANT);

    checkUseMacro = GetDlgItem(hTabPage1, IDC_CHECK_USE_MACRO);
    createToolTip(checkUseMacro, IDS_STRING_MACRO);

    checkUseMacroInEnglish = GetDlgItem(hTabPage1, IDC_CHECK_USE_MACRO_IN_ENGLISH);
    createToolTip(checkUseMacroInEnglish, IDS_STRING_MACRO_IN_ENG);

    checkMacroAutoCaps = GetDlgItem(hTabPage1, IDC_CHECK_AUTO_CAPS);
    createToolTip(checkMacroAutoCaps, IDS_STRING_MACRO_AUTO_CAP);

    if (HWND hMacroTableBtn = GetDlgItem(hTabPage1, IDC_BUTTON_MACRO_TABLE)) {
        createToolTip(hMacroTableBtn, IDS_STRING_MACRO);
    }

    /*------------ tab "Phím tắt" -------------*/
    checkCtrl = GetDlgItem(hTabPage2, IDC_CHECK_SWITCH_KEY_CTRL);
    createToolTip(checkCtrl, IDS_STRING_CTRL);

    checkAlt = GetDlgItem(hTabPage2, IDC_CHECK_SWITCH_KEY_ALT);
    createToolTip(checkAlt, IDS_STRING_ALT);

    checkWin = GetDlgItem(hTabPage2, IDC_CHECK_SWITCH_KEY_WIN);
    createToolTip(checkWin, IDS_STRING_WIN);

    checkShift = GetDlgItem(hTabPage2, IDC_CHECK_SWITCH_KEY_SHIFT);
    createToolTip(checkShift, IDS_STRING_SHIFT);

    textSwitchKey = GetDlgItem(hTabPage2, IDC_SWITCH_KEY_KEY);
    createToolTip(textSwitchKey, IDS_STRING_SWITCH_KEY);

    checkBeep = GetDlgItem(hTabPage2, IDC_CHECK_SWITCH_KEY_BEEP);
    createToolTip(checkBeep, IDS_STRING_BEEP);

    checkConvertCtrl = GetDlgItem(hTabPage2, IDC_CHECK_CONVERT_KEY_CTRL);
    checkConvertAlt = GetDlgItem(hTabPage2, IDC_CHECK_CONVERT_KEY_ALT);
    checkConvertWin = GetDlgItem(hTabPage2, IDC_CHECK_CONVERT_KEY_WIN);
    checkConvertShift = GetDlgItem(hTabPage2, IDC_CHECK_CONVERT_KEY_SHIFT);
    textConvertKey = GetDlgItem(hTabPage2, IDC_CONVERT_KEY_KEY);

    /*------------ tab "Hệ thống" -------------*/
    checkRunWithWindows = GetDlgItem(hTabPage3, IDC_CHECK_RUN_WITH_WINDOWS);
    createToolTip(checkRunWithWindows, IDS_STRING_RUN_ON_STARTUP);

    checkRunAsAdmin = GetDlgItem(hTabPage3, IDC_CHECK_RUN_AS_ADMIN);
    createToolTip(checkRunAsAdmin, IDS_STRING_RUN_AS_ADMIN);

    checkShowOnStartup = GetDlgItem(hTabPage3, IDC_CHECK_SHOW_ON_STARTUP);
    createToolTip(checkShowOnStartup, IDS_STRING_SHOW_ON_STARTUP);

    checkCreateDesktopShortcut = GetDlgItem(hTabPage3, IDC_CHECK_CHECK_CREATE_SHORTCUT);
    createToolTip(checkCreateDesktopShortcut, IDS_STRING_CREATE_DESKTOP);

    checkModernIcon = GetDlgItem(hTabPage3, IDC_CHECK_MODERN_ICON);
    createToolTip(checkModernIcon, IDS_STRING_MODERN_ICON);

    checkFixChromium = GetDlgItem(hTabPage3, IDC_CHECK_FIX_CHROMIUM);
    createToolTip(checkFixChromium, IDS_STRING_FIX_CHROMIUM);

    checkSupportMetroApp = GetDlgItem(hTabPage3, IDC_CHECK_SUPPORT_METRO_APP);
    createToolTip(checkSupportMetroApp, IDS_STRING_SUPPORT_METRO);

    checkUseClipboard = GetDlgItem(hTabPage3, IDC_CHECK_USE_CLIPBOARD);
    createToolTip(checkUseClipboard, IDS_STRING_USE_CLIPBOARD);

    checkCheckNewVersion = GetDlgItem(hTabPage3, IDC_CHECK_CHECK_UPDATE);
    createToolTip(checkCheckNewVersion, IDS_STRING_CHECK_UPDATE);

    hUpdateButton = GetDlgItem(hTabPage3, IDC_BUTTON_CHECK_UPDATE);

    checkDarkMode = GetDlgItem(hTabPage3, IDC_CHECK_DARK_MODE);

    /*------------ tab "Loại trừ" -------------*/
    listExcludedApps = GetDlgItem(hTabPage4, IDC_LIST_EXCLUDED_APPS);
    checkAutoExclude = GetDlgItem(hTabPage4, IDC_CHECK_AUTO_EXCLUDE);

    layoutAll();
    fillData();
    applyTheme();
}

// ---------------------------------------------------------------------------
// Layout
// ---------------------------------------------------------------------------
void MainControlDialog::moveCtrl(HWND ctrl, int x, int y, int w, int h) {
    if (!ctrl) return;
    SetWindowPos(ctrl, NULL, S(x), S(y), S(w), S(h), SWP_NOZORDER | SWP_NOACTIVATE);
}

HWND MainControlDialog::findStatic(HWND parent, const LPCWSTR textPrefix) {
    if (!parent || !textPrefix) return NULL;
    for (HWND c = GetWindow(parent, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) {
        wchar_t cls[32] = { 0 };
        GetClassNameW(c, cls, 32);
        if (_wcsicmp(cls, L"Static") != 0) continue;
        wchar_t txt[256] = { 0 };
        GetWindowTextW(c, txt, 255);
        if (wcsncmp(txt, textPrefix, wcslen(textPrefix)) == 0) return c;
    }
    return NULL;
}

void MainControlDialog::placeField(int pageIndex, HWND ctrl, int x, int y, int w, int h) {
    if (!ctrl) return;
    LONG_PTR st = GetWindowLongPtr(ctrl, GWL_STYLE);
    st &= ~(LONG_PTR)WS_BORDER;
    SetWindowLongPtr(ctrl, GWL_STYLE, st);
    LONG_PTR ex = GetWindowLongPtr(ctrl, GWL_EXSTYLE);
    ex &= ~(LONG_PTR)WS_EX_CLIENTEDGE;
    SetWindowLongPtr(ctrl, GWL_EXSTYLE, ex);
    RECT rc = { S(x), S(y), S(x + w), S(y + h) };
    pageDecor[pageIndex].fields.push_back(FieldBox{ rc, ctrl });
    // The child control is inset far enough (>= ~0.3 * radius) that the rounded
    // field frame, which is painted by the page dialog, stays completely outside
    // the child's square window rectangle. The child background has the same
    // colour as the frame fill, so its square corners blend into the rounded field.
    const int inset = S(4);
    const int wx = rc.left + inset;
    const int wy = rc.top + inset;
    const int ww = (rc.right - rc.left) - inset * 2;
    const int wh = (rc.bottom - rc.top) - inset * 2;
    SetWindowPos(ctrl, NULL, wx, wy, ww, wh, SWP_NOZORDER | SWP_NOACTIVATE);
}

void MainControlDialog::setFocusedField(HWND ctrl) {
    if (focusedField == ctrl) return;
    HWND old = focusedField;
    focusedField = ctrl;
    for (int i = 0; i < 4; i++) {
        for (const FieldBox& fb : pageDecor[i].fields) {
            if (fb.ctrl == old || fb.ctrl == focusedField) {
                InvalidateRect(pageHwnd(i), &fb.rc, FALSE);
            }
        }
    }
}

void MainControlDialog::layoutAll() {
    // ---- window size (centered on the primary monitor work area) ----
    RECT wr = { 0, 0, S(Layout::CLIENT_W), S(Layout::CLIENT_H) };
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

    // ---- painted regions ----
    rcHeaderCard = { S(20), S(14), S(620), S(158) };
    rcTabsTrack = { S(20), S(168), S(620), S(202) };
    rcContentCard = { S(20), S(212), S(620), S(500) };
    {
        const int left = rcTabsTrack.left + S(3);
        const int top = rcTabsTrack.top + S(3);
        const int gap = S(2);
        const int innerW = (rcTabsTrack.right - S(3)) - left;
        const int tabW = (innerW - gap * 3) / 4;
        const int tabH = (rcTabsTrack.bottom - S(3)) - top;
        for (int i = 0; i < 4; i++) {
            const int l = left + i * (tabW + gap);
            tabRects[i] = { l, top, l + tabW, top + tabH };
        }
    }
    RECT rcPage = { S(32), S(224), S(608), S(488) };
    const int pageW = rcPage.right - rcPage.left;
    const int pageH = rcPage.bottom - rcPage.top;
    for (int i = 0; i < 4; i++) {
        SetWindowPos(pageHwnd(i), 0, rcPage.left, rcPage.top, pageW, pageH, SWP_NOZORDER | SWP_NOACTIVATE | SWP_HIDEWINDOW);
    }

    // ---- fonts, visual styles and custom skinning ----
    for (HWND c = GetWindow(hDlg, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) {
        if (pageIndexFor(c) >= 0) continue;
        wchar_t cls[32] = { 0 };
        GetClassNameW(c, cls, 32);
        const int id = GetDlgCtrlID(c);
        if (_wcsicmp(cls, L"Button") == 0) {
            const bool onCard = (id == IDBUTTON_OK || id == IDBUTTON_EXIT ||
                id == IDC_RADIO_METHOD_VIETNAMESE || id == IDC_RADIO_METHOD_ENGLISH);
            UIStyle::skin(c, onCard);
        } else {
            SendMessageW(c, WM_SETFONT, (WPARAM)UIStyle::fontRegular(), FALSE);
            if (_wcsicmp(cls, L"Static") == 0) {
                LONG_PTR st = GetWindowLongPtr(c, GWL_STYLE);
                SetWindowLongPtr(c, GWL_STYLE, st | SS_CENTERIMAGE);
            }
        }
    }
    if (staticHotkeySummary) {
        SendMessageW(staticHotkeySummary, WM_SETFONT, (WPARAM)UIStyle::fontSemibold(), FALSE);
    }
    for (int i = 0; i < 4; i++) {
        HWND page = pageHwnd(i);
        for (HWND c = GetWindow(page, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) {
            wchar_t cls[32] = { 0 };
            GetClassNameW(c, cls, 32);
            if (_wcsicmp(cls, L"Button") == 0) {
                UIStyle::skin(c, true);
            } else {
                SendMessageW(c, WM_SETFONT, (WPARAM)UIStyle::fontRegular(), FALSE);
                if (_wcsicmp(cls, L"Static") == 0) {
                    LONG_PTR st = GetWindowLongPtr(c, GWL_STYLE);
                    SetWindowLongPtr(c, GWL_STYLE, st | SS_CENTERIMAGE);
                }
            }
        }
    }

    // ---- header card controls ----
    auto placeCombo = [&](HWND combo, int yLogical) -> int {
        if (!combo) return S(30);
        SetWindowPos(combo, NULL, S(120), S(yLogical), S(234), S(30), SWP_NOZORDER | SWP_NOACTIVATE);
        return S(30);
    };
    const int ch1 = placeCombo(comboBoxTableCode, 28);
    const int ch2 = placeCombo(comboBoxInputType, 64);

    auto placeLabel = [&](HWND lbl, int x, int top, int comboH, int w) {
        if (!lbl) return;
        SetWindowPos(lbl, NULL, S(x), top + (comboH - S(18)) / 2, S(w), S(18), SWP_NOZORDER | SWP_NOACTIVATE);
    };
    placeLabel(findStatic(hDlg, L"Bảng mã:"), 36, S(28), ch1, 82);
    placeLabel(findStatic(hDlg, L"Kiểu gõ:"), 36, S(64), ch2, 82);
    placeLabel(findStatic(hDlg, L"Chế độ gõ:"), 36, S(98), S(28), 82);
    placeLabel(findStatic(hDlg, L"Phím chuyển:"), 36, S(130), S(20), 82);

    if (staticHotkeySummary) {
        SetWindowPos(staticHotkeySummary, NULL, S(120), S(130), S(368), S(20), SWP_NOZORDER | SWP_NOACTIVATE);
    }
    moveCtrl(checkVietnamese, 120, 98, 112, 28);
    moveCtrl(checkEnglish, 238, 98, 100, 28);

    moveCtrl(GetDlgItem(hDlg, IDBUTTON_OK), 504, 28, 100, 34);
    moveCtrl(GetDlgItem(hDlg, IDBUTTON_EXIT), 504, 72, 100, 34);

    // ---- footer ----
    moveCtrl(GetDlgItem(hDlg, ID_BTN_DEFAULT), 20, 512, 96, 34);
    moveCtrl(GetDlgItem(hDlg, IDC_BUTTON_ABOUT), 124, 512, 100, 34);
    moveCtrl(GetDlgItem(hDlg, IDC_BUTTON_HELP), 232, 512, 100, 34);
    {
        HDC hdc = GetDC(hDlg);
        SIZE sz = UIStyle::measureText(hdc, L"github.com/BeSuaIT/vikey", UIStyle::fontRegular());
        ReleaseDC(hDlg, hdc);
        linkRect = { S(620) - sz.cx - S(30), S(508), S(620), S(548) };
    }

    layoutGeneralPage();
    layoutHotkeyPage();
    layoutSystemPage();
    layoutExcludePage();
    selectTab(currentTab);
}

void MainControlDialog::layoutGeneralPage() {
    pageDecor[0].dividers.clear();
    pageDecor[0].fields.clear();

    const int c1 = Layout::COL1_X, c2 = Layout::COL2_X;
    const int w1 = Layout::COL1_W, w2 = Layout::COL2_W;
    const int rows1[6] = { 2, 30, 58, 86, 114, 142 };
    // left column, first section
    moveCtrl(checkSpelling,             c1, rows1[0], w1, Layout::ROW_H);
    moveCtrl(checkRestoreIfWrongSpelling, c1, rows1[1], w1, Layout::ROW_H);
    moveCtrl(checkTempOffSpelling,      c1, rows1[2], w1, Layout::ROW_H);
    moveCtrl(checkModernOrthorgraphy,   c1, rows1[3], w1, Layout::ROW_H);
    moveCtrl(checkAllowZWJF,            c1, rows1[4], w1, Layout::ROW_H);
    moveCtrl(checkCapsFirstChar,        c1, rows1[5], w1, Layout::ROW_H);
    // right column, first section
    moveCtrl(checkTempOffOpenKey,       c2, rows1[0], w2, Layout::ROW_H);
    moveCtrl(checkFixRecommendBrowser,  c2, rows1[1], w2, Layout::ROW_H);
    moveCtrl(checkAllowOtherLanguages,  c2, rows1[2], w2, Layout::ROW_H);
    moveCtrl(checkSmartSwitchKey,       c2, rows1[3], w2, Layout::ROW_H);
    moveCtrl(checkRememberTableCode,    c2, rows1[4], w2, Layout::ROW_H);
    moveCtrl(checkQuickTelex,           c2, rows1[5], w2, Layout::ROW_H);

    pageDecor[0].dividers.push_back(RECT{ S(8), S(170), S(Layout::PAGE_W - 8), S(171) });

    const int rows2[3] = { 176, 204, 232 };
    moveCtrl(checkUseMacro,              c1, rows2[0], w1, Layout::ROW_H);
    moveCtrl(checkUseMacroInEnglish,     c1, rows2[1], w1, Layout::ROW_H);
    moveCtrl(checkMacroAutoCaps,         c1, rows2[2], w1, Layout::ROW_H);
    moveCtrl(checkQuickStartConsonant,   c2, rows2[0], w2, Layout::ROW_H);
    moveCtrl(checkQuickEndConsonant,     c2, rows2[1], w2, Layout::ROW_H);
    moveCtrl(GetDlgItem(hTabPage1, IDC_BUTTON_MACRO_TABLE), c2, 226, 132, 30);
}

void MainControlDialog::layoutHotkeyPage() {
    pageDecor[1].dividers.clear();
    pageDecor[1].fields.clear();

    const int fh = Layout::HK_FIELD_H;
    auto hotkeyRow = [&](int y, HWND cCtrl, HWND cShift, HWND cAlt, HWND cWin, HWND edit, HWND extra) {
        moveCtrl(cCtrl,  8,   y, 64, fh);
        moveCtrl(cShift, 80,  y, 68, fh);
        moveCtrl(cAlt,   156, y, 64, fh);
        moveCtrl(cWin,   228, y, 68, fh);
        placeField(1, edit, Layout::HK_FIELD_X, y, Layout::HK_FIELD_W, fh);
        moveCtrl(extra,  416, y, 110, fh);
        if (edit) {
            SendMessageW(edit, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(S(4), S(4)));
        }
    };
    hotkeyRow(Layout::HK_ROW_A, checkCtrl, checkShift, checkAlt, checkWin, textSwitchKey, checkBeep);
    hotkeyRow(Layout::HK_ROW_B, checkConvertCtrl, checkConvertShift, checkConvertAlt, checkConvertWin, textConvertKey, NULL);

    // the "+" glyphs are painted by drawPage() instead of using native static labels
    for (HWND c = GetWindow(hTabPage2, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) {
        wchar_t cls[32] = { 0 };
        GetClassNameW(c, cls, 32);
        if (_wcsicmp(cls, L"Static") != 0) continue;
        wchar_t txt[8] = { 0 };
        GetWindowTextW(c, txt, 7);
        if (wcscmp(txt, L"+") == 0) ShowWindow(c, SW_HIDE);
    }

    HWND hintA = findStatic(hTabPage2, L"Bấm vào ô phím");
    HWND hintB = findStatic(hTabPage2, L"Tổ hợp phím");
    HWND hintC = findStatic(hTabPage2, L"Mở nhanh");
    moveCtrl(hintA, 8, 52, 560, 20);
    moveCtrl(hintB, 8, 142, 560, 20);
    moveCtrl(hintC, 288, Layout::HK_ROW_C, 280, 30);

    pageDecor[1].dividers.push_back(RECT{ S(8), S(92), S(Layout::PAGE_W - 8), S(93) });
    pageDecor[1].dividers.push_back(RECT{ S(8), S(182), S(Layout::PAGE_W - 8), S(183) });

    moveCtrl(GetDlgItem(hTabPage2, IDC_BUTTON_MACRO_TABLE), 8, Layout::HK_ROW_C, 112, 30);
    moveCtrl(GetDlgItem(hTabPage2, IDC_BUTTON_CONVERT_TOOL), 128, Layout::HK_ROW_C, 148, 30);
}

void MainControlDialog::layoutSystemPage() {
    pageDecor[2].dividers.clear();
    pageDecor[2].fields.clear();

    const int c1 = Layout::COL1_X, c2 = Layout::COL2_X;
    const int w1 = Layout::COL1_W, w2 = Layout::COL2_W;
    const int rows[5] = { 2, 30, 58, 86, 114 };
    moveCtrl(checkRunWithWindows,        c1, rows[0], w1, Layout::ROW_H);
    moveCtrl(checkRunAsAdmin,            c1, rows[1], w1, Layout::ROW_H);
    moveCtrl(checkShowOnStartup,         c1, rows[2], w1, Layout::ROW_H);
    moveCtrl(checkCreateDesktopShortcut, c1, rows[3], w1, Layout::ROW_H);
    moveCtrl(checkModernIcon,            c2, rows[0], w2, Layout::ROW_H);
    moveCtrl(checkFixChromium,           c2, rows[1], w2, Layout::ROW_H);
    moveCtrl(checkSupportMetroApp,       c2, rows[2], w2, Layout::ROW_H);
    moveCtrl(checkUseClipboard,          c2, rows[3], w2, Layout::ROW_H);
    moveCtrl(checkDarkMode,              c2, rows[4], w2, Layout::ROW_H);

    pageDecor[2].dividers.push_back(RECT{ S(8), S(150), S(Layout::PAGE_W - 8), S(151) });
    moveCtrl(checkCheckNewVersion, c1, 166, w1, Layout::ROW_H);
    moveCtrl(hUpdateButton, c2, 162, 150, 30);
    HWND footnote = findStatic(hTabPage3, L"Cài đặt được lưu");
    moveCtrl(footnote, 8, 214, 560, 20);
}

void MainControlDialog::layoutExcludePage() {
    pageDecor[3].dividers.clear();
    pageDecor[3].fields.clear();

    HWND label = findStatic(hTabPage4, L"Ứng dụng trong danh sách");
    moveCtrl(label, 8, 2, 560, 20);
    placeField(3, listExcludedApps, 8, 26, 560, 128);
    if (listExcludedApps) {
        SendMessageW(listExcludedApps, LB_SETITEMHEIGHT, 0, S(24));
    }
    moveCtrl(GetDlgItem(hTabPage4, IDC_BUTTON_ADD_EXCLUDED), 8, 164, 96, 30);
    moveCtrl(GetDlgItem(hTabPage4, IDC_BUTTON_ADD_FOREGROUND), 112, 164, 160, 30);
    moveCtrl(GetDlgItem(hTabPage4, IDC_BUTTON_REMOVE_EXCLUDED), 280, 164, 72, 30);
    pageDecor[3].dividers.push_back(RECT{ S(8), S(210), S(Layout::PAGE_W - 8), S(211) });
    moveCtrl(checkAutoExclude, 8, 222, 560, Layout::ROW_H);
}

// ---------------------------------------------------------------------------
// Painting
// ---------------------------------------------------------------------------
bool MainControlDialog::isMutedStatic(HWND ctrl) const {
    if (!ctrl) return true;
    return GetDlgCtrlID(ctrl) != IDC_STATIC_HOTKEY_SUMMARY;
}

int MainControlDialog::hitTestTab(int x, int y) const {
    for (int i = 0; i < 4; i++) {
        if (pointInRect(tabRects[i], x, y)) return i;
    }
    return -1;
}

void MainControlDialog::drawMain(HDC hdc, const RECT& clip) {
    const UIStyle::Palette& p = UIStyle::palette();
    RECT client;
    GetClientRect(hDlg, &client);
    const int w = client.right;
    const int h = client.bottom;
    if (w <= 0 || h <= 0) return;

    HDC mem = CreateCompatibleDC(hdc);
    HBITMAP bmp = CreateCompatibleBitmap(hdc, w, h);
    HGDIOBJ oldBmp = SelectObject(mem, bmp);

    const float px = (float)UIStyle::dpi() / 96.0f;
    UIStyle::fillSolid(mem, client, p.windowBg);

    // header card
    UIStyle::fillRoundRect(mem, rcHeaderCard, S(12), p.cardBg, p.cardBorder, 1.0f * px);

    // tab strip
    UIStyle::fillRoundRect(mem, rcTabsTrack, S(10), p.trackBg, UIStyle::NO_COLOR);
    static const wchar_t* tabs[4] = { L"Cơ bản", L"Phím tắt", L"Hệ thống", L"Loại trừ" };
    for (int i = 0; i < 4; i++) {
        const bool active = (i == currentTab);
        if (active) {
            UIStyle::fillRoundRect(mem, tabRects[i], S(8), p.pillBg, p.pillBorder, 1.0f * px);
        } else if (i == hoverTab) {
            UIStyle::fillRoundRect(mem, tabRects[i], S(8), p.hoverSoft, UIStyle::NO_COLOR);
        }
        const COLORREF tc = active ? p.accent : (i == hoverTab ? p.text : p.textSecondary);
        UIStyle::drawText(mem, tabs[i], tabRects[i], tc,
            active ? UIStyle::fontSemibold() : UIStyle::fontRegular(),
            DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    }

    // content card (the page dialog sits inside it)
    UIStyle::fillRoundRect(mem, rcContentCard, S(12), p.cardBg, p.cardBorder, 1.0f * px);

    // footer link
    {
        const wchar_t* link = L"github.com/BeSuaIT/vikey";
        HDC screen = GetDC(hDlg);
        SIZE sz = UIStyle::measureText(screen, link, UIStyle::fontRegular());
        ReleaseDC(hDlg, screen);
        const int right = linkRect.right - S(8);
        const int cy = (linkRect.top + linkRect.bottom) / 2;
        if (linkHover) {
            RECT pill = { right - sz.cx - S(10), linkRect.top + S(2), linkRect.right, linkRect.bottom - S(2) };
            UIStyle::fillRoundRect(mem, pill, S(8), p.hoverSoft, UIStyle::NO_COLOR);
        }
        RECT tr = { right - sz.cx, linkRect.top, right, linkRect.bottom };
        UIStyle::drawText(mem, link, tr, linkHover ? p.accent : p.textSecondary, UIStyle::fontRegular(),
            DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        if (linkHover) {
            RECT ul = { right - sz.cx, cy + sz.cy / 2 + S(1), right, cy + sz.cy / 2 + S(1) + S(1) };
            UIStyle::fillSolid(mem, ul, p.accent);
        }
    }

    BitBlt(hdc, clip.left, clip.top, clip.right - clip.left, clip.bottom - clip.top, mem, clip.left, clip.top, SRCCOPY);
    SelectObject(mem, oldBmp);
    DeleteObject(bmp);
    DeleteDC(mem);
}

void MainControlDialog::drawPage(HDC hdc, int pageIndex, const RECT& clip) {
    const UIStyle::Palette& p = UIStyle::palette();
    RECT client;
    GetClientRect(pageHwnd(pageIndex), &client);
    const float px = (float)UIStyle::dpi() / 96.0f;

    UIStyle::fillSolid(hdc, clip, p.cardBg);
    for (const RECT& d : pageDecor[pageIndex].dividers) {
        if (d.bottom >= clip.top && d.top <= clip.bottom) {
            UIStyle::fillSolid(hdc, d, p.cardBorder);
        }
    }
    for (const FieldBox& fb : pageDecor[pageIndex].fields) {
        const RECT& f = fb.rc;
        if (f.bottom >= clip.top && f.top <= clip.bottom) {
            const bool focused = (fb.ctrl != NULL && fb.ctrl == focusedField && IsWindowEnabled(fb.ctrl));
            UIStyle::fillRoundRect(hdc, f, S(8), p.editBg, focused ? p.accent : p.controlBorder, focused ? 1.5f * px : 1.0f * px);
        }
    }
    if (pageIndex == 1) {
        // "+" separators of the hotkey rows
        const RECT ra = { S(Layout::HK_PLUS_X), S(Layout::HK_ROW_A), S(Layout::HK_PLUS_X + Layout::HK_PLUS_W), S(Layout::HK_ROW_A + Layout::HK_FIELD_H) };
        const RECT rb = { S(Layout::HK_PLUS_X), S(Layout::HK_ROW_B), S(Layout::HK_PLUS_X + Layout::HK_PLUS_W), S(Layout::HK_ROW_B + Layout::HK_FIELD_H) };
        UIStyle::drawText(hdc, L"+", ra, p.textSecondary, UIStyle::fontRegular(), DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        UIStyle::drawText(hdc, L"+", rb, p.textSecondary, UIStyle::fontRegular(), DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    }
}

void MainControlDialog::redrawAll() {
    RedrawWindow(hDlg, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

void MainControlDialog::selectTab(int index) {
    if (index < 0) index = 0;
    if (index > 3) index = 3;
    currentTab = index;
    for (int i = 0; i < 4; i++) {
        ShowWindow(pageHwnd(i), (i == index) ? SW_SHOW : SW_HIDE);
    }
    if (HWND page = pageHwnd(index)) {
        InvalidateRect(page, NULL, TRUE);
    }
    if (hDlg) InvalidateRect(hDlg, &rcTabsTrack, FALSE);
}

// ---------------------------------------------------------------------------
// Dialog procedure
// ---------------------------------------------------------------------------
INT_PTR MainControlDialog::eventProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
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
        drawMain(hdc, ps.rcPaint);
        EndPaint(hDlg, &ps);
        return TRUE;
    }
    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wParam;
        HWND ctl = (HWND)lParam;
        wchar_t cls[32] = { 0 };
        GetClassNameW(ctl, cls, 32);
        if (_wcsicmp(cls, L"Static") == 0) {
            const UIStyle::Palette& p = UIStyle::palette();
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, isMutedStatic(ctl) ? p.textSecondary : p.text);
            SetBkColor(hdc, p.cardBg);
            return (INT_PTR)UIStyle::cardBgBrush();
        }
        break;
    }
    case WM_MOUSEMOVE: {
        const int x = GET_X_LPARAM(lParam);
        const int y = GET_Y_LPARAM(lParam);
        const int ht = hitTestTab(x, y);
        const bool lh = pointInRect(linkRect, x, y);
        if (ht != hoverTab) {
            hoverTab = ht;
            InvalidateRect(hDlg, &rcTabsTrack, FALSE);
        }
        if (lh != linkHover) {
            linkHover = lh;
            RECT lr = linkRect;
            InflateRect(&lr, S(8), S(4));
            InvalidateRect(hDlg, &lr, FALSE);
        }
        TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hDlg, 0 };
        TrackMouseEvent(&tme);
        break;
    }
    case WM_MOUSELEAVE: {
        if (hoverTab != -1 || linkHover) {
            hoverTab = -1;
            linkHover = false;
            InvalidateRect(hDlg, &rcTabsTrack, FALSE);
            RECT lr = linkRect;
            InflateRect(&lr, S(8), S(4));
            InvalidateRect(hDlg, &lr, FALSE);
        }
        break;
    }
    case WM_LBUTTONDOWN: {
        const int x = GET_X_LPARAM(lParam);
        const int y = GET_Y_LPARAM(lParam);
        const int t = hitTestTab(x, y);
        if (t >= 0) {
            selectTab(t);
        } else if (pointInRect(linkRect, x, y)) {
            ShellExecute(NULL, _T("open"), VIKEY_URL, NULL, NULL, SW_SHOWNORMAL);
        }
        break;
    }
    case WM_SETCURSOR: {
        if (LOWORD(lParam) == HTCLIENT) {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hDlg, &pt);
            if (hitTestTab(pt.x, pt.y) >= 0 || pointInRect(linkRect, pt.x, pt.y)) {
                SetCursor(LoadCursor(NULL, IDC_HAND));
                return TRUE;
            }
        }
        break;
    }
    case WM_COMMAND: {
        int wmId = LOWORD(wParam);
        switch (wmId) {
        case IDBUTTON_OK:
            AppDelegate::getInstance()->closeDialog(this);
            break;
        case IDBUTTON_EXIT:
            AppDelegate::getInstance()->onOpenKeyExit();
            break;
        case ID_BTN_DEFAULT: {
            int msgboxID = MessageBox(
                hDlg,
                _T("Bạn có chắc chắn muốn thiết lập lại cài đặt gốc?"),
                _T("ViKey"),
                MB_ICONEXCLAMATION | MB_YESNO
            );
            if (msgboxID == IDYES) {
                AppDelegate::getInstance()->onDefaultConfig();
            }
            break;
        }
        case IDC_BUTTON_MACRO_TABLE:
            if (HIWORD(wParam) == BN_CLICKED) AppDelegate::getInstance()->onMacroTable();
            break;
        case IDC_BUTTON_CONVERT_TOOL:
            if (HIWORD(wParam) == BN_CLICKED) AppDelegate::getInstance()->onConvertTool();
            break;
        case IDC_BUTTON_CHECK_UPDATE:
            onUpdateButton();
            break;
        case IDC_BUTTON_ABOUT:
            AppDelegate::getInstance()->onOpenKeyAbout();
            break;
        case IDC_BUTTON_HELP:
            ShellExecute(NULL, _T("open"), VIKEY_HELP_URL, NULL, NULL, SW_SHOWNORMAL);
            break;
        case IDC_BUTTON_ADD_EXCLUDED:
            onAddExcludedFile();
            break;
        case IDC_BUTTON_ADD_FOREGROUND:
            onAddForegroundApp();
            break;
        case IDC_BUTTON_REMOVE_EXCLUDED:
            onRemoveExcludedApp();
            break;
        default:
            if (HIWORD(wParam) == CBN_SELCHANGE) {
                this->onComboBoxSelected((HWND)lParam, LOWORD(wParam));
            }
            else if (HIWORD(wParam) == BN_CLICKED) {
                this->onCheckboxClicked((HWND)lParam);
            }
            else if (HIWORD(wParam) == EN_CHANGE) {
                _lastKeyCode = OpenKeyManager::_lastKeyCode;
                if (_lastKeyCode > 0) {
                    OpenKeyManager::_lastKeyCode = 0;
                    this->onCharacter((HWND)lParam, _lastKeyCode);
                }
            }
            else if (HIWORD(wParam) == EN_SETFOCUS || HIWORD(wParam) == LBN_SETFOCUS) {
                setFocusedField((HWND)lParam);
            }
            else if (HIWORD(wParam) == EN_KILLFOCUS || HIWORD(wParam) == LBN_KILLFOCUS) {
                if (focusedField == (HWND)lParam) setFocusedField(NULL);
            }
            break;
        }
        break;
    }
    case WM_DRAWITEM: {
        LPDRAWITEMSTRUCT dis = (LPDRAWITEMSTRUCT)lParam;
        if (dis && dis->CtlID == IDC_LIST_EXCLUDED_APPS) {
            const UIStyle::Palette& p = UIStyle::palette();
            const bool sel = (dis->itemState & ODS_SELECTED) != 0;
            UIStyle::fillSolid(dis->hDC, dis->rcItem, sel ? p.accentSoft : p.editBg);
            if (dis->itemID != (UINT)-1) {
                wchar_t buf[512] = { 0 };
                SendMessageW(dis->hwndItem, LB_GETTEXT, dis->itemID, (LPARAM)buf);
                RECT tr = dis->rcItem;
                tr.left += S(10);
                tr.right -= S(6);
                UIStyle::drawText(dis->hDC, buf, tr, sel ? p.text : p.text, UIStyle::fontRegular(),
                    DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
            }
            return TRUE;
        }
        break;
    }
    }
    return FALSE;
}

INT_PTR MainControlDialog::tabPageEventProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (uMsg == WM_INITDIALOG) {
#ifdef _WIN64
        SetWindowLongPtr(hDlg, GWLP_USERDATA, lParam);
#else
        SetWindowLong(hDlg, GWL_USERDATA, lParam);
#endif
        return TRUE;
    }
#ifdef _WIN64
    LONG_PTR attr = GetWindowLongPtr(hDlg, GWLP_USERDATA);
#else
    long attr = GetWindowLong(hDlg, GWL_USERDATA);
#endif
    MainControlDialog* self = (attr != 0) ? (MainControlDialog*)attr : NULL;

    if (uMsg == WM_ERASEBKGND) {
        return TRUE;
    }
    if (uMsg == WM_PAINT) {
        if (self) {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hDlg, &ps);
            const int idx = self->pageIndexFor(hDlg);
            if (idx >= 0) self->drawPage(hdc, idx, ps.rcPaint);
            EndPaint(hDlg, &ps);
            return TRUE;
        }
        return FALSE;
    }
    if (uMsg == WM_CTLCOLORSTATIC || uMsg == WM_CTLCOLORBTN || uMsg == WM_CTLCOLOREDIT || uMsg == WM_CTLCOLORLISTBOX) {
        const UIStyle::Palette& p = UIStyle::palette();
        HDC hdc = (HDC)wParam;
        HWND ctl = (HWND)lParam;
        if (uMsg == WM_CTLCOLOREDIT || uMsg == WM_CTLCOLORLISTBOX) {
            SetTextColor(hdc, p.text);
            SetBkColor(hdc, p.editBg);
            return (INT_PTR)UIStyle::editBgBrush();
        }
        if (uMsg == WM_CTLCOLORSTATIC) {
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, self ? (self->isMutedStatic(ctl) ? p.textSecondary : p.text) : p.text);
            SetBkColor(hdc, p.cardBg);
            return (INT_PTR)UIStyle::cardBgBrush();
        }
        SetBkColor(hdc, p.cardBg);
        return (INT_PTR)UIStyle::cardBgBrush();
    }

    if (self) {
        return self->eventProc(hDlg, uMsg, wParam, lParam);
    }
    return FALSE;
}

void MainControlDialog::fillData() {
    SendMessage(comboBoxInputType, CB_SETCURSEL, vInputType, 0);
    SendMessage(comboBoxTableCode, CB_SETCURSEL, vCodeTable, 0);

    SendMessage(checkCtrl, BM_SETCHECK, HAS_CONTROL(vSwitchKeyStatus) ? 1 : 0, 0);
    SendMessage(checkAlt, BM_SETCHECK, HAS_OPTION(vSwitchKeyStatus) ? 1 : 0, 0);
    SendMessage(checkWin, BM_SETCHECK, HAS_COMMAND(vSwitchKeyStatus) ? 1 : 0, 0);
    SendMessage(checkShift, BM_SETCHECK, HAS_SHIFT(vSwitchKeyStatus) ? 1 : 0, 0);
    setSwitchKeyText(textSwitchKey, (vSwitchKeyStatus >> 24) & 0xFF);
    SendMessage(checkBeep, BM_SETCHECK, HAS_BEEP(vSwitchKeyStatus) ? 1 : 0, 0);

    SendMessage(checkConvertCtrl, BM_SETCHECK, HAS_CONTROL(convertToolHotKey) ? 1 : 0, 0);
    SendMessage(checkConvertAlt, BM_SETCHECK, HAS_OPTION(convertToolHotKey) ? 1 : 0, 0);
    SendMessage(checkConvertWin, BM_SETCHECK, HAS_COMMAND(convertToolHotKey) ? 1 : 0, 0);
    SendMessage(checkConvertShift, BM_SETCHECK, HAS_SHIFT(convertToolHotKey) ? 1 : 0, 0);
    setSwitchKeyText(textConvertKey, (convertToolHotKey >> 24) & 0xFF);

    SendMessage(checkVietnamese, BM_SETCHECK, vLanguage ? 1 : 0, 0);
    SendMessage(checkEnglish, BM_SETCHECK, vLanguage ? 0 : 1, 0);

    SendMessage(checkModernOrthorgraphy, BM_SETCHECK, vUseModernOrthography ? 1 : 0, 0);
    SendMessage(checkFixRecommendBrowser, BM_SETCHECK, vFixRecommendBrowser ? 1 : 0, 0);
    SendMessage(checkShowOnStartup, BM_SETCHECK, vShowOnStartUp ? 1 : 0, 0);
    SendMessage(checkRunWithWindows, BM_SETCHECK, vRunWithWindows ? 1 : 0, 0);
    SendMessage(checkSpelling, BM_SETCHECK, vCheckSpelling ? 1 : 0, 0);
    SendMessage(checkRestoreIfWrongSpelling, BM_SETCHECK, vRestoreIfWrongSpelling ? 1 : 0, 0);
    SendMessage(checkModernIcon, BM_SETCHECK, vUseGrayIcon ? 1 : 0, 0);
    SendMessage(checkAllowZWJF, BM_SETCHECK, vAllowConsonantZFWJ ? 1 : 0, 0);
    SendMessage(checkTempOffSpelling, BM_SETCHECK, vTempOffSpelling ? 1 : 0, 0);
    SendMessage(checkQuickStartConsonant, BM_SETCHECK, vQuickStartConsonant ? 1 : 0, 0);
    SendMessage(checkQuickEndConsonant, BM_SETCHECK, vQuickEndConsonant ? 1 : 0, 0);
    SendMessage(checkRememberTableCode, BM_SETCHECK, vRememberCode ? 1 : 0, 0);
    SendMessage(checkAllowOtherLanguages, BM_SETCHECK, vOtherLanguage ? 1 : 0, 0);
    SendMessage(checkTempOffOpenKey, BM_SETCHECK, vTempOffOpenKey ? 1 : 0, 0);

    SendMessage(checkSmartSwitchKey, BM_SETCHECK, vUseSmartSwitchKey ? 1 : 0, 0);
    SendMessage(checkCapsFirstChar, BM_SETCHECK, vUpperCaseFirstChar ? 1 : 0, 0);
    SendMessage(checkQuickTelex, BM_SETCHECK, vQuickTelex ? 1 : 0, 0);
    SendMessage(checkUseMacro, BM_SETCHECK, vUseMacro ? 1 : 0, 0);
    SendMessage(checkUseMacroInEnglish, BM_SETCHECK, vUseMacroInEnglishMode ? 1 : 0, 0);

    SendMessage(checkMacroAutoCaps, BM_SETCHECK, vAutoCapsMacro ? 1 : 0, 0);
    SendMessage(checkSupportMetroApp, BM_SETCHECK, vSupportMetroApp ? 1 : 0, 0);
    SendMessage(checkCreateDesktopShortcut, BM_SETCHECK, vCreateDesktopShortcut ? 1 : 0, 0);
    SendMessage(checkRunAsAdmin, BM_SETCHECK, vRunAsAdmin ? 1 : 0, 0);
    SendMessage(checkCheckNewVersion, BM_SETCHECK, vCheckNewVersion ? 1 : 0, 0);
    SendMessage(checkUseClipboard, BM_SETCHECK, vSendKeyStepByStep ? 0 : 1, 0);
    SendMessage(checkFixChromium, BM_SETCHECK, vFixChromiumBrowser ? 1 : 0, 0);
    SendMessage(checkDarkMode, BM_SETCHECK, vDarkMode ? 1 : 0, 0);

    SendMessage(checkAutoExclude, BM_SETCHECK, vAutoExcludeOnEnglish ? 1 : 0, 0);
    refreshExcludedList();

    EnableWindow(checkRestoreIfWrongSpelling, vCheckSpelling);
    EnableWindow(checkAllowZWJF, vCheckSpelling);
    EnableWindow(checkTempOffSpelling, vCheckSpelling);
    EnableWindow(checkFixChromium, vFixRecommendBrowser);

    updateHotkeySummary();
}

void MainControlDialog::applyTheme() {
    UITheme::apply(hDlg, vDarkMode != 0);
    // pages are children of the main dialog, make sure they repaint too
    InvalidateRect(hTabPage1, NULL, TRUE);
    InvalidateRect(hTabPage2, NULL, TRUE);
    InvalidateRect(hTabPage3, NULL, TRUE);
    InvalidateRect(hTabPage4, NULL, TRUE);
    redrawAll();
}

void MainControlDialog::refreshExcludedList() {
    if (!listExcludedApps) return;
    SendMessage(listExcludedApps, LB_RESETCONTENT, 0, 0);
    vector<string>& apps = getExcludedApps();
    for (size_t i = 0; i < apps.size(); i++) {
        wstring item = utf8ToWideString(apps[i]);
        SendMessage(listExcludedApps, LB_ADDSTRING, 0, (LPARAM)item.c_str());
    }
    InvalidateRect(listExcludedApps, NULL, TRUE);
}

void MainControlDialog::onAddExcludedFile() {
    wchar_t fileBuffer[4096] = { 0 };
    OPENFILENAMEW ofn = { 0 };
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hDlg;
    ofn.lpstrFilter = L"Ứng dụng (*.exe)\0*.exe\0Tất cả tệp (*.*)\0*.*\0";
    ofn.lpstrFile = fileBuffer;
    ofn.nMaxFile = 4096;
    ofn.lpstrTitle = L"Chọn ứng dụng cần loại trừ";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_ALLOWMULTISELECT | OFN_EXPLORER;
    if (!GetOpenFileNameW(&ofn)) return;

    // With OFN_ALLOWMULTISELECT: first string is the folder, following strings are
    // file names; with a single selection the first string is the full path.
    wstring dir = fileBuffer;
    const wchar_t* p = fileBuffer + dir.size() + 1;
    if (*p == 0) {
        size_t slash = dir.find_last_of(L"\\/");
        wstring name = (slash == wstring::npos) ? dir : dir.substr(slash + 1);
        if (addExcludedApp(wideStringToUtf8(name))) {
            // nothing else
        }
    } else {
        while (*p) {
            wstring name = p;
            addExcludedApp(wideStringToUtf8(name));
            p += name.size() + 1;
        }
    }
    refreshExcludedList();
}

void MainControlDialog::onAddForegroundApp() {
    string exe = OpenKeyHelper::getFrontMostAppExecuteName();
    if (exe.empty() || _stricmp(exe.c_str(), "UnknownProgram") == 0 || _stricmp(exe.c_str(), "TheOpenKeyProject") == 0) {
        MessageBox(hDlg, _T("Không xác định được ứng dụng đang mở."), _T("ViKey"), MB_ICONINFORMATION | MB_OK);
        return;
    }
    if (!addExcludedApp(exe)) {
        MessageBox(hDlg, _T("Ứng dụng này đã có trong danh sách hoặc không thể thêm."), _T("ViKey"), MB_ICONINFORMATION | MB_OK);
    }
    refreshExcludedList();
}

void MainControlDialog::onRemoveExcludedApp() {
    int sel = (int)SendMessage(listExcludedApps, LB_GETCURSEL, 0, 0);
    if (sel == LB_ERR) return;
    int len = (int)SendMessage(listExcludedApps, LB_GETTEXTLEN, sel, 0);
    if (len < 0) return;
    wstring item(len, L'\0');
    SendMessage(listExcludedApps, LB_GETTEXT, sel, (LPARAM)&item[0]);
    if (removeExcludedApp(wideStringToUtf8(item))) {
        refreshExcludedList();
    }
}

void MainControlDialog::setSwitchKey(const unsigned short& code) {
    vSwitchKeyStatus &= 0xFFFFFF00;
    vSwitchKeyStatus |= code;
    vSwitchKeyStatus &= 0x00FFFFFF;
    vSwitchKeyStatus |= ((unsigned int)code << 24);
    APP_SET_DATA(vSwitchKeyStatus, vSwitchKeyStatus);
}

void MainControlDialog::updateHotkeySummary() {
    if (!staticHotkeySummary) return;
    wstring text;
    if (HAS_CONTROL(vSwitchKeyStatus)) text += L"Ctrl + ";
    if (HAS_SHIFT(vSwitchKeyStatus)) text += L"Shift + ";
    if (HAS_OPTION(vSwitchKeyStatus)) text += L"Alt + ";
    if (HAS_COMMAND(vSwitchKeyStatus)) text += L"Win + ";
    UINT16 code = (UINT16)((vSwitchKeyStatus >> 24) & 0xFF); //same byte the hotkey edit shows
    if (code != 0xFE && code != 0) {
        if (code == KEY_SPACE) {
            text += L"Space";
        } else {
            TCHAR key[2] = { (TCHAR)code, 0 };
            text += key;
        }
    } else if (!text.empty()) {
        text.erase(text.size() - 3); //remove trailing " + "
    }
    if (text.empty()) text = L"(chưa đặt)";
    SetWindowText(staticHotkeySummary, text.c_str());
}

void MainControlDialog::onComboBoxSelected(const HWND& hCombobox, const int& comboboxId) {
    if (hCombobox == comboBoxInputType) {
        APP_SET_DATA(vInputType, (int)SendMessage(hCombobox, CB_GETCURSEL, 0, 0));
    }
    else if (hCombobox == comboBoxTableCode) {
        APP_SET_DATA(vCodeTable, (int)SendMessage(hCombobox, CB_GETCURSEL, 0, 0));
        if (vRememberCode) {
            setAppInputMethodStatus(OpenKeyHelper::getFrontMostAppExecuteName(), vLanguage | (vCodeTable << 1));
            saveSmartSwitchKeyData();
        }
    }
    SystemTrayHelper::updateData();
}

void MainControlDialog::onCheckboxClicked(const HWND& hWnd) {
    int val = 0;
    if (hWnd == checkCtrl) {
        val = (int)SendMessage(checkCtrl, BM_GETCHECK, 0, 0);
        vSwitchKeyStatus &= (~0x100);
        vSwitchKeyStatus |= val << 8;
        APP_SET_DATA(vSwitchKeyStatus, vSwitchKeyStatus);
        updateHotkeySummary();
    }
    else if (hWnd == checkAlt) {
        val = (int)SendMessage(checkAlt, BM_GETCHECK, 0, 0);
        vSwitchKeyStatus &= (~0x200);
        vSwitchKeyStatus |= val << 9;
        APP_SET_DATA(vSwitchKeyStatus, vSwitchKeyStatus);
        updateHotkeySummary();
    }
    else if (hWnd == checkWin) {
        val = (int)SendMessage(checkWin, BM_GETCHECK, 0, 0);
        vSwitchKeyStatus &= (~0x400);
        vSwitchKeyStatus |= val << 10;
        APP_SET_DATA(vSwitchKeyStatus, vSwitchKeyStatus);
        updateHotkeySummary();
    }
    else if (hWnd == checkShift) {
        val = (int)SendMessage(checkShift, BM_GETCHECK, 0, 0);
        vSwitchKeyStatus &= (~0x800);
        vSwitchKeyStatus |= val << 11;
        APP_SET_DATA(vSwitchKeyStatus, vSwitchKeyStatus);
        updateHotkeySummary();
    }
    else if (hWnd == checkBeep) {
        val = (int)SendMessage(checkBeep, BM_GETCHECK, 0, 0);
        vSwitchKeyStatus &= (~0x8000);
        vSwitchKeyStatus |= val << 15;
        APP_SET_DATA(vSwitchKeyStatus, vSwitchKeyStatus);
    }
    else if (hWnd == checkConvertCtrl) {
        val = (int)SendMessage(checkConvertCtrl, BM_GETCHECK, 0, 0);
        convertToolHotKey &= (~0x100);
        convertToolHotKey |= val << 8;
        APP_SET_DATA(convertToolHotKey, convertToolHotKey);
    }
    else if (hWnd == checkConvertAlt) {
        val = (int)SendMessage(checkConvertAlt, BM_GETCHECK, 0, 0);
        convertToolHotKey &= (~0x200);
        convertToolHotKey |= val << 9;
        APP_SET_DATA(convertToolHotKey, convertToolHotKey);
    }
    else if (hWnd == checkConvertWin) {
        val = (int)SendMessage(checkConvertWin, BM_GETCHECK, 0, 0);
        convertToolHotKey &= (~0x400);
        convertToolHotKey |= val << 10;
        APP_SET_DATA(convertToolHotKey, convertToolHotKey);
    }
    else if (hWnd == checkConvertShift) {
        val = (int)SendMessage(checkConvertShift, BM_GETCHECK, 0, 0);
        convertToolHotKey &= (~0x800);
        convertToolHotKey |= val << 11;
        APP_SET_DATA(convertToolHotKey, convertToolHotKey);
    }
    else if (hWnd == checkVietnamese) {
        val = (int)SendMessage(checkVietnamese, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vLanguage, val ? 1 : 0);
        if (vUseSmartSwitchKey) {
            setAppInputMethodStatus(OpenKeyHelper::getFrontMostAppExecuteName(), vLanguage | (vCodeTable << 1));
            saveSmartSwitchKeyData();
        }
    }
    else if (hWnd == checkEnglish) {
        val = (int)SendMessage(checkVietnamese, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vLanguage, val ? 1 : 0);
        if (vUseSmartSwitchKey) {
            setAppInputMethodStatus(OpenKeyHelper::getFrontMostAppExecuteName(), vLanguage | (vCodeTable << 1));
            saveSmartSwitchKeyData();
        }
    }
    else if (hWnd == checkModernOrthorgraphy) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vUseModernOrthography, val ? 1 : 0);
    }
    else if (hWnd == checkFixRecommendBrowser) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vFixRecommendBrowser, val ? 1 : 0);
        EnableWindow(checkFixChromium, vFixRecommendBrowser);
    }
    else if (hWnd == checkShowOnStartup) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vShowOnStartUp, val ? 1 : 0);
    }
    else if (hWnd == checkRunWithWindows) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vRunWithWindows, val ? 1 : 0);
        OpenKeyHelper::registerRunOnStartup(vRunWithWindows);
    }
    else if (hWnd == checkSpelling) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vCheckSpelling, val ? 1 : 0);
        vSetCheckSpelling();
        EnableWindow(checkRestoreIfWrongSpelling, vCheckSpelling);
        EnableWindow(checkAllowZWJF, vCheckSpelling);
        EnableWindow(checkTempOffSpelling, vCheckSpelling);
    }
    else if (hWnd == checkRestoreIfWrongSpelling) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vRestoreIfWrongSpelling, val ? 1 : 0);
    }
    else if (hWnd == checkUseClipboard) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vSendKeyStepByStep, val ? 0 : 1);
    }
    else if (hWnd == checkSmartSwitchKey) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vUseSmartSwitchKey, val ? 1 : 0);
    }
    else if (hWnd == checkCapsFirstChar) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vUpperCaseFirstChar, val ? 1 : 0);
    }
    else if (hWnd == checkQuickTelex) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vQuickTelex, val ? 1 : 0);
    }
    else if (hWnd == checkUseMacro) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vUseMacro, val ? 1 : 0);
    }
    else if (hWnd == checkUseMacroInEnglish) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vUseMacroInEnglishMode, val ? 1 : 0);
    }
    else if (hWnd == checkModernIcon) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vUseGrayIcon, val ? 1 : 0);
    }
    else if (hWnd == checkAllowZWJF) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vAllowConsonantZFWJ, val ? 1 : 0);
    }
    else if (hWnd == checkTempOffSpelling) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vTempOffSpelling, val ? 1 : 0);
    }
    else if (hWnd == checkQuickStartConsonant) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vQuickStartConsonant, val ? 1 : 0);
    }
    else if (hWnd == checkQuickEndConsonant) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vQuickEndConsonant, val ? 1 : 0);
    }
    else if (hWnd == checkSupportMetroApp) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vSupportMetroApp, val ? 1 : 0);
    }
    else if (hWnd == checkMacroAutoCaps) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vAutoCapsMacro, val ? 1 : 0);
    }
    else if (hWnd == checkCreateDesktopShortcut) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vCreateDesktopShortcut, val ? 1 : 0);
        //create desktop shortcut
        if (val)
            OpenKeyManager::createDesktopShortcut();
    }
    else if (hWnd == checkRunAsAdmin) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vRunAsAdmin, val ? 1 : 0);
        requestRestartAsAdmin();
    }
    else if (hWnd == checkCheckNewVersion) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vCheckNewVersion, val ? 1 : 0);
    }
    else if (hWnd == checkRememberTableCode) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vRememberCode, val ? 1 : 0);
    }
    else if (hWnd == checkAllowOtherLanguages) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vOtherLanguage, val ? 1 : 0);
    }
    else if (hWnd == checkTempOffOpenKey) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vTempOffOpenKey, val ? 1 : 0);
    }
    else if (hWnd == checkFixChromium) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vFixChromiumBrowser, val ? 1 : 0);
    }
    else if (hWnd == checkDarkMode) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vDarkMode, val ? 1 : 0);
        applyTheme();
    }
    else if (hWnd == checkAutoExclude) {
        val = (int)SendMessage(hWnd, BM_GETCHECK, 0, 0);
        APP_SET_DATA(vAutoExcludeOnEnglish, val ? 1 : 0);
    }
    SystemTrayHelper::updateData();
}

void MainControlDialog::onCharacter(const HWND& hWnd, const UINT16& keyCode) {
    if (keyCode == 0) return;
    if (hWnd == textSwitchKey) {
        UINT16 code = GET_SWITCH_KEY(vSwitchKeyStatus);
        if (keyCode == VK_DELETE || keyCode == VK_BACK) {
            code = 0xFE;
        }
        else if (keyCodeToCharacter(keyCode) != 0) {
            code = keyCode;
        }
        setSwitchKey(code);
        setSwitchKeyText(hWnd, code);
        updateHotkeySummary();
    }
    else if (hWnd == textConvertKey) {
        UINT16 code = GET_SWITCH_KEY(convertToolHotKey);
        if (keyCode == VK_DELETE || keyCode == VK_BACK) {
            code = 0xFE;
        }
        else if (keyCodeToCharacter(keyCode) != 0) {
            code = keyCode;
        }
        convertToolHotKey &= 0xFFFFFF00;
        convertToolHotKey |= code;
        convertToolHotKey &= 0x00FFFFFF;
        convertToolHotKey |= ((unsigned int)code << 24);
        APP_SET_DATA(convertToolHotKey, convertToolHotKey);
        setSwitchKeyText(hWnd, code);
        SystemTrayHelper::updateData();
    }
}

void MainControlDialog::setSwitchKeyText(const HWND& hWnd, const UINT16& keyCode) {
    if (keyCode == KEY_SPACE) {
        SetWindowText(hWnd, _T("Space"));
    }
    else if (keyCode == 0xFE) {
        SetWindowText(hWnd, _T(""));
    }
    else {
        Uint16 key[] = { keyCode, 0 };
        SetWindowText(hWnd, (LPCWSTR)&key);
    }
}

void MainControlDialog::onUpdateButton() {
    EnableWindow(hUpdateButton, false);
    string newVersion;
    if (OpenKeyManager::checkUpdate(newVersion)) {
        WCHAR msg[256];
        wsprintf(msg,
            TEXT("ViKey có phiên bản mới (%s), bạn có muốn cập nhật không?"),
            utf8ToWideString(newVersion).c_str());

        int msgboxID = MessageBox(
            hDlg,
            msg,
            _T("ViKey Update"),
            MB_ICONEXCLAMATION | MB_YESNO
        );
        if (msgboxID == IDYES) {
            //Call OpenKeyUpdate
            WCHAR path[MAX_PATH];
            GetCurrentDirectory(MAX_PATH, path);
            wsprintf(path, TEXT("%s\\OpenKeyUpdate.exe"), path);
            ShellExecute(0, L"", path, 0, 0, SW_SHOWNORMAL);

            AppDelegate::getInstance()->onOpenKeyExit();
        }

    }
    else {
        MessageBox(hDlg, _T("Bạn đang dùng phiên bản mới nhất!"), _T("ViKey Update"), MB_OK);
    }
    EnableWindow(hUpdateButton, true);
}

void MainControlDialog::requestRestartAsAdmin() {
    OpenKeyHelper::registerRunOnStartup(false);
    if (vRunAsAdmin && !IsUserAnAdmin()) {
        int msgboxID = MessageBox(
            hDlg,
            _T("Bạn cần phải khởi động lại ViKey để kích hoạt chế độ Admin!\nBạn có muốn khởi động lại ViKey không?"),
            _T("ViKey"),
            MB_ICONEXCLAMATION | MB_YESNO
        );
        if (msgboxID == IDYES) {
            PostQuitMessage(0);
            ShellExecute(0, L"runas", OpenKeyHelper::getFullPath().c_str(), 0, 0, SW_SHOWNORMAL);
        }
    }
    else {
        OpenKeyHelper::registerRunOnStartup(vRunWithWindows);
    }
}
