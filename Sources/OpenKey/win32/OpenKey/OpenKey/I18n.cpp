/*----------------------------------------------------------
ViKey - Bộ gõ Tiếng Việt nguồn mở (fork từ OpenKey)

English Interface: Vietnamese UI strings are the source keys; tr() returns the
English text when vEnglishInterface is enabled. localizeText() can translate
in both directions so an open dialog can switch language live.
-----------------------------------------------------------*/
#include "I18n.h"
#include "BaseDialog.h"
#include "UIStyle.h"
#include <commctrl.h>

struct TrEntry {
	const wchar_t* vi;
	const wchar_t* en;
};

static const TrEntry kStrings[] = {
	// ---- main dialog: header ----
	{ L"ViKey %s - Bộ gõ Tiếng Việt", L"ViKey %s - Vietnamese Input Method" },
	{ L"Bảng mã:", L"Code table:" },
	{ L"Kiểu gõ:", L"Typing method:" },
	{ L"Chế độ gõ:", L"Input mode:" },
	{ L"Phím chuyển:", L"Switch key:" },
	{ L"Tiếng Việt", L"Vietnamese" },
	{ L"Tiếng Anh", L"English" },
	{ L"Đóng", L"Close" },
	{ L"Thoát", L"Exit" },
	{ L"Mặc định", L"Default" },
	{ L"Giới thiệu", L"About" },
	{ L"Hướng dẫn", L"Help" },
	{ L"(chưa đặt)", L"(not set)" },

	// ---- tabs ----
	{ L"Cơ bản", L"General" },
	{ L"Phím tắt", L"Hotkeys" },
	{ L"Hệ thống", L"System" },

	// ---- General tab ----
	{ L"Kiểm tra chính tả", L"Check spelling" },
	{ L"Tự khôi phục phím với từ sai", L"Restore keys on invalid words" },
	{ L"Tạm tắt chính tả bằng phím Ctrl", L"Pause spelling check with Ctrl" },
	{ L"Đặt dấu oà, uý (thay vì òa, úy)", L"Place marks: oà, uý (instead of òa, úy)" },
	{ L"Cho phép \"z w j f\" làm phụ âm đầu", L"Allow \"z w j f\" as initial consonants" },
	{ L"Viết hoa chữ cái đầu câu", L"Capitalize first letter of sentence" },
	{ L"Tạm tắt ViKey bằng phím Alt", L"Pause ViKey with Alt key" },
	{ L"Sửa lỗi gợi ý (trình duyệt, Excel)", L"Fix suggestion bugs (browsers, Excel)" },
	{ L"Cho phép gõ trong ngôn ngữ khác", L"Allow typing in other languages" },
	{ L"Gõ nhanh (cc=ch, gg=gi, nn=ng,...)", L"Quick typing (cc=ch, gg=gi, nn=ng,...)" },
	{ L"Cho phép gõ tắt", L"Enable macros" },
	{ L"Gõ tắt cả khi tắt gõ tiếng Việt", L"Use macros in English mode too" },
	{ L"Tự động viết hoa theo phím tắt", L"Auto-capitalize macro shortcuts" },
	{ L"Gõ tắt phụ âm đầu: f→ph, j→gi, w→qu", L"Initial shortcuts: f→ph, j→gi, w→qu" },
	{ L"Gõ tắt phụ âm cuối: g→ng, h→nh, k→ch", L"Final shortcuts: g→ng, h→nh, k→ch" },
	{ L"Bảng gõ tắt...", L"Macro table..." },

	// ---- Hotkeys tab ----
	{ L"Kêu Beep", L"Beep" },
	{ L"Bấm vào ô phím rồi nhấn phím muốn dùng. Backspace/Delete để bỏ phím.", L"Click a key box then press the desired key. Backspace/Delete clears it." },
	{ L"Tổ hợp phím dùng để chuyển mã nhanh văn bản đang chọn.", L"Hotkey for quick code conversion of the selected text." },
	{ L"Công cụ chuyển mã...", L"Code converter..." },
	{ L"Mở nhanh gõ tắt / chuyển mã.", L"Quick access to macros / code converter." },
	{ L"Bảng mã khác", L"Other code tables" },

	// ---- System tab ----
	{ L"Chạy với quyền Admin", L"Run as administrator" },
	{ L"Khởi động cùng Windows", L"Start with Windows" },
	{ L"Hiện cửa sổ cài đặt khi khởi động", L"Show settings on startup" },
	{ L"Tạo biểu tượng ngoài Desktop", L"Create desktop shortcut" },
	{ L"Chế độ màu:", L"Color mode:" },
	{ L"Tự ghi nhớ bảng mã theo ứng dụng", L"Remember code table per app" },
	{ L"Tùy chỉnh Tray icon", L"Customize tray icon" },
	{ L"Sửa lỗi trên Chromium (beta)", L"Fix Chromium bugs (beta)" },
	{ L"Hỗ trợ ứng dụng Metro", L"Support Metro apps" },
	{ L"Dùng Clipboard để gửi phím", L"Use clipboard to send keys" },
	{ L"Loại trừ ứng dụng tự động", L"Auto-exclude applications" },
	{ L"Trường hợp đặc biệt", L"Special cases" },
	{ L"Cập nhật", L"Updates" },
	{ L"Kiểm tra cập nhật lúc khởi động", L"Check for updates on startup" },
	{ L"Kiểm tra cập nhật", L"Check for updates" },
	{ L"Giao diện tiếng Anh", L"English Interface" },
	{ L"Theo hệ thống", L"Follow system" },
	{ L"Sáng", L"Light" },
	{ L"Tối", L"Dark" },

	// ---- tooltips (RC string table + runtime) ----
	{ L"Bật chế độ gõ Tiếng Việt", L"Turn on Vietnamese typing mode" },
	{ L"Bật chế độ gõ Tiếng Anh", L"Turn on English typing mode" },
	{ L"Chọn bảng mã cần gõ", L"Choose the code table to type with" },
	{ L"Chọn kiểu gõ quen thuộc của bạn", L"Choose your preferred typing method" },
	{ L"Bật tính năng gõ tắt", L"Enable macro shortcuts" },
	{ L"Thay thế cc=ch, gg=gi, kk=kh, nn=ng, qq=qu, pp=ph, tt=th", L"Replace cc=ch, gg=gi, kk=kh, nn=ng, qq=qu, pp=ph, tt=th" },
	{ L"Vẫn có thể gõ tắt khi bạn đang ở chế độ Tiếng Anh", L"Macros still work while in English mode" },
	{ L"Tự động chuyển qua chữ hoa. VD: định nghĩa \"ko = không\", nếu gõ \"KO\" sẽ thành \"KHÔNG\", gõ \"Ko\" sẽ thành Không", L"Automatically switch case. E.g. define \"ko = không\": typing \"KO\" gives \"KHÔNG\", \"Ko\" gives \"Không\"" },
	{ L"Thay thế nhanh các phụ âm đầu như f, j, w bằng ph, gi, qu.Ví dụ: fải→phải, jảng→giảng, wên→quên", L"Quickly replace initial consonants like f, j, w with ph, gi, qu. E.g. fải→phải, jảng→giảng, wên→quên" },
	{ L"Thay thế nhanh các phụ âm cuối như g, h, k bằng ng, nh, ch.Ví dụ: trươg→trương, nhah→nhanh, bák→bách", L"Quickly replace final consonants like g, h, k with ng, nh, ch. E.g. trươg→trương, nhah→nhanh, bák→bách" },
	{ L"Tính năng kiểm tra chính tả tương đối, hạn chế gõ sai từ, cải thiện việc gõ Tiếng Anh khi bật chế độ gõ Tiếng Việt", L"Relative spell checking: limits invalid words and improves English typing when Vietnamese mode is on" },
	{ L"Từ nào sai Tiếng Việt thì tự động phục hồi lại những phím đã gõ", L"Restore the typed keys automatically when a word is not valid Vietnamese" },
	{ L"Nếu có ứng dụng nào không thể gõ Tiếng Việt, hãy bật tính năng này lên. Bình thường thì không nên dùng tính năng này.", L"Turn this on if an app cannot receive Vietnamese input. Normally it should stay off." },
	{ L"Vẫn cho phép dùng các chữ z w f j làm phụ âm khi có bật tính năng kiểm tra chính tả", L"Allow z w f j as consonants when spell checking is on" },
	{ L"Tạm tắt kiểm tra chính tả khi gõ một từ nào đó như từ Đắk Lắk, Krông,... Kiểm tra chính tả sẽ phục hồi trở lại cho từ tiếp theo", L"Temporarily disable spell checking for a word such as Đắk Lắk, Krông,... Spell checking comes back for the next word" },
	{ L"Dùng biểu tượng đồng bộ với task bar của Windows 10", L"Use an icon that matches the Windows 10 taskbar" },
	{ L"Tự động viết hoa sau dấu chấm ngắt câu và sau khi xuống dòng", L"Automatically capitalize after a sentence-ending period and after a new line" },
	{ L"Bạn đang sử dụng Chrome và dùng chế độ gõ Tiếng Việt, bạn chuyển qua Command Prompt và chuyển chế độ gõ qua Tiếng Anh, ViKey sẽ tự ghi nhớ thao tác cho bạn, khi bạn chuyển về lại Chrome, ViKey sẽ tự chuyển sang chế độ Tiếng Việt, sau đó nếu lại quay lại Command Prompt, ViKey cũng sẽ tự đổi qua chế độ Tiếng Anh", L"When you type Vietnamese in Chrome, switch to Command Prompt and switch to English, ViKey remembers it: going back to Chrome switches to Vietnamese automatically, returning to Command Prompt switches to English again" },
	{ L"Hỗ trợ các ứng dụng Metro như Facebook Messenger, Instargram,...", L"Support Metro apps such as Facebook Messenger, Instagram,..." },
	{ L"Tự chạy ViKey khi khởi động Windows", L"Run ViKey automatically when Windows starts" },
	{ L"Hiện bảng điều khiển mỗi lần chạy ViKey", L"Show the control panel each time ViKey starts" },
	{ L"Tạo biểu tượng ViKey ở Desktop để có thể tìm thấy nhanh khi cần thiết", L"Create a ViKey shortcut on the Desktop for quick access" },
	{ L"Khởi động lại ViKey với quyền Admin để có thể gõ được tiếng Việt trong game, bạn sẽ được yêu cầu khởi động lại chương trình ViKey", L"Restart ViKey as administrator so Vietnamese can be typed in games; you will be asked to restart ViKey" },
	{ L"Kiểm tra bản mới mỗi lần khởi động ViKey", L"Check for a new version each time ViKey starts" },
	{ L"ViKey sẽ tự động ghi nhớ bạn đã dùng bảng mã nào cho ứng dụng nào, để lần sau khi chuyển qua ứng dụng đó, ViKey sẽ tự động chuyển sang bảng mã đó cho bạn. Rất thích hợp cho các ứng dụng kỹ thuật như Photoshop, CAD,...", L"ViKey remembers which code table you used for each application; next time you switch to that app, ViKey switches to that table automatically. Great for technical apps such as Photoshop, CAD,..." },
	{ L"Bằng cách bấm phím Alt, ViKey sẽ tạm ngừng hoạt động cho tới khi bạn gõ 1 từ mới.", L"Press the Alt key and ViKey pauses until you type a new word." },
	{ L"Cho phép gõ tiếng Việt với các ngôn ngữ ngoài tiếng Anh", L"Allow typing Vietnamese with languages other than English" },
	{ L"Bật phím Ctrl", L"Enable Ctrl key" },
	{ L"Bật phím Alt", L"Enable Alt key" },
	{ L"Bật phím Shift", L"Enable Shift key" },
	{ L"Bật phím Windows", L"Enable Windows key" },
	{ L"Nhập phím chuyển hoặc để trống", L"Enter a switch key or leave blank" },
	{ L"Kêu tiếng bíp mỗi khi chuyển chế độ gõ, không áp dụng với Loại trừ ứng dụng thông minh", L"Beep when switching input mode (not applied to smart app exclusion)" },
	{ L"Sửa lỗi bị đúp từ trên các trình duyệt Chromium bao gồm Google Chrome, Brave, Microsoft Edge. Tính năng này đang được thử nghiệm. Cần bật tính năng \"Sửa lỗi gợi ý\" để hỗ trợ tính năng này.", L"Fix doubled words on Chromium browsers including Google Chrome, Brave, Microsoft Edge. Experimental; requires \"Fix suggestion bugs\" to be enabled." },
	{ L"Bật biểu tượng tray tự vẽ theo màu bạn chọn (bấm nút bút chì để tùy chỉnh)", L"Use a custom-drawn tray icon with your colours (click the pencil button to customize)" },
	{ L"Tùy chỉnh màu nền & màu viền cho biểu tượng V / E ở khay hệ thống", L"Customize fill & border colours for the V / E tray icon" },
	{ L"Tự động thêm ứng dụng vào \"Trường hợp đặc biệt\" (luôn gõ tiếng Anh) khi bạn chuyển sang tiếng Anh, và bỏ khi chuyển lại tiếng Việt.", L"Automatically add apps to \"Special cases\" (always English) when switching to English, and remove them when switching back to Vietnamese." },
	{ L"Chế độ màu giao diện: theo Windows, luôn sáng hoặc luôn tối", L"UI colour mode: follow Windows, always light or always dark" },
	{ L"Cấu hình \"Trường hợp đặc biệt\" cho từng ứng dụng", L"Configure \"Special cases\" for each application" },
	{ L"Bật/tắt tính năng \"Trường hợp đặc biệt\" (quy tắc riêng cho từng ứng dụng)", L"Enable/disable \"Special cases\" (per-application rules)" },
	{ L"Khi đổi Bảng mã trong lúc dùng một ứng dụng, tự lưu bảng mã đó thành một trường hợp đặc biệt cho ứng dụng ấy", L"When changing the code table while using an app, save it as a special case for that app" },
	{ L"Chuyển giao diện ViKey sang tiếng Anh", L"Switch the ViKey interface to English" },

	// ---- typing methods / code tables ----
	{ L"Telex đơn giản", L"Simple Telex" },
	{ L"Telex đơn giản 2", L"Simple Telex 2" },
	{ L"Unicode tổ hợp", L"Unicode (decomposed)" },

	// ---- About dialog ----
	{ L"Giới thiệu ViKey", L"About ViKey" },
	{ L"Kiểm tra bản mới...", L"Check for updates..." },
	{ L"Bộ gõ Tiếng Việt nguồn mở cho Windows", L"Open-source Vietnamese input for Windows" },
	{ L"Phiên bản ", L"Version " },
	{ L"Trang chủ", L"Home" },
	{ L"Phiên bản mới", L"Releases" },
	{ L"Bản gốc", L"Original project" },
	{ L"ViKey có phiên bản mới (%s), bạn có muốn cập nhật không?", L"ViKey %s is available. Do you want to update now?" },
	{ L"Bạn đang dùng phiên bản mới nhất!", L"You are using the latest version!" },
	{ L"Bạn cần phải khởi động lại ViKey để kích hoạt chế độ Admin!\nBạn có muốn khởi động lại ViKey không?", L"ViKey needs to restart to enable Admin mode!\nDo you want to restart ViKey now?" },
	{ L"Bạn có chắc chắn muốn thiết lập lại cài đặt gốc?", L"Are you sure you want to reset to default settings?" },

	// ---- messages ----
	{ L"Chuyển mã thành công!\nKết quả đã được lưu trong Clipboard!", L"Conversion succeeded!\nThe result has been copied to the clipboard!" },
	{ L"Bấm vào đây để bật gõ Tiếng Việt", L"Click here to turn Vietnamese typing on" },
	{ L"Bấm vào đây để tắt gõ Tiếng Việt", L"Click here to turn Vietnamese typing off" },

	// ---- tray menu ----
	{ L"Bật Tiếng Việt", L"Enable Vietnamese" },
	{ L"Bật kiểm tra chính tả", L"Enable spell check" },
	{ L"Bật gõ tắt", L"Enable macros" },
	{ L"Kiểu gõ Telex", L"Telex typing" },
	{ L"Kiểu gõ VNI", L"VNI typing" },
	{ L"Kiểu gõ Telex đơn giản", L"Simple Telex typing" },
	{ L"Kiểu gõ Telex đơn giản 2", L"Simple Telex 2 typing" },
	{ L"Unicode dựng sẵn", L"Unicode (precomposed)" },
	{ L"Chuyển mã nhanh", L"Quick convert" },
	{ L"Cấu hình gõ tắt...", L"Macro settings..." },
	{ L"Bảng điều khiển...", L"Control panel..." },

	// ---- Special cases dialog ----
	{ L"Trường hợp đặc biệt - ViKey", L"Special Cases - ViKey" },
	{ L"Ứng dụng:", L"App:" },
	{ L"Tiếng Việt:", L"Vietnamese:" },
	{ L"Cơ chế:", L"Mechanism:" },
	{ L"+ Thêm", L"+ Add" },
	{ L"Xóa", L"Remove" },
	{ L"Chọn ứng dụng, thiết lập rồi bấm + Thêm.", L"Pick an app, configure it, then click + Add." },
	{ L"Ứng dụng", L"App" },
	{ L"Bảng mã", L"Code table" },
	{ L"Kiểu gõ", L"Typing method" },
	{ L"Cơ chế", L"Mechanism" },
	{ L"Luôn Tắt", L"Always Off" },
	{ L"Luôn Bật", L"Always On" },
	{ L"Gửi phím", L"Send keys" },
	{ L"Chọn ứng dụng", L"Select application" },
	{ L"Tải lại danh sách ứng dụng đang chạy", L"Reload running applications" },
	{ L"Chọn tệp .exe...", L"Choose an .exe file..." },
	{ L"Kéo từ nút này thả lên cửa sổ ứng dụng cần chọn (hoặc bấm rồi bấm vào cửa sổ)", L"Drag from this button onto the target window (or click it then click a window)" },
	{ L"Thêm mới hoặc cập nhật trường hợp đặc biệt", L"Add or update a special case" },
	{ L"Xóa trường hợp đang chọn", L"Remove the selected special case" },

	// ---- Tray icon dialog ----
	{ L"Tùy chỉnh Tray icon - ViKey", L"Customize Tray Icon - ViKey" },
	{ L"Màu tô", L"Fill color" },
	{ L"Màu viền", L"Border color" },
	{ L"Biểu tượng E", L"E icon" },
	{ L"Biểu tượng V", L"V icon" },
	{ L"Màu nền của biểu tượng E", L"Background color of the E icon" },
	{ L"Màu viền & chữ của biểu tượng E", L"Border & letter color of the E icon" },
	{ L"Màu nền của biểu tượng V", L"Background color of the V icon" },
	{ L"Màu viền & chữ của biểu tượng V", L"Border & letter color of the V icon" },
	{ L"Màu biểu tượng", L"Icon color" },
	{ L"Màu biểu tượng E", L"E icon color" },
	{ L"Màu biểu tượng V", L"V icon color" },

	// ---- Macro dialog ----
	{ L"Thiết lập gõ tắt - ViKey", L"Macro Settings - ViKey" },
	{ L"Từ gõ tắt", L"Shortcut" },
	{ L"Nội dung đầy đủ", L"Expanded text" },
	{ L"+ Sửa", L"+ Update" },
	{ L"- Xóa", L"- Remove" },
	{ L"Nạp từ file...", L"Import from file..." },
	{ L"Xuất ra file...", L"Export to file..." },
	{ L"Tự động đổi chữ hoa theo phím tắt", L"Auto-capitalize from shortcut" },
	{ L"Bạn hãy nhập từ cần gõ tắt!", L"Please enter a shortcut!" },
	{ L"Bạn hãy chọn từ cần xoá!", L"Please select a shortcut to delete!" },
	{ L"Bạn có muốn giữ lại dữ liệu hiện tại không?", L"Do you want to keep the current data?" },
	{ L"Dữ liệu gõ tắt", L"Macro data" },

	// ---- Convert tool dialog ----
	{ L"Công cụ chuyển mã - ViKey", L"Code Converter - ViKey" },
	{ L"Tùy chọn chung", L"General options" },
	{ L"Chuyển sang chữ HOA", L"Convert to UPPERCASE" },
	{ L"Chuyển sang chữ thường", L"Convert to lowercase" },
	{ L"Loại bỏ dấu câu", L"Remove punctuation" },
	{ L"Đặt chữ Hoa đầu câu", L"Capitalize sentences" },
	{ L"Đặt chữ Hoa Sau Mỗi Từ", L"Capitalize Each Word" },
	{ L"Thông báo khi chuyển xong", L"Notify when done" },
	{ L"Lựa chọn", L"Options" },
	{ L"Chuyển mã trong Clipboard", L"Convert text in clipboard" },
	{ L"Phím chuyển mã nhanh:", L"Quick convert hotkey:" },
	{ L"Bảng mã nguồn", L"Source code table" },
	{ L"Bảng mã đích", L"Target code table" },
	{ L"Đảo", L"Swap" },
	{ L"Chuyển mã", L"Convert" },
};

static const int kStringsCount = (int)(sizeof(kStrings) / sizeof(kStrings[0]));

const wchar_t* tr(const wchar_t* vi) {
	if (!vi || !vEnglishInterface) return vi;
	for (int i = 0; i < kStringsCount; i++) {
		if (wcscmp(kStrings[i].vi, vi) == 0) return kStrings[i].en;
	}
	return vi;
}

std::wstring tr(const std::wstring& vi) {
	if (!vEnglishInterface) return vi;
	for (int i = 0; i < kStringsCount; i++) {
		if (vi == kStrings[i].vi) return kStrings[i].en;
	}
	return vi;
}

const wchar_t* localizeText(const wchar_t* text) {
	if (!text || !text[0]) return text;
	if (vEnglishInterface) {
		for (int i = 0; i < kStringsCount; i++) {
			if (wcscmp(kStrings[i].vi, text) == 0) return kStrings[i].en;
		}
	} else {
		for (int i = 0; i < kStringsCount; i++) {
			if (wcscmp(kStrings[i].en, text) == 0) return kStrings[i].vi;
		}
	}
	return text;
}

static void localizeButtonOrStatic(HWND child) {
	wchar_t cls[32] = { 0 };
	GetClassNameW(child, cls, 32);
	const bool isButton = _wcsicmp(cls, L"Button") == 0;
	const bool isStatic = _wcsicmp(cls, L"Static") == 0;
	// Only controls with a built-in caption are translated. Edits, combo boxes
	// (ViKeyDropdown), list views and user data are left untouched.
	if (!isButton && !isStatic) return;
	wchar_t text[1024] = { 0 };
	GetWindowTextW(child, text, 1023);
	if (!text[0]) return;
	if (isButton) {
		// Skinned buttons are painted from UIStyle's caption cache, so there is
		// no need for a slow per-control WM_SETTEXT round-trip. The native text
		// stays the base Vietnamese label; map it to the current language.
		const wchar_t* loc = vEnglishInterface ? localizeText(text) : text;
		UIStyle::setControlText(child, loc);
		return;
	}
	const wchar_t* loc = localizeText(text);
	if (loc != text) SetWindowTextW(child, loc);
}

static BOOL CALLBACK localizeChildProc(HWND child, LPARAM) {
	localizeButtonOrStatic(child);
	return TRUE;
}

void localizeChildren(HWND parent) {
	if (!parent) return;
	for (HWND c = GetWindow(parent, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) {
		localizeButtonOrStatic(c);
	}
}

static void localizeCaption(HWND hDlg) {
	wchar_t caption[512] = { 0 };
	GetWindowTextW(hDlg, caption, 511);
	if (!caption[0]) return;
	const wchar_t* loc = localizeText(caption);
	if (loc != caption) SetWindowTextW(hDlg, loc);
}

void localizeWindowOnly(HWND hDlg) {
	if (!hDlg) return;
	localizeCaption(hDlg);
	localizeChildren(hDlg);
}

void localizeDialog(HWND hDlg) {
	if (!hDlg) return;
	localizeCaption(hDlg);
	EnumChildWindows(hDlg, localizeChildProc, 0);
	refreshAllTooltips();
}
