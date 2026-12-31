# ViKey Releases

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
