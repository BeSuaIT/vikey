# ViKey Releases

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
