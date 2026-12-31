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
#pragma once
// Pure key-handling rules for the Windows keyboard hook. No global state, so
// they can be unit-tested (tests/key_rules_test).

#ifndef OPENKEY_MASK_DEFINED
#define OPENKEY_MASK_DEFINED
#define MASK_SHIFT			0x01
#define MASK_CONTROL			0x02
#define MASK_ALT			0x04
#define MASK_CAPITAL			0x08
#define MASK_NUMLOCK			0x10
#define MASK_WIN			0x20
#define MASK_SCROLL			0x40
#endif

// Caps Lock only capitalises letters. Applying it to digits/symbols made the
// engine receive the wrong character when Shift is also held (Shift+0 -> ')'
// was seen as '0', which in VNI removes the tone mark).
static inline bool isUpperCaseKey(const unsigned short vkCode, const unsigned int flags) {
	const bool shift = (flags & MASK_SHIFT) != 0;
	const bool caps = (flags & MASK_CAPITAL) != 0;
	if (vkCode >= 'A' && vkCode <= 'Z')
		return shift != caps; // Shift + Caps Lock gives a lower-case letter
	return shift;
}

// capsStatus as expected by the engine: 0 = normal, 1 = Shift, 2 = Caps Lock.
static inline unsigned char engineCapsStatus(const unsigned short vkCode, const unsigned int flags) {
	const bool shift = (flags & MASK_SHIFT) != 0;
	const bool caps = (flags & MASK_CAPITAL) != 0;
	if (vkCode >= 'A' && vkCode <= 'Z') {
		if (shift && caps) return 0;
		if (shift) return 1;
		return caps ? 2 : 0;
	}
	return shift ? 1 : 0; // Caps Lock has no effect on digits/symbols
}

// Non-text keys (function keys, media keys, numpad keys, ...) must never be
// fed to the engine: their virtual key code would be inserted into the current
// word and make it invalid. They simply end the current word.
static inline bool isNonTextKey(const unsigned short vkCode) {
	if (vkCode >= 0x70 && vkCode <= 0x87) return true; // VK_F1..VK_F24
	if (vkCode >= 0x60 && vkCode <= 0x6F) return true; // VK_NUMPAD0..VK_DIVIDE
	switch (vkCode) {
	case 0x03: // VK_CANCEL
	case 0x0C: // VK_CLEAR
	case 0x13: // VK_PAUSE
	case 0x5D: // VK_APPS
	case 0x5F: // VK_SLEEP
	case 0xA6: // VK_BROWSER_BACK
	case 0xA7: // VK_BROWSER_FORWARD
	case 0xA8: // VK_BROWSER_REFRESH
	case 0xA9: // VK_BROWSER_STOP
	case 0xAA: // VK_BROWSER_SEARCH
	case 0xAB: // VK_BROWSER_FAVORITES
	case 0xAC: // VK_BROWSER_HOME
	case 0xAD: // VK_VOLUME_MUTE
	case 0xAE: // VK_VOLUME_DOWN
	case 0xAF: // VK_VOLUME_UP
	case 0xB0: // VK_MEDIA_NEXT_TRACK
	case 0xB1: // VK_MEDIA_PREV_TRACK
	case 0xB2: // VK_MEDIA_STOP
	case 0xB3: // VK_MEDIA_PLAY_PAUSE
	case 0xB4: // VK_LAUNCH_MAIL
	case 0xB5: // VK_LAUNCH_MEDIA_SELECT
	case 0xB6: // VK_LAUNCH_APP1
	case 0xB7: // VK_LAUNCH_APP2
	case 0xFA: // VK_PLAY
	case 0xFB: // VK_ZOOM
	case 0xFE: // VK_OEM_CLEAR
		return true;
	}
	return false;
}
