# ViKey Releases

## v2.5.1 — ViKey 2.5.1 – Shortcut Desktop đúng trạng thái & tối ưu phản hồi

**Ngày phát hành:** 02/01/2027 · **Tag:** `v2.5.1`

### Sửa lỗi & tối ưu
- **Tạo biểu tượng ngoài Desktop**: khi bỏ tích, shortcut `ViKey.lnk` trên Desktop được xóa (dọn luôn `OpenKey.lnk` cũ); tích thì tạo lại. Việc tạo/xóa chạy trên luồng nền có hàng đợi nên không treo UI.
- **English Interface tức thì**: chuyển ngôn ngữ không còn "reload" giao diện. Cửa sổ chính bật `WS_EX_COMPOSITED` để hiển thị một khung hình hoàn chỉnh; chỉ dịch trang đang xem (trang ẩn dịch khi chuyển tab); caption nút/checkbox đi qua bộ đệm chữ trong `UIStyle` thay vì gọi `SetWindowText` hàng loạt; cập nhật tray icon dùng cache.
- **Khởi động cùng Windows**: các lệnh `schtasks` được khởi chạy nền (không `WaitForSingleObject`), nên tích/bỏ tích trả về ngay và khởi động app không bị khựng.
- **Các tùy chọn khác** chỉ cập nhật tray icon khi thực sự liên quan (bỏ gọi thừa khi bật/tắt checkbox không ảnh hưởng tray), cảm giác bấm mượt và tức thì hơn.
- Kiểm tra cập nhật so sánh theo số phiên bản nên bản 2.5.0 nhận được 2.5.1.
- Ảnh chụp trong `store/screenshots/` được tạo lại với phiên bản 2.5.1.

**Bản đính kèm:** `ViKey-2.5.1-Windows-x64.zip`, `ViKey-2.5.1-Windows-x86.zip` (bên trong là `ViKey64.exe` hoặc `ViKey32.exe` và `ViKeyUpdate.exe`). macOS hiện build từ mã nguồn bằng Xcode.

## v2.5.0 — ViKey 2.5.0 – Tray icon dạng chữ & giao diện gõ tắt đồng bộ

**Ngày phát hành:** 02/01/2027 · **Tag:** `v2.5.0`

### Sửa lỗi & cải thiện
- **Tùy chỉnh Tray icon**: biểu tượng V / E được vẽ đúng dáng chữ đậm như `StatusViet.ico` / `StatusEng.ico` mặc định, nền trong suốt, tô theo màu người dùng chọn — không còn khung nền / viền bo quanh chữ. Hộp thoại rút gọn còn một lựa chọn **Màu biểu tượng** cho mỗi chữ E / V; màu mặc định là đỏ san hô cho V và xanh dương cho E (giống icon gốc), vẫn tương thích giá trị màu đã lưu của bản cũ.
- **Thiết lập gõ tắt**: làm lại bố cục theo pixel, đồng bộ với các hộp thoại khác — ô nhập và danh sách bo góc, bỏ viền đôi; danh sách gõ tắt chuyển sang owner-draw hai cột (Từ gõ tắt / Nội dung đầy đủ) có dòng phân cách và màu theo chủ đề sáng/tối; nút + Thêm / - Xóa thẳng hàng với ô nhập; bố cục chuẩn cả tiếng Việt lẫn tiếng Anh.
- **Kiểm tra cập nhật**: so sánh theo số phiên bản major.minor.patch thay vì mã cũ, các bản vá nhỏ được phát hiện đúng.
- Ảnh chụp trong `store/screenshots/` được cập nhật (Tùy chỉnh Tray icon & Thiết lập gõ tắt, thêm ảnh gõ tắt tiếng Việt).

**Bản đính kèm:** `ViKey-2.5.0-Windows-x64.zip`, `ViKey-2.5.0-Windows-x86.zip` (bên trong là `ViKey64.exe` hoặc `ViKey32.exe` và `ViKeyUpdate.exe`). macOS hiện build từ mã nguồn bằng Xcode.

## v2.4.0 — ViKey 2.4.0 – Tên file ViKey & English Interface

**Ngày phát hành:** 02/01/2027 · **Tag:** `v2.4.0`

### Có gì mới
- **Đổi tên file thực thi**: `ViKey64.exe`, `ViKey32.exe` (bản 64-bit / 32-bit) và `ViKeyUpdate.exe` thay cho các file `OpenKey…` trước đây. Khi cập nhật từ bản cũ, file cũ được thay thế; dữ liệu trong Registry (`HKCU\Software\TuyenMai\OpenKey`), `ViKey.ini`, gõ tắt và Trường hợp đặc biệt vẫn giữ nguyên.
- **English Interface**: thêm tùy chọn **Giao diện tiếng Anh / English Interface** trong tab **Hệ thống**. Bật lên là toàn bộ giao diện chuyển sang tiếng Anh ngay lập tức: cửa sổ chính, các tab, tooltip, hộp thoại Trường hợp đặc biệt / Tùy chỉnh Tray icon / Gõ tắt / Công cụ chuyển mã / Giới thiệu, menu khay hệ thống và các thông báo. Tắt lại trở về tiếng Việt. Thiết lập được lưu vào Registry (`vEnglishInterface`) và `ViKey.ini`.
- **Tab Hệ thống**: bố cục lại 2 cột cân đối — cột trái 6 mục (thêm "Giao diện tiếng Anh") cùng hàng "Chế độ màu", cột phải 6 mục cùng hàng "Trường hợp đặc biệt".
- **Khởi động cùng Windows**: giá trị Run và tác vụ Task Scheduler đổi tên thành `ViKey` (tự dọn mục `OpenKey` cũ); shortcut Desktop mới là `ViKey.lnk`.
- **Cập nhật tự động**: `ViKeyUpdate.exe` kiểm tra `version.json` của `BeSuaIT/vikey`, tải gói `ViKey-<phiên bản>-Windows-x64/x86.zip` và thay file `ViKey64.exe`/`ViKey32.exe`.
- Ảnh chụp giao diện trong `store/screenshots/` được cập nhật (tiếng Việt & tiếng Anh, sáng & tối).

**Bản đính kèm:** `ViKey-2.4.0-Windows-x64.zip`, `ViKey-2.4.0-Windows-x86.zip` (bên trong là `ViKey64.exe` hoặc `ViKey32.exe` và `ViKeyUpdate.exe`). macOS hiện build từ mã nguồn bằng Xcode.

> Ghi chú tương thích: tên file thực thi đổi từ `OpenKey64.exe`/`OpenKey32.exe` sang `ViKey64.exe`/`ViKey32.exe`. Khoá Registry và tên giá trị cấu hình vẫn giữ `OpenKey` để không mất cài đặt cũ. Nếu bạn từng ghim file cũ vào taskbar hoặc tạo shortcut thủ công, hãy trỏ lại tới `ViKey64.exe`.

## v2.3.0 — ViKey 2.3.0 – Giao diện đồng bộ, Trường hợp đặc biệt, bảng mã mở rộng & ViKey.ini

**Ngày phát hành:** 01/01/2027 · **Tag:** `v2.3.0`

### Giao diện
- Làm lại toàn bộ giao diện Windows theo phong cách phẳng, bo góc, đồng nhất sáng/tối: font Segoe UI 9pt, tab dạng viên thuốc (Cơ bản / Phím tắt / Hệ thống), thẻ bo góc, nút / checkbox / radio / nhóm tự vẽ có hover & focus, ô nhập bo góc.
- Thay combobox mặc định bằng dropdown tự vẽ: ô chọn bo góc, menu xổ xuống bo góc có icon, dấu tích mục đang chọn, **cuộn bằng chuột / kéo thanh cuộn / PageUp-PageDown**, hỗ trợ bàn phím.
- Dark mode theo Windows hoặc chọn Sáng / Tối ngay lập tức; hộp thoại Giới thiệu, Gõ tắt, Công cụ chuyển mã, Trường hợp đặc biệt, Tùy chỉnh Tray icon đều theo chế độ tối.
- Header: ô Bảng mã / Kiểu gõ kéo dài gần tới hai nút Đóng / Thoát cùng hàng và cùng chiều cao.
- Tab Hệ thống bố cục kiểu EVKey, 2 cột cân đối; liên kết GitHub ở chân trang màu xanh; chuẩn hoá thương hiệu ViKey (giữ nguyên hộp thoại Giới thiệu).

### Tính năng
- **Trường hợp đặc biệt** theo từng ứng dụng (Tiếng Việt: Mặc định / Luôn Tắt / Luôn Bật; Bảng mã; Kiểu gõ; Cơ chế: Clipboard / Gửi phím), bảng danh sách có icon + tên + file .exe, chọn từ đủ tiến trình đang chạy, chọn file .exe, hoặc **kéo nút hồng tâm lên cửa sổ** (khung viền xanh bao quanh cửa sổ đích).
- Checkbox bật/tắt **Trường hợp đặc biệt**: khi tắt thì "Loại trừ ứng dụng tự động" và "Tự ghi nhớ bảng mã theo ứng dụng" bị mờ; khi bật, thao tác người dùng được ghi nhớ và tự thêm vào danh sách đặc biệt.
- **Bảng mã**: thêm VISCII, VPS, BK HCM 1, BK HCM 2, Vietware X, Vietware F (tổng 11 bảng mã); **Kiểu gõ**: thêm Telex đơn giản, Telex đơn giản 2.
- **Tùy chỉnh Tray icon**: chọn màu nền / màu viền cho biểu tượng V và E, xem trước, cập nhật tray icon ngay.
- **ViKey.ini** nằm cạnh file thực thi: tự lưu toàn bộ cài đặt mỗi khi thay đổi và được ưu tiên đọc khi khởi động — tiện sao lưu hoặc mang cấu hình sang nơi khác.

### Sửa lỗi
- Khôi phục hộp thoại "Thiết lập gõ tắt" và "Công cụ chuyển mã" bị thiếu trong bản 2.2.0.
- Sửa trùng ID điều khiển khiến một số tuỳ chọn không lưu đúng; đóng cửa sổ bằng nút X không còn để lại con trỏ bị treo.
- Sửa bo góc các ô nhập / danh sách, vòng focus checkbox (kể cả "Kêu Beep"), con lăn chuột & kéo thanh cuộn dropdown.

**Bản đính kèm:** `ViKey-2.3.0-Windows-x64.zip`, `ViKey-2.3.0-Windows-x86.zip` (bên trong là `OpenKey64.exe`/`OpenKey32.exe` và `OpenKeyUpdate.exe`; tên file giữ nguyên để tương thích cấu hình cũ). macOS hiện build từ mã nguồn bằng Xcode.

## v2.2.0 — ViKey 2.2.0 – Giao diện mới, Dark mode & Loại trừ ứng dụng

**Ngày phát hành:** 31/12/2026 · **Tag:** `v2.2.0`

### Có gì mới
- Giao diện Windows mới theo bố cục UniKey / EVKey: khối "Điều khiển" cố định (Bảng mã, Kiểu gõ, Chế độ gõ, Phím chuyển đang dùng), nút Đóng / Thoát bên phải, 4 tab **Cơ bản / Phím tắt / Hệ thống / Loại trừ**, hàng nút Mặc định / Giới thiệu / Hướng dẫn và liên kết GitHub.
- Chế độ tối / sáng (**Dark mode**): bật trong tab Hệ thống, áp dụng cho cửa sổ chính (thanh tiêu đề, nền, tab, ô chọn, nút, combobox…).
- **Loại trừ ứng dụng** (tab Loại trừ): thêm file `.exe` hoặc ứng dụng đang mở vào danh sách luôn gõ tiếng Anh; tùy chọn tự động thêm ứng dụng vào danh sách khi chuyển sang tiếng Anh (chuyển lại tiếng Việt sẽ bỏ khỏi danh sách).
- Tab **Phím tắt**: cấu hình phím chuyển Việt/Anh (Ctrl/Shift/Alt/Win + phím, Kêu Beep), phím chuyển mã nhanh và nút mở nhanh Bảng gõ tắt / Công cụ chuyển mã.
- Mặc định mới: Bảng mã **Unicode**, kiểu gõ **Telex**, phím chuyển **Ctrl + Shift** (không cần phím chữ).

### Cải thiện
- Đổi tên "Loại trừ ứng dụng thông minh" thành "Tự ghi nhớ chế độ Việt/Anh theo ứng dụng" cho rõ nghĩa (vẫn là tính năng smart switch cũ).
- Sửa trực tiếp tổ hợp phím chuyển mã nhanh ngay trong tab Phím tắt.
- Dòng "Phím chuyển" ở khối Điều khiển hiển thị tổ hợp hiện tại (ví dụ `Ctrl + Shift`).
- Hộp thoại Giới thiệu cập nhật thương hiệu ViKey; kiểm tra bản mới trỏ về `BeSuaIT/vikey`.

### Sửa lỗi
- Sửa giá trị mặc định của phím chuyển bị sai (trước đây mặc định là Alt + Z / mã phím không hợp lệ khi chưa có cấu hình).
- Sửa tiêu đề tab bị co hẹp khi có 4 tab.
- Giữ nguyên các sửa lỗi từ 2.1.0 (engine Backspace/khôi phục từ sai, dấu với nguyên âm lặp, VNI số 7/8, ánh xạ phím `' " \ ` ~ |`, Caps Lock/Shift, phím tắt sau Win+L/UAC, khởi động cùng Windows với đường dẫn có dấu cách).

**Bản đính kèm:** `ViKey-2.2.0-Windows-x64.zip`, `ViKey-2.2.0-Windows-x86.zip` (bên trong là `OpenKey64.exe`/`OpenKey32.exe` và `OpenKeyUpdate.exe`; tên file giữ nguyên để tương thích cấu hình cũ). macOS hiện build từ mã nguồn bằng Xcode.

## v2.1.0 — ViKey 2.1.0 – Bản fork đầu tiên từ OpenKey

**Ngày phát hành:** 31/12/2026 · **Tag:** `v2.1.0`

### Có gì mới
- Ra mắt **ViKey 2.1.0**: bản fork cá nhân từ OpenKey, giữ nguyên giấy phép GPLv3 và ghi công tác giả gốc.
- Bộ test tự động cho engine (91 test) và test quy tắc bàn phím / đăng ký khởi động; CI chạy test mỗi push/PR.
- Tài liệu mới cho ViKey: README, CHANGELOG, RELEASES.

### Cải thiện
- Backspace + tự khôi phục từ sai: chỉ khôi phục phím của các ký tự còn lại, đúng thứ tự gõ ban đầu.
- Đặt dấu ổn định khi gõ lặp nguyên âm: `đùuu`, `màyy`, `gìii`.
- VNI: số `7`/`8` không áp dụng được sẽ gõ như ký tự thường, không còn nhảy chữ (`đot87`, `a76`).
- Caps Lock không còn ảnh hưởng từ tiếp theo; Caps Lock + Shift gõ ký tự đặc biệt đúng (`Shift+0` = `)`).
- Phím F1–F12, media, numpad… không bị chèn vào từ đang gõ.
- Phím tắt chuyển Việt/Anh ổn định hơn sau Win+L / UAC / cửa sổ Admin.
- Tự khởi động cùng Windows hoạt động với đường dẫn có dấu cách, hỗ trợ Unicode, không nháy cửa sổ console, không tạo entry trùng.

### Sửa lỗi
- Sửa lỗi khôi phục từ sai biến `' " \ ` ~ |` thành ký tự khác (`vieetk|` → `vieetk"`).
- Sửa lỗi Backspace rồi khôi phục từ sai "hồi sinh" phím của ký tự đã xoá (`chuwajk` → `chajk`, `dduwowk` → `dduwk`).
- Sửa lỗi dấu thanh nhảy sai vị trí khi gõ thêm nguyên âm lặp (`đuùu` → `đùuu`, `maỳy` → `màyy`, `giìi` → `gìii`).
- Sửa lỗi VNI gõ số sau chữ bị nhảy chữ (`đoơt` → `đot87`, `ăn76` giữ nguyên).
- Sửa lỗi Caps Lock làm từ tiếp theo không bỏ dấu được; Caps Lock + Shift làm mất dấu tiếng Việt.
- Sửa lỗi nạp `vRunAsAdmin` sau khi đăng ký khởi động cùng Windows.

**Bản đính kèm:** `ViKey-2.1.0-Windows-x64.zip`, `ViKey-2.1.0-Windows-x86.zip` (bên trong là `OpenKey64.exe`/`OpenKey32.exe` và `OpenKeyUpdate.exe`; tên file giữ nguyên để tương thích cấu hình cũ). macOS hiện build từ mã nguồn bằng Xcode.
