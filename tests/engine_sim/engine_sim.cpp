// Headless simulator for the OpenKey engine.
//
// Compiles the portable engine (Sources/OpenKey/engine) directly and replays
// keystrokes the same way the Windows/macOS hosts do, so that typing bugs can
// be reproduced and regression-tested without a GUI.
//
// Build & run: tests\engine_sim\run.bat

// windows.h must come before the engine headers (they pull in `using namespace std;`).
#include <windows.h>

#include "../../Sources/OpenKey/engine/Engine.h"
#include "../../Sources/OpenKey/engine/platforms/win32.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// Engine globals (normally defined by the host app, see AppDelegate.cpp).
// Defaults follow the Windows app defaults (OpenKeyInit in OpenKey.cpp).
// ---------------------------------------------------------------------------
int vLanguage = 1;
int vInputType = 0;
int vFreeMark = 0;
int vCodeTable = 0;
int vCheckSpelling = 1;
int vUseModernOrthography = 0;
int vQuickTelex = 0;
int vSwitchKeyStatus = 0x7A000206;
int vRestoreIfWrongSpelling = 1;
int vFixRecommendBrowser = 1;
int vUseMacro = 0;
int vUseMacroInEnglishMode = 0;
int vAutoCapsMacro = 0;
int vUseSmartSwitchKey = 1;
int vUpperCaseFirstChar = 0;
int vTempOffSpelling = 0;
int vAllowConsonantZFWJ = 0;
int vQuickStartConsonant = 0;
int vQuickEndConsonant = 0;
int vRememberCode = 1;
int vOtherLanguage = 1;
int vTempOffOpenKey = 0;

// ConvertTool globals are defined in ConvertTool.cpp itself.

// ---------------------------------------------------------------------------
// Simulator
// ---------------------------------------------------------------------------
static vKeyHookState* pData = nullptr;

struct Options {
    int inputType = vTelex;       // vTelex / vVNI / vSimpleTelex1 / vSimpleTelex2
    int spelling = 1;
    int restoreWrong = 1;
    int modern = 0;               // vUseModernOrthography
    int quickTelex = 0;
    int upperCaseFirst = 0;
    int allowZFWJ = 0;
};
static Options gOpt;

struct Sim {
    std::u16string screen;
};

static void resetEngine(const Options& opt = Options()) {
    gOpt = opt;
    vLanguage = 1;
    vInputType = gOpt.inputType;
    vCheckSpelling = gOpt.spelling;
    vRestoreIfWrongSpelling = gOpt.restoreWrong;
    vUseModernOrthography = gOpt.modern;
    vQuickTelex = gOpt.quickTelex;
    vUpperCaseFirstChar = gOpt.upperCaseFirst;
    vAllowConsonantZFWJ = gOpt.allowZFWJ;
    vUseMacro = 0;
    vCodeTable = 0;
    vFreeMark = 0;
    // vKeyInit() resets the internal state and returns the hook state pointer.
    pData = (vKeyHookState*)vKeyInit();
    vSetCheckSpelling();
}

static char16_t literalChar(Uint16 vk, bool shift, bool caps) {
    if (vk >= 'A' && vk <= 'Z') {
        bool upper = shift != caps;
        return (char16_t)(upper ? vk : (vk - 'A' + 'a'));
    }
    if (vk >= '0' && vk <= '9') {
        static const char shifted[] = ")!@#$%^&*(";
        return (char16_t)(shift ? shifted[vk - '0'] : vk);
    }
    switch (vk) {
        case VK_SPACE: return u' ';
        case VK_OEM_3: return shift ? u'~' : u'`';
        case VK_OEM_MINUS: return shift ? u'_' : u'-';
        case VK_OEM_PLUS: return shift ? u'+' : u'=';
        case VK_OEM_4: return shift ? u'{' : u'[';
        case VK_OEM_6: return shift ? u'}' : u']';
        case VK_OEM_5: return shift ? u'|' : u'\\';
        case VK_OEM_1: return shift ? u':' : u';';
        case VK_OEM_7: return shift ? u'"' : u'\'';
        case VK_OEM_COMMA: return shift ? u'<' : u',';
        case VK_OEM_PERIOD: return shift ? u'>' : u'.';
        case VK_OEM_2: return shift ? u'?' : u'/';
        case VK_TAB: return u'\t';
        case VK_RETURN: return u'\n';
        default: return 0;
    }
}

static bool isPrintableVk(Uint16 vk) {
    return (vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9') ||
           (vk >= VK_OEM_1 && vk <= VK_OEM_7) || vk == VK_OEM_3 || vk == VK_OEM_8 ||
           vk == VK_OEM_MINUS || vk == VK_OEM_PLUS || vk == VK_OEM_COMMA ||
           vk == VK_OEM_PERIOD || vk == VK_OEM_2 || vk == VK_SPACE;
}

// Mirrors SendKeyCode()/getCharacterCode() on the host side for the Unicode table.
static void emitData(Sim& sim, Uint32 data) {
    if (data & PURE_CHARACTER_MASK) {
        sim.screen += (char16_t)(data & 0xFFFF);
    } else if (!(data & CHAR_CODE_MASK)) {
        Uint16 ch = keyCodeToCharacter(data);
        if (ch != 0) {
            sim.screen += (char16_t)ch;
        } else {
            // Windows falls back to sending the virtual key itself.
            Uint16 vk = (Uint16)(data & 0xFFFF);
            bool caps = (data & CAPS_MASK) != 0;
            char16_t lc = literalChar(vk, caps, false);
            if (lc != 0) sim.screen += lc;
        }
    } else {
        sim.screen += (char16_t)(data & 0xFFFF);
    }
}

// capsStatus values follow the engine API: 0 none/cancel, 1 shift, 2 caps lock.
static int capsStatusFor(Uint16 vk, bool shift, bool caps) {
    if (vk >= 'A' && vk <= 'Z') {
        if (shift && caps) return 0;
        if (shift) return 1;
        if (caps) return 2;
        return 0;
    }
    // Caps Lock only affects letters.
    return shift ? 1 : 0;
}

static void sendKey(Sim& sim, Uint16 vk, bool shift = false, bool caps = false) {
    int capsStatus = capsStatusFor(vk, shift, caps);
    vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, vk, (Uint8)capsStatus, false);
    if (getenv("SIM_DEBUG")) {
        printf("  key vk=0x%02X -> code=%d bpc=%d ncc=%d ext=%d data=[", vk, pData->code,
               pData->backspaceCount, pData->newCharCount, pData->extCode);
        for (int i = 0; i < pData->newCharCount; i++) printf("%X ", pData->charData[i]);
        printf("]\n");
    }

    if (pData->code == vDoNothing) {
        if (vk == VK_BACK) {
            if (!sim.screen.empty()) sim.screen.pop_back();
        } else if (isPrintableVk(vk)) {
            char16_t ch = literalChar(vk, shift, caps);
            if (ch != 0) sim.screen += ch;
        } else if (vk == VK_RETURN) {
            sim.screen += u'\n';
        }
    } else if (pData->code == vWillProcess || pData->code == vRestore ||
               pData->code == vRestoreAndStartNewSession) {
        for (int i = 0; i < pData->backspaceCount && !sim.screen.empty(); i++)
            sim.screen.pop_back();
        for (int i = (int)pData->newCharCount - 1; i >= 0; i--)
            emitData(sim, pData->charData[i]);
        if (pData->code == vRestore || pData->code == vRestoreAndStartNewSession) {
            // host: SendKeyCode(_keycode | (uppercase ? CAPS_MASK : 0))
            bool upper = (vk >= 'A' && vk <= 'Z') ? (shift != caps) : shift;
            emitData(sim, vk | (upper ? CAPS_MASK : 0));
        }
        if (pData->code == vRestoreAndStartNewSession) {
            startNewSession();
        }
    }
    // vReplaceMaro is not exercised: macro is disabled in this harness.
}

// Type helper: letters/digits are typed as-is, 'A'-'Z' with shift,
// '_' means space, '<' means backspace. Everything else is a literal key name.
static void type(Sim& sim, const std::string& keys) {
    size_t i = 0;
    while (i < keys.size()) {
        unsigned char c = keys[i];
        if (c == '_') {
            sendKey(sim, VK_SPACE);
            i++;
        } else if (c == '<') {
            sendKey(sim, VK_BACK);
            i++;
        } else if (c == '{') {
            size_t end = keys.find('}', i);
            std::string name = keys.substr(i + 1, end - i - 1);
            if (name == "quote") sendKey(sim, VK_OEM_7);
            else if (name == "dquote") sendKey(sim, VK_OEM_7, true);
            else if (name == "backslash") sendKey(sim, VK_OEM_5);
            else if (name == "pipe") sendKey(sim, VK_OEM_5, true);
            else if (name == "backtick") sendKey(sim, VK_OEM_3);
            else if (name == "tilde") sendKey(sim, VK_OEM_3, true);
            else if (name == "comma") sendKey(sim, VK_OEM_COMMA);
            else if (name == "dot") sendKey(sim, VK_OEM_PERIOD);
            else if (name == "slash") sendKey(sim, VK_OEM_2);
            else if (name == "semi") sendKey(sim, VK_OEM_1);
            else if (name == "lbracket") sendKey(sim, VK_OEM_4);
            else if (name == "rbracket") sendKey(sim, VK_OEM_6);
            else if (name == "enter") sendKey(sim, VK_RETURN);
            else if (name == "esc") sendKey(sim, VK_ESCAPE);
            else if (name == "tab") sendKey(sim, VK_TAB);
            else if (name == "left") sendKey(sim, VK_LEFT);
            else if (name == "rparen") sendKey(sim, '0', true);   // Shift+0
            else if (name == "bang") sendKey(sim, '1', true);     // Shift+1
            i = end + 1;
        } else if (c >= 'a' && c <= 'z') {
            sendKey(sim, (Uint16)(c - 'a' + 'A'));
            i++;
        } else if (c >= 'A' && c <= 'Z') {
            sendKey(sim, (Uint16)c, true);
            i++;
        } else if (c >= '0' && c <= '9') {
            sendKey(sim, (Uint16)c);
            i++;
        } else {
            i++;
        }
    }
}

// ---------------------------------------------------------------------------
// Test runner
// ---------------------------------------------------------------------------
struct TestCase {
    const char* name;
    const char* issue;
    Options opt;
    const char* keys;
    const char* expected; // UTF-8
};

static std::u16string utf8ToU16(const char* s) {
    std::wstring w = utf8ToWideString(s);
    return std::u16string(w.begin(), w.end());
}

static std::string u16ToUtf8(const std::u16string& s) {
    return wideStringToUtf8(std::wstring(s.begin(), s.end()));
}

int main(int argc, char** argv) {
    SetConsoleOutputCP(CP_UTF8);
    const char* filter = argc > 1 ? argv[1] : nullptr;

    const Options telexDefault;               // Telex, spelling+restore on
    Options vni; vni.inputType = vVNI;
    Options noSpell; noSpell.spelling = 0; noSpell.restoreWrong = 0;
    Options modernFlag; modernFlag.modern = 1;          // vUseModernOrthography = 1 -> oà/uỷ style
    Options modernNoSpell = noSpell; modernNoSpell.modern = 1;

    std::vector<TestCase> tests = {
        // ---------------- Issue #344 - bug 1: Backspace + restore-if-invalid ----------------
        {"#344.1a restore after Backspace (chuws)", "#344", telexDefault,
         "chuws<ajk_", "chajk "},
        {"#344.1b restore after Backspace (dduwowcj)", "#344", telexDefault,
         "dduwowcj<<k_", "dduwk "},
        {"#344.1c restore after Backspace (dduowcj, uo+w)", "#344", telexDefault,
         "dduowcj<<k_", "dduwk "},
        {"#344.1d restore after Backspace then break key", "#344", telexDefault,
         "chuws<ajk{dquote}", "chajk\""},
        {"#344.1e restore on comma", "#344", telexDefault,
         "vieetk{comma}", "vieetk,"},
        {"#344.1f restore with multi-key chars intact", "#344", telexDefault,
         "dduwowcj<<kk_", "dduwkk "},

        // ---------------- Issue #344 - bug 2: mark position with repeated vowels ----------------
        {"#344.2a dduf+uu", "#344", noSpell, "ddufuu_", "đùuu "},
        {"#344.2b mayf+y", "#344", noSpell, "mayfy_", "màyy "},
        {"#344.2c gif+ii", "#344", noSpell, "gifii_", "gìii "},
        {"#344.2d xooong keeps oo rule", "#344", noSpell, "xooong_", "xoong "},
        {"#344.2e booong keeps oo rule", "#344", noSpell, "booong_", "boong "},
        {"#344.2f xooongf keeps oo mark rule", "#344", noSpell, "xooongf_", "xoòng "},
        {"#344.2g dduf+u", "#344", noSpell, "ddufu_", "đùu "},
        {"#344.2h new-style mark: dduf+uu", "#344", modernNoSpell, "ddufuu_", "đùuu "},
        {"#344.2i new-style mark: mayf+y", "#344", modernNoSpell, "mayfy_", "màyy "},
        {"#344.2j hoa + repeated", "#344", noSpell, "hoafaa_", "hòaa "},
        {"#344.2k gif+iii", "#344", noSpell, "gifiii_", "gìiii "},

        // ---------------- Issue #344 - bug 3: VNI digits that cannot apply ----------------
        {"#344.3a VNI d9ot+87", "#344", vni, "d9ot87", "đot87"},
        {"#344.3b VNI a8n+76", "#344", vni, "a8n76", "ăn76"},
        {"#344.3c VNI pho6i+87", "#344", vni, "pho6i87", "phôi87"},
        {"#344.3d VNI o87", "#344", vni, "o87", "o87"},
        {"#344.3e VNI a76", "#344", vni, "a76", "a76"},
        {"#344.3f VNI a71", "#344", vni, "a71", "a71"},
        {"#344.3g VNI regular words", "#344", vni, "pho7i_", "phơi "},
        {"#344.3h VNI regular words", "#344", vni, "an6_", "ân "},
        {"#344.3i VNI regular words", "#344", vni, "d9o7t_", "đơt "},
        {"#344.3j VNI regular words", "#344", vni, "thuong7_", "thương "},
        {"#344.3k VNI regular words", "#344", vni, "tuoi7_", "tươi "},
        {"#344.3l VNI regular words", "#344", vni, "nguoi72_", "người "},
        {"#344.3m VNI regular words", "#344", vni, "hoan8_", "hoăn "},
        {"#344.3n VNI regular words", "#344", vni, "vie6t5_", "việt "},
        {"#344.3o VNI regular words", "#344", vni, "thua7_", "thưa "},
        {"#344.3p VNI regular words", "#344", vni, "cua7_", "cưa "},

        // ---------------- Issue #344 - bug 4: punctuation VK mapping ----------------
        {"#344.4a restore quote", "#344", telexDefault, "vieetk{dquote}", "vieetk\""},
        {"#344.4b restore quote 2", "#344", telexDefault, "dduufu{dquote}", "dduufu\""},
        {"#344.4c restore single quote", "#344", telexDefault, "vieetk{quote}", "vieetk'"},
        {"#344.4d restore backslash", "#344", telexDefault, "vieetk{backslash}", "vieetk\\"},
        {"#344.4e restore backtick", "#344", telexDefault, "vieetk{backtick}", "vieetk`"},
        {"#344.4f typing single quote", "#344", telexDefault, "{quote}a{quote}_", "'a' "},
        {"#344.4g typing backslash", "#344", telexDefault, "a{backslash}_", "a\\ "},
        {"#344.4h typing backtick", "#344", telexDefault, "{backtick}a_", "`a "},
        {"#344.4i typing pipe", "#344", telexDefault, "a{pipe}_", "a| "},
        {"#344.4j typing tilde", "#344", telexDefault, "a{tilde}_", "a~ "},

        // ---------------- Issue #344 - bug 5/6 related: engine-level caps handling ----------------
        {"#344.5a caps lock + VNI mark", "#344", vni, "PHONG3_", "PHỎNG "},
        {"#344.5b caps lock + shift symbol after word", "#344", vni, "PHONG3{rparen}", "PHỎNG)"},
        {"#344.6a caps lock + shift + 0 is symbol", "#344", vni, "PHONG3{rparen}{bang}", "PHỎNG)!"},

        // ---------------- Regressions: basic Telex ----------------
        {"reg telex basic", "reg", telexDefault, "tieengs_vieetj_", "tiếng việt "},
        {"reg telex dd", "reg", telexDefault, "dduowngf_", "đường "},
        {"reg telex uwow", "reg", telexDefault, "dduwowcj_", "được "},
        {"reg telex uo+w", "reg", telexDefault, "dduowcj_", "được "},
        {"reg telex aa", "reg", telexDefault, "casc_banj_", "các bạn "},
        {"reg telex d toggling", "reg", telexDefault, "ddd_", "dd "},
        {"reg telex mark toggle", "reg", telexDefault, "asst_", "ast "},
        {"reg telex w alone", "reg", telexDefault, "w_", "ư "},
        {"reg telex ww", "reg", telexDefault, "ww_", "w "},
        {"reg telex aww", "reg", telexDefault, "aww_", "aw "},
        {"reg telex aw", "reg", telexDefault, "aw_", "ă "},
        {"reg telex bracket", "reg", telexDefault, "{lbracket}_", "ơ "},
        {"reg telex rbracket", "reg", telexDefault, "{rbracket}_", "ư "},
        {"reg telex uo+ws mark", "reg", telexDefault, "tuowngs_", "tướng "},
        {"reg telex thuong", "reg", telexDefault, "thuowng_", "thương "},
        {"reg telex qu", "reg", telexDefault, "quas_", "quá "},
        {"reg telex gi", "reg", telexDefault, "gif_", "gì "},
        {"reg telex khong", "reg", telexDefault, "khoong_", "không "},
        {"reg telex uppercase", "reg", telexDefault, "Vieetj_Nam_", "Việt Nam "},
        {"reg telex restore invalid", "reg", telexDefault, "vieetk_", "vieetk "},
        {"reg telex backspace valid rhyme", "reg", telexDefault, "vieetk<_", "viêt "},
        {"reg telex backspace plain", "reg", telexDefault, "xin_chaof_<<<", "xin ch"},
        {"reg telex sentence", "reg", telexDefault, "Tooi_laf_nguwowif_Vieetj_Nam{dot}_", "Tôi là người Việt Nam. "},
        {"reg telex mark placement", "reg", telexDefault, "hoaf_", "hòa "},
        {"reg telex old-style mark (flag=1)", "reg", modernFlag, "hoaf_", "hoà "},
        {"reg telex mark placement uy", "reg", telexDefault, "thuyr_", "thủy "},
        {"reg telex old-style uy (flag=1)", "reg", modernFlag, "thuyr_", "thuỷ "},
        {"reg telex toans", "reg", telexDefault, "toans_", "toán "},
        {"reg english keys untouched", "reg", telexDefault, "hello_world_", "hello world "},
        {"reg numbers", "reg", telexDefault, "abc123_", "abc123 "},
        {"reg backspace after space", "reg", telexDefault, "nha_<t_", "nhat "},
        {"reg backspace mid sentence", "reg", telexDefault, "xin_chaof_<", "xin chào"},
        {"reg backspace redo tone key", "reg", telexDefault, "Vieetj<t_", "Việt "},
        {"reg backspace then invalid restores remaining keys", "reg", telexDefault, "Vieetj<k_", "Vieejk "},
        {"reg backspace then invalid restores remaining keys 2", "reg", telexDefault, "nguwowif<k_", "nguwowfk "},
        {"reg backspace then invalid restores remaining keys 3", "reg", telexDefault, "dduowngf<<k_", "dduowfk "},
        {"reg double backspace then retype", "reg", telexDefault, "dduowngf<g_", "đường "},
        {"reg backspace final consonant", "reg", telexDefault, "tieengs<_", "tiến "},
        {"reg backspace then invalid (uo+w)", "reg", telexDefault, "dduowcj<<kk_", "dduwkk "},
        {"reg uy with tone", "reg", telexDefault, "quys_", "quý "},
        {"reg uy with dot below", "reg", telexDefault, "thuyr_", "thủy "},
        {"reg nguyen", "reg", telexDefault, "nguyeenx_", "nguyễn "},
        {"reg tieu", "reg", telexDefault, "tuowis_", "tưới "},
        {"reg backspace after grammar-repositioned mark", "reg", telexDefault, "ddufu<k_", "ddufk "},
        {"reg backspace keeps original key order (toans)", "reg", telexDefault, "toans<k_", "toask "},
    };

    if (argc > 2) {
        // Ad-hoc probe: engine_sim.exe - "<keys>" [telex|vni] [spelling:0|1]
        resetEngine(Options());
        if (argc > 3 && std::string(argv[3]) == "vni") vInputType = vVNI;
        if (argc > 4 && std::string(argv[4]) == "0") { vCheckSpelling = 0; vRestoreIfWrongSpelling = 0; }
        Sim sim;
        type(sim, argv[2]);
        printf("%s\n", u16ToUtf8(sim.screen).c_str());
        return 0;
    }

    int pass = 0, fail = 0;
    for (const auto& t : tests) {
        if (filter && strstr(t.name, filter) == nullptr) continue;
        resetEngine(t.opt);
        Sim sim;
        if (filter && getenv("SIM_DEBUG")) printf("== %s\n", t.name);
        type(sim, t.keys);
        std::u16string expected = utf8ToU16(t.expected);
        bool ok = (sim.screen == expected);
        if (ok) {
            pass++;
        } else {
            fail++;
            printf("FAIL [%s] %s\n", t.issue, t.name);
            printf("     keys    : %s\n", t.keys);
            printf("     expected: %s\n", t.expected);
            printf("     actual  : %s\n", u16ToUtf8(sim.screen).c_str());
        }
    }
    printf("\n%d passed, %d failed, %d total\n", pass, fail, pass + fail);
    return fail == 0 ? 0 : 1;
}
