# ViKey Change Log (kế thừa OpenKey)

## ViKey 2.5.1 (02/01/2027)

### Sửa lỗi & tối ưu
- **Shortcut Desktop**: thêm `OpenKeyManager::removeDesktopShortcut()` và `updateDesktopShortcut(bool)`; bỏ tích "Tạo biểu tượng ngoài Desktop" sẽ xóa `ViKey.lnk` (và `OpenKey.lnk` legacy), tích sẽ tạo lại. Tạo/xóa qua worker thread + hàng đợi nên không chặn UI (lần đầu tạo shortcut không còn ~80ms).
- **English Interface tức thì**:
  - Cửa sổ chính đặt `WS_EX_COMPOSITED`; `redrawAll()` chỉ invalidate bất đồng bộ (`RDW_INVALIDATE | RDW_NOERASE | RDW_ALLCHILDREN`, bỏ `RDW_UPDATENOW`/`RDW_ERASE`).
  - `I18n` tách `localizeWindowOnly` / `localizeChildren` / `localizeDialog`; trang đang xem dịch ngay, 2 trang ẩn đánh dấu `pageStale` và dịch khi `selectTab` (giảm số control phải đổi từ 49 xuống ~27).
  - `UIStyle` thêm cache caption nút (`setControlText`) để nút/checkbox tự vẽ đổi chữ không cần `SetWindowText`; `WM_SETTEXT` từ code khác sẽ xóa cache để text native thắng.
  - Tổng thời gian xử lý click English Interface giảm từ ~80ms xuống ~5-6ms.
- **Tray**: cache `HICON` theo (ngôn ngữ, kích thước, màu) trong `SystemTrayHelper`; `MainControlDialog` chỉ gọi `SystemTrayHelper::updateData()` cho các tùy chọn liên quan tray (ngôn ngữ, kiểm tra chính tả, gõ tắt, hotkey chuyển mã, tray icon, English Interface...).
- **Khởi động cùng Windows**: `runHiddenCommand` chạy trong thread phụ, không chờ `schtasks`; xóa task cũ gộp trong một lệnh `cmd /c ... & ...`; bật/tắt chỉ còn ~1ms, không treo UI/khởi động.
- **Kiểm tra cập nhật**: `checkUpdate` so sánh `major.minor.patch` từ `versionName` (2.5.0 đã có) để 2.5.1 được phát hiện.
- Bump 2.5.1 (mã Windows 132353), cập nhật README/RELEASES/CHANGELOG và tạo lại ảnh `store/screenshots/`.

## ViKey 2.5.0 (02/01/2027)

### Sửa lỗi & cải thiện
- **Tùy chỉnh Tray icon**: `TrayIconPainter` lấy alpha mask của `StatusViet.ico` / `StatusEng.ico` rồi tô lại theo màu người dùng chọn (không còn vẽ khung nền + viền + chữ). Icon tray dùng kích thước `SM_CXSMICON`. Màu mặc định mới: V `RGB(246,103,103)`, E `RGB(47,176,220)` (giống icon gốc); giá trị cũ trong Registry/`ViKey.ini` vẫn được đọc (ưu tiên màu viền cũ nếu có).
- **Hộp thoại Tùy chỉnh Tray icon**: rút gọn còn 2 lựa chọn màu (E / V) + nhãn "Màu biểu tượng"; bỏ 4 checkbox Màu tô / Màu viền; xem trước chữ trực tiếp trên nền hộp thoại; cập nhật chuỗi tiếng Anh (`Icon color`, `E icon color`, `V icon color`).
- **Thiết lập gõ tắt**: viết lại `MacroDialog` theo bố cục pixel (660×470) giống các hộp thoại khác; sửa `wrapField` thiếu `SWP_FRAMECHANGED` gây viền đôi quanh ô nhập/danh sách; thay `SysListView32` bằng `ListBox` owner-draw 2 cột (Từ gõ tắt / Nội dung đầy đủ) với dòng phân cách, màu theo theme, highlight dòng chọn; nút + Thêm / - Xóa / Nạp / Xuất / checkbox thẳng hàng; bỏ phần cột ListView cũ.
- **Kiểm tra cập nhật**: `OpenKeyManager::checkUpdate` so sánh phiên bản dạng `major.minor.patch` rồi mới fallback về `versionCode`.
- Cập nhật ảnh `store/screenshots/`, README, RELEASES, CHANGELOG; bump 2.5.0 (mã Windows 132352) để bản 2.4.0 nhận được cập nhật.

## ViKey 2.4.0 (02/01/2027)

### Có gì mới
- **Đổi tên file thực thi**: `ViKey64.exe`, `ViKey32.exe`, `ViKeyUpdate.exe` thay cho `OpenKey64.exe`, `OpenKey32.exe`, `OpenKeyUpdate.exe` (ProjectName/TargetName trong `OpenKey.vcxproj`, `OpenKeyUpdate.vcxproj`); cập nhật thông tin phiên bản file (`InternalName`, `OriginalFilename`).
- **English Interface**: thêm `vEnglishInterface` (mặc định 0) + module `I18n` (bảng dịch chuỗi giao diện Việt → Anh, dịch tooltip và nội dung điều khiển), checkbox **Giao diện tiếng Anh** trong tab Hệ thống. Bật/tắt áp dụng ngay cho cửa sổ chính, hộp thoại phụ, menu tray, thông báo, tiêu đề và tooltip; lưu vào Registry và `ViKey.ini`.
- **Tab Hệ thống**: bố cục lại 2 cột (6 mục mỗi cột) với checkbox English Interface ở cột trái và hàng "Chế độ màu" / "Trường hợp đặc biệt" gọn hơn.
- **Tray menu**: dịch toàn bộ mục menu, tooltip tray theo ngôn ngữ giao diện; "Bảng mã khác" giữ nguyên submenu.
- **Khởi động cùng Windows**: Run value / scheduled task đổi tên thành `ViKey`; tự xoá giá trị/tác vụ `OpenKey` cũ khi đăng ký để tránh chạy trùng.
- **Shortcut Desktop**: `ViKey.lnk` (mô tả "ViKey - Bộ gõ Tiếng Việt").
- **Cập nhật**: `ViKeyUpdate.exe` trỏ về `BeSuaIT/vikey/main/version.json`, tải `ViKey-<version>-Windows-x64|x86.zip`, thay `ViKey64.exe`/`ViKey32.exe`; các nơi gọi update thử `ViKeyUpdate.exe` trước rồi mới đến `OpenKeyUpdate.exe` (tương thích bản cũ).
- **Nhận diện ứng dụng của chính ViKey**: `isOwnExe` / `isOwnAppName` nhận cả tên mới `ViKey*` lẫn tên cũ `OpenKey*`; file tạm đổi thành `_ViKey.tempf` / `_ViKey.temp`.
- **Tương thích**: giữ nguyên khoá Registry `HKCU\Software\TuyenMai\OpenKey`, tên giá trị, class cửa sổ, `ViKey.ini`; không đổi định dạng dữ liệu.
- Cập nhật ảnh `store/screenshots/` cho bản 2.4.0 (thêm ảnh giao diện tiếng Anh).
- Cập nhật README, RELEASES, CHANGELOG, `version.json` (2.4.0, mã 132096), phiên bản file 2.4.0.0; test `startup_cmd_test` cập nhật theo tên tác vụ `ViKey`.

## ViKey 2.3.0 (01/01/2027)

### Giao diện
- Làm lại giao diện Windows theo phong cách phẳng, bo góc, đồng nhất giữa chế độ sáng và tối: font Segoe UI 9pt, thanh tab dạng viên thuốc, thẻ (card) bo góc, nút / khoá chọn / radio / nhóm tự vẽ có hiệu ứng hover và focus, ô nhập bo góc.
- Cửa sổ chính bố trí theo pixel tự tính theo DPI, căn lề và khoảng cách đều nhau; phần đầu gọn hơn, liên kết GitHub ở chân trang.
- Hộp thoại Giới thiệu được vẽ lại (thẻ bo góc, liên kết bấm được); hộp thoại Gõ tắt và Công cụ chuyển mã dùng chung phong cách và hỗ trợ chế độ tối.
- Chuyển đổi sáng/tối áp dụng ngay cho toàn bộ cửa sổ; các hộp thoại phụ cũng theo chế độ tối.
- Ô chọn Bảng mã / Kiểu gõ kéo dài gần tới hai nút Đóng / Thoát; hai nút này cùng hàng và cùng chiều cao với ô chọn.
- Tab **Hệ thống** làm lại theo bố cục EVKey: Chạy với quyền Admin, Khởi động cùng Windows, Hiện cửa sổ cài đặt khi khởi động, Tạo biểu tượng Desktop, Chế độ màu (Theo hệ thống / Sáng / Tối), các tuỳ chọn Metro/Chromium/Clipboard/icon hiện đại, Loại trừ ứng dụng tự động, nút **Trường hợp đặc biệt** và mục Cập nhật (Kiểm tra cập nhật lúc khởi động + nút Kiểm tra cập nhật).
- Bỏ tab "Loại trừ" riêng; chuyển thành cửa sổ **Trường hợp đặc biệt** mở từ nút ba chấm (⋯) trong tab Hệ thống: chọn ứng dụng đang mở / chọn tệp .exe, đặt Tiếng Việt (Mặc định / Luôn Tắt / Luôn Bật), Bảng mã, Kiểu gõ, Cơ chế (Mặc định / Clipboard / Gửi phím), bảng danh sách có biểu tượng ứng dụng và nút Thêm / Xóa.
- Engine áp dụng quy tắc "Trường hợp đặc biệt" khi chuyển ứng dụng và khôi phục thiết lập trước đó khi rời ứng dụng; tương thích và tự chuyển đổi danh sách loại trừ ứng dụng cũ (`excludedApps` → `specialCases`).
- Chế độ màu "Theo hệ thống" tự đọc thiết lập Sáng/Tối của Windows.
- Bổ sung bảng mã: **VISCII, VPS, BK HCM 1, BK HCM 2, Vietware X, Vietware F** (dùng được khi gõ, chuyển mã, menu tray và Trường hợp đặc biệt) và kiểu gõ **Telex đơn giản**, **Telex đơn giản 2**.
- Vòng focus của checkbox/radio chuyển sang bao quanh ô tick (đồng bộ với mọi nút, kể cả "Kêu Beep").
- Loại bỏ checkbox trùng "Tự ghi nhớ chế độ Việt/Anh theo ứng dụng" ở tab Cơ bản; chuyển "Tự ghi nhớ bảng mã theo ứng dụng" sang tab Hệ thống.
- Tab Hệ thống có checkbox bật/tắt **Trường hợp đặc biệt**; khi tắt, hai tuỳ chọn "Loại trừ ứng dụng tự động" và "Tự ghi nhớ bảng mã theo ứng dụng" bị làm mờ. Khi bật: tự động thêm ứng dụng đang dùng vào danh sách Trường hợp đặc biệt (Luôn Tắt) lúc chuyển sang tiếng Anh; đổi Bảng mã trong ứng dụng sẽ tự lưu bảng mã đó thành một trường hợp đặc biệt cho ứng dụng vừa dùng.
- Cửa sổ Trường hợp đặc biệt: danh sách chọn ứng dụng liệt kê đầy đủ tiến trình đang chạy kèm biểu tượng, tên mô tả và tên tệp .exe, có thanh cuộn; nút hồng tâm hoạt động theo kiểu kéo thả lên cửa sổ cần chọn (có khung highlight viền xanh).
- Các chuỗi hiển thị "OpenKey" đổi thành "ViKey" (giữ nguyên hộp thoại Giới thiệu); liên kết github ở chân trang màu xanh accent.
- Thay "Dùng biểu tượng hiện đại (Windows 10)" bằng **Tùy chỉnh Tray icon** kèm nút bút chì mở cửa sổ chọn màu nền / màu viền cho biểu tượng V và E, xem trước và cập nhật tray icon ngay lập tức.
- Menu dropdown: cuộn được bằng con lăn chuột (3 dòng mỗi nấc), kéo được thanh cuộn bên phải, bấm thanh cuộn để lật trang, phím PageUp/PageDown/Home/End; áp dụng cho mọi dropdown (Bảng mã, Kiểu gõ, chọn ứng dụng…).
- Chọn cửa sổ bằng nút hồng tâm: giữ chuột kéo lên cửa sổ cần chọn sẽ hiện khung viền xanh dày bao quanh cửa sổ đó; thả chuột để chọn (hoặc bấm nút rồi bấm vào cửa sổ, chuột phải/Esc để huỷ).
- Tab Hệ thống: sắp xếp lại thành 2 cột cân đối (mỗi cột 5 checkbox), hàng cuối cùng gồm "Chế độ màu" (trái) và "Trường hợp đặc biệt" (phải) thẳng hàng.
- **ViKey.ini** cạnh file thực thi: tự động lưu toàn bộ cài đặt (ngôn ngữ, bảng mã, kiểu gõ, phím tắt, gõ tắt, trường hợp đặc biệt, màu tray icon…) mỗi khi thay đổi; khi khởi động nếu có file này sẽ ưu tiên đọc từ đó, giúp sao chép/mang cấu hình sang nơi khác.
- Thay combobox mặc định bằng điều khiển dropdown tự vẽ: ô chọn bo góc, mũi tên nét mảnh, menu xổ xuống bo góc đồng bộ ở cả chế độ sáng/tối, có trạng thái hover, dấu tích mục đang chọn, hỗ trợ bàn phím và cuộn chuột.
- Các ô nhập liệu (phím tắt, gõ tắt, chuyển mã...) được bo góc và đổi viền accent khi focus; danh sách gõ tắt, danh sách loại trừ cũng dùng khung bo góc thống nhất.

### Sửa lỗi
- Khôi phục hộp thoại "Thiết lập gõ tắt" và "Công cụ chuyển mã" bị thiếu trong bản 2.2.0 (bấm nút không mở được).
- Sửa trùng ID điều khiển giữa "Tự ghi nhớ bảng mã theo ứng dụng" / "Gõ nhanh (cc=ch,...)" và "Tạm tắt OpenKey bằng phím Alt" / "Gõ tắt phụ âm đầu: f→ph..." khiến một số tuỳ chọn không lưu đúng.
- Đóng cửa sổ bằng nút X không còn để lại con trỏ cửa sổ bị treo.

## ViKey 2.2.0 (31/12/2026)

### Có gì mới
- Giao diện Windows mới theo bố cục UniKey / EVKey: khối "Điều khiển" cố định ở trên (Bảng mã, Kiểu gõ, Chế độ gõ, Phím chuyển đang dùng), cột nút Đóng / Thoát bên phải, các tab **Cơ bản / Phím tắt / Hệ thống / Loại trừ**, hàng nút Mặc định / Giới thiệu / Hướng dẫn và liên kết GitHub ở dưới.
- Chế độ tối / sáng (Dark mode) trong tab Hệ thống (lưu ở `vDarkMode`).
- Loại trừ ứng dụng (tab Loại trừ): danh sách `.exe` luôn gõ tiếng Anh (thêm file, thêm ứng dụng đang mở, xóa) + tùy chọn tự động thêm khi chuyển sang tiếng Anh (`vAutoExcludeOnEnglish`); rời ứng dụng bị loại trừ sẽ khôi phục chế độ gõ trước đó.
- Mặc định mới: Unicode + Telex + phím chuyển **Ctrl + Shift** (`0xFE0009FE`).
- Tab **Phím tắt**: cấu hình phím chuyển Việt/Anh (Ctrl/Shift/Alt/Win + phím, Kêu Beep) và phím chuyển mã nhanh; nút mở nhanh Bảng gõ tắt / Công cụ chuyển mã.
- Tab **Cơ bản**: gom Tùy chọn khác + Gõ tắt và gõ nhanh; tab **Hệ thống**: Khởi động & hiển thị + Cập nhật.
- Hộp thoại Giới thiệu cập nhật thương hiệu ViKey; kiểm tra bản mới trỏ về `BeSuaIT/vikey/version.json`.

### Cải thiện
- Đổi tên "Loại trừ ứng dụng thông minh" → "Tự ghi nhớ chế độ Việt/Anh theo ứng dụng".
- Dòng "Phím chuyển" hiển thị tổ hợp hiện tại.

### Sửa lỗi
- Sửa giá trị mặc định phím chuyển bị sai (trước là Alt + Z / mã phím không hợp lệ).
- Sửa tiêu đề tab bị co hẹp khi có 4 tab.

## ViKey 2.1.0 (31/12/2026)

### Có gì mới
- Đổi tên dự án thành **ViKey** (fork cá nhân từ OpenKey, giấy phép GPLv3).
- Bộ test tự động: `tests/engine_sim` (91 test), `tests/startup_cmd_test`, `tests/key_rules_test`; CI `.github/workflows/engine-tests.yml`.
- Tài liệu: README, RELEASES, CHANGELOG.

### Cải thiện
- Engine: theo dõi phím nào thuộc ký tự nào để Backspace + khôi phục từ sai hoạt động đúng.
- Engine: giữ vị trí dấu khi gõ lặp nguyên âm (`đùuu`, `màyy`, `gìii`).
- Engine: VNI số 7/8 không áp dụng được thì lưu như ký tự thường.
- Windows: Caps Lock chỉ áp dụng cho chữ cái; phím không phải văn bản (F1–F12, media, numpad…) chỉ kết thúc từ hiện tại.
- Windows: đồng bộ modifier với trạng thái bàn phím thật để phím tắt không bị "kẹt" sau Win+L / UAC / cửa sổ Admin.
- Windows: đăng ký khởi động cùng Windows quote đường dẫn có dấu cách, hỗ trợ Unicode, không nháy cửa sổ console, không tạo entry trùng.

### Sửa lỗi
- Sửa ánh xạ VK cho `` ` ~ \ | ' " `` trong `engine/platforms/win32.h` (lỗi restore đổi ký tự).
- Sửa lỗi Backspace rồi khôi phục từ sai hồi sinh phím của ký tự đã xoá.
- Sửa lỗi dấu thanh nhảy sai khi gõ lặp nguyên âm (`đuùu` → `đùuu`, `maỳy` → `màyy`, `giìi` → `gìii`).
- Sửa lỗi VNI gõ số sau chữ bị nhảy chữ (`đoơt` → `đot87`).
- Sửa lỗi Caps Lock làm hỏng từ tiếp theo và Caps Lock + Shift làm mất dấu tiếng Việt.
- Sửa lỗi đọc `vRunAsAdmin` sau khi đăng ký khởi động trong `OpenKeyInit()`.

## OpenKey Change Log (bản gốc)

##### OpenKey for Linux: (in development)

##### Version 1.2 RC5: (26/08/2019)
- Sửa lỗi không gõ được chữ "quởn".
- Không kiểm tra chính tả khi sử dụng dấu "[ ] { }".

##### Version 1.2 RC4: (24/08/2019)
- Bảng gõ tắt tiện lợi hơn, thêm tính năng Sửa từ.
- Cải thiện khả năng bỏ dấu, tốc độ nhanh hơn.
- Tự phục hồi dấu câu khi xóa ký tự (chữ “tuỳa” xóa “a” sẽ thành “tùy”,… )
- Sửa lỗi không gõ được từ “quét” khi bật chức năng tự phục hồi phím.
- Sửa lỗi ư và ơ khi gõ font Palatino trong MS Word.
- Sửa lỗi bảng mã VNI khi xóa ký tự, không thể gõ tiếng việt tiếp.

##### Version 1.2 RC3: (16/08/2019)
- Không gõ được "dui9, duoi96".
- Không gõ được "tuyps".

##### Version 1.2 RC2: (15/08/2019)
- Sửa lỗi không gõ được d i e u 9 6.
- Sửa lỗi không gõ tắt được khi dùng chế độ tiếng Anh với từ bắt đầu bằng.
- Sửa lỗi tự nhảy dấu khi gõ sai.
- Thêm thông tin phiên bản trong bảng giới thiệu.

##### Version 1.2 RC1: (13/08/2019)
- Chuyển chế độ thông minh: Bạn đang dùng chế độ gõ Tiếng Việt trên ứng dụng A, bạn chuyển qua ứng dụng B trước đó bạn dùng chế độ gõ Tiếng Anh, OpenKey sẽ tự động chuyển qua chế độ gõ Tiếng Anh cho bạn, khi bạn quay lại ứng dụng A, OpenKey tất nhiên sẽ chuyển lại chế độ gõ tiếng Việt, rất cơ động.
- Viết Hoa chữ cái đầu câu: Khi gõ văn bản dài, đôi khi bạn quên ghi hoa chữ cái đầu câu khi kết thúc một câu hoặc khi xuống hàng, tính năng này sẽ tự ghi hoa chữ cái đầu câu cho bạn, thật tuyệt vời.
Khôi phục phím với từ sai: hỗ trợ thêm các dấu ngắt câu như dấu chấm, phẩy,...
Sửa vài lỗi nho nhỏ khác.

##### Version 1.1 RC: (12/08/2019)
- Chế độ “Gửi từng phím”: OpenKey bản mới (1.1) mặc định dùng kỹ thuật mới gửi dữ liệu 1 lần thay vì gửi nhiều lần cho chuỗi ký tự, nên nếu có ứng dụng nào không tương thích, hãy bật tính năng này lên, mặc định thì nên tắt vì kỹ thuật mới sẽ chạy nhanh hơn.
- Phục hồi phím với từ sai.
- Nâng cao khả năng check chính tả.
- Sửa lỗi thanh địa chỉ trình duyệt (on/off).
- Bỏ tính năng "cho phép bỏ dấu tự do".
- Gõ tắt: bao gồm bật/tắt, bảng soạn các từ gõ tắt, hỗ trợ ký tự bất kỳ, bảng mã bất kỳ. Khi soạn thảo các từ gõ tắt, bạn phải nhập ở bảng mã Unicode dựng sẵn.
- Gõ tắt ngay khi trong chế độ gõ tiếng Anh (on/off).
- Sửa lỗi trên một số phần mềm.

##### Version 1.0.20: (06/08/2019)
- Sửa lỗi phím tắt chuyển chế độ, phím tắt của ứng dụng khác vẫn hoạt động nếu bị trùng.
- Cho phép gõ “Đ” ngay sau phụ âm.
- Không hiện Icon trên thanh Dock mục recent app.
- Sửa lỗi “oăc” ra “ooạc” trong kiểu gõ VNI.
- Sửa vài lỗi nhỏ xíu khác.

##### Version 1.0.19: (04/08/2019)
- Sửa lỗi không gõ được chữ “gì” khi dùng bỏ dấu kiểu cũ.
- Sửa lỗi không gõ được Unicode tổ hợp trên ứng dụng Stickies.
- Sửa lỗi gõ các âm "oong, ooc".

##### Version 1.0.18: (01/08/2019)
- Không sử dụng w -> ư trong Simple Telex.
- Bật tắt kêu beep khi chuyển chế độ.
- Thêm phím chuyển Shift, giờ có thể sử dụng Ctrl + Shift hoặc Command + Shift.
- Sửa vài lỗi khác.
- Hỗ trợ cho macOS bản cũ.

##### Version 1.0.17: (31/07/2019)
- Add Simple Telex mode.
- Black/White icon on menu bar.
- Space and back key improved.
- Modern orthography.
- Custom switch key.
- Quick telex (cc=ch, gg=gi, kk=kh, nn=ng, qq=qu, pp=ph, tt=th).
- Support TextWrangler.

##### Version 1.0.14: (09/04/2019)
- Add case "uýt".
- Improve typing English in Vietnamese mode.

##### Version 1.0.11: (27/02/2019)
- Add case "chú thòong", "gòong".

##### Version 1.0.10: (26/02/2019)
- Fix case "duocd".

##### Version 1.0.9: (22/02/2019)
- Fix incorrect word when switch language without pressing Space key.

##### Version 1.0.8: (19/02/2019)
- Switch key: Control + Command + Space  --> Control + Z

##### Version 1.0.7: (15/02/2019)
- Fix case "duongd".
- Fix end consonant "t".

##### Version 1.0.6: (15/02/2019)
- Fix case "quatw".

##### Version 1.0.5: (13/02/2019)
- Spelling enhanced.
- Correct 1x menu icon.

##### Version 1.0.3: (11/02/2019)
- Fix auto correct on Chrome.

##### Version 1.0: (11/02/2019)
- First release.



# OpenKey lịch sử

##### Version 1.0.17: (31/07/2019)
- Thêm chế độ Simple Telex.
- Icon trắng đen trên menu bar.
- Lỡ bấm phím Space, xoá space vẫn có thể bỏ dấu.
- Bỏ dấu kiểu cũ/mới: òa, úy | oà, uý.
- Tuỳ chọn phím chuyển.
- Gõ nhanh (cc=ch, gg=gi, kk=kh, nn=ng, qq=qu, pp=ph, tt=th).
- Hỗ trợ TextWrangler.

##### Version 1.0.11: (27/02/2019)
- Thêm trường hợp "chú thòong", "gòong".

##### Version 1.0.10: (26/02/2019)
- Sửa lỗi "duocd".

##### Version 1.0.9: (22/02/2019)
- Sửa lỗi từ sai khi đổi chế độ mà không bấm phím Space.

##### Version 1.0.8: (19/02/2019)
- Phím chuyển: Control + Command + Space  --> Control + Z

##### Version 1.0.7: (15/02/2019)
- Sửa lỗi "duongd".
- Sửa lỗi phụ âm cuối "t".

##### Version 1.0.6: (15/02/2019)
- Sửa lỗi "quatw".

##### Version 1.0.5: (13/02/2019)
- Nâng cao chính tả.
- Sửa icon cho màn hình non-retina.

##### Version 1.0.3: (11/02/2019)
- Sửa lỗi thanh địa chỉ trên Chrome.

##### Version 1.0: (11/02/2019)
- Phát hành lần đầu.