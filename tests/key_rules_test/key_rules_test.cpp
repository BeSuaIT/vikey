// Unit tests for the pure key rules used by the Windows keyboard hook.
// Covers issue #344 bugs 5 & 6: Caps Lock must not affect digits/symbols and
// non-text keys must not be sent to the engine.
//
// Build & run: tests\key_rules_test\run.bat

#include <windows.h>
#include <cstdio>

#include "../../Sources/OpenKey/win32/OpenKey/OpenKey/OpenKeyKeyRules.h"

static int failures = 0;
static int checks = 0;

static void check(const char* name, bool ok) {
	checks++;
	if (!ok) {
		failures++;
		printf("FAIL %s\n", name);
	}
}

int main() {
	// engineCapsStatus: letters
	check("letter, no modifier -> 0", engineCapsStatus('A', 0) == 0);
	check("letter, Shift -> 1", engineCapsStatus('A', MASK_SHIFT) == 1);
	check("letter, Caps Lock -> 2", engineCapsStatus('A', MASK_CAPITAL) == 2);
	check("letter, Shift+Caps Lock -> 0", engineCapsStatus('A', MASK_SHIFT | MASK_CAPITAL) == 0);

	// engineCapsStatus: digits/symbols - Caps Lock must be ignored
	check("digit, no modifier -> 0", engineCapsStatus('3', 0) == 0);
	check("digit, Caps Lock -> 0", engineCapsStatus('3', MASK_CAPITAL) == 0);
	check("digit, Shift -> 1", engineCapsStatus('0', MASK_SHIFT) == 1);
	check("digit, Shift+Caps Lock -> 1 (Shift+0 is still ')')", engineCapsStatus('0', MASK_SHIFT | MASK_CAPITAL) == 1);
	check("punctuation, Caps Lock -> 0", engineCapsStatus(VK_OEM_7, MASK_CAPITAL) == 0);
	check("punctuation, Shift+Caps Lock -> 1", engineCapsStatus(VK_OEM_7, MASK_SHIFT | MASK_CAPITAL) == 1);

	// isUpperCaseKey: what character the key really produces
	check("A + Caps -> uppercase", isUpperCaseKey('A', MASK_CAPITAL) == true);
	check("A + Caps + Shift -> lowercase", isUpperCaseKey('A', MASK_CAPITAL | MASK_SHIFT) == false);
	check("A + Shift -> uppercase", isUpperCaseKey('A', MASK_SHIFT) == true);
	check("A -> lowercase", isUpperCaseKey('A', 0) == false);
	check("3 + Caps -> not uppercase (still '3')", isUpperCaseKey('3', MASK_CAPITAL) == false);
	check("0 + Caps -> not uppercase (still '0')", isUpperCaseKey('0', MASK_CAPITAL) == false);
	check("0 + Caps + Shift -> uppercase ('(')", isUpperCaseKey('0', MASK_CAPITAL | MASK_SHIFT) == true);
	check("quote + Caps -> not uppercase", isUpperCaseKey(VK_OEM_7, MASK_CAPITAL) == false);
	check("quote + Shift -> uppercase ('\"')", isUpperCaseKey(VK_OEM_7, MASK_SHIFT) == true);

	// isNonTextKey
	check("F1", isNonTextKey(VK_F1));
	check("F12", isNonTextKey(VK_F12));
	check("F24", isNonTextKey(VK_F24));
	check("numpad 5", isNonTextKey(VK_NUMPAD5));
	check("numpad divide", isNonTextKey(VK_DIVIDE));
	check("media play/pause", isNonTextKey(VK_MEDIA_PLAY_PAUSE));
	check("volume up", isNonTextKey(VK_VOLUME_UP));
	check("browser back", isNonTextKey(VK_BROWSER_BACK));
	check("apps key", isNonTextKey(VK_APPS));
	check("pause", isNonTextKey(VK_PAUSE));
	check("letter is text", !isNonTextKey('A'));
	check("digit is text", !isNonTextKey('5'));
	check("space is text", !isNonTextKey(VK_SPACE));
	check("backspace is text", !isNonTextKey(VK_BACK));
	check("enter is text", !isNonTextKey(VK_RETURN));
	check("tab is text", !isNonTextKey(VK_TAB));
	check("escape is text", !isNonTextKey(VK_ESCAPE));
	check("arrow key is text/editing", !isNonTextKey(VK_LEFT));
	check("quote is text", !isNonTextKey(VK_OEM_7));
	check("caps lock handled separately", !isNonTextKey(VK_CAPITAL));

	if (failures == 0)
		printf("All %d key rule checks passed.\n", checks);
	else
		printf("%d of %d key rule checks FAILED.\n", failures, checks);
	return failures == 0 ? 0 : 1;
}
