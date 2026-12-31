# ViKey

Bộ gõ tiếng Việt nguồn mở cho **Windows** và **macOS** — bản fork cá nhân của [OpenKey](https://github.com/tuyenvm/OpenKey) (tác giả gốc: Mai Vũ Tuyên), phát hành theo giấy phép GPLv3.

> Bản 2.1.0 tập trung sửa các lỗi đã biết của OpenKey (đặc biệt nhóm lỗi trong [issue #344](https://github.com/tuyenvm/OpenKey/issues/344)) và bổ sung bộ test tự động cho engine.

## Tính năng

- Kiểu gõ: **Telex**, **VNI**, **Simple Telex**.
- Bảng mã: Unicode, TCVN3 (ABC), VNI Windows, Unicode Compound, Vietnamese Locale CP 1258…
- Gõ tắt (Macro), công cụ chuyển mã, tự ghi nhớ bảng mã / chế độ gõ theo ứng dụng.
- Kiểm tra chính tả, khôi phục phím với từ sai, gõ nhanh (Quick Telex), phím tắt chuyển Việt/Anh.
- Tự khởi động cùng hệ điều hành, chạy với quyền Admin (Windows), nhiều người dùng macOS.

## Có gì mới trong ViKey 2.2.0

- **Giao diện Windows mới** theo bố cục UniKey / EVKey: khối Điều khiển cố định + 4 tab **Cơ bản / Phím tắt / Hệ thống / Loại trừ**, nút Đóng / Thoát, Mặc định / Giới thiệu / Hướng dẫn.
- **Dark mode**: bật/tắt giao diện tối trong tab Hệ thống.
- **Loại trừ ứng dụng**: danh sách `.exe` luôn gõ tiếng Anh + tự động thêm ứng dụng khi chuyển sang tiếng Anh.
- **Mặc định**: Unicode, Telex, phím chuyển Ctrl + Shift.

## Có gì mới trong ViKey 2.1.0

- **Engine (dùng chung Windows + macOS)**
  - Backspace không còn "hồi sinh" phím của ký tự đã xoá khi gặp từ sai (`chuwajk` → `chajk`, `dduwowk` → `dduwk`).
  - Dấu thanh giữ đúng vị trí khi gõ lặp nguyên âm (`đùuu`, `màyy`, `gìii`).
  - VNI: số `7`/`8` không áp dụng được sẽ được gõ như ký tự thường, không còn nhảy chữ (`đoơt` → `đot87`).
  - Sửa ánh xạ phím `` ` ~ \ | ' " `` khi khôi phục từ sai (`vieetk|` → `vieetk"`).
- **Windows**
  - Caps Lock không còn làm hỏng từ tiếp theo; Caps Lock + Shift gõ ký tự đặc biệt đúng (`Shift+0` = `)`).
  - Phím F1–F12, media, numpad… không bị chèn vào từ đang gõ.
  - Phím tắt chuyển Việt/Anh ổn định hơn sau khi khoá màn hình (Win+L), UAC, cửa sổ quyền Admin.
  - Tự khởi động cùng Windows hoạt động với đường dẫn có dấu cách (`C:\Program Files\...`), không tạo entry trùng, không nháy cửa sổ console.
- **Dự án**
  - Bộ test engine mô phỏng không cần GUI (`tests/engine_sim`, 91 test) + test quy tắc bàn phím và đăng ký khởi động.
  - CI tự chạy test mỗi khi push / mở PR (`.github/workflows/engine-tests.yml`).

Xem chi tiết tại [RELEASES.md](RELEASES.md) và [CHANGELOG.md](CHANGELOG.md).

## Tải về & cài đặt

- **Releases:** https://github.com/BeSuaIT/vikey/releases
- **Windows:** tải file zip trong mục Releases, giải nén và chạy `OpenKey64.exe` (hoặc `OpenKey32.exe` cho Windows 32-bit). Giữ `OpenKeyUpdate.exe` cạnh file chạy nếu muốn dùng tính năng cập nhật.
- **macOS:** cần tự build từ mã nguồn bằng Xcode (`Sources/OpenKey/macOS/OpenKey.xcodeproj`) vì bản release hiện chỉ đóng gói sẵn cho Windows.

Lưu ý: tên file thực thi, khoá Registry và mã định danh nội bộ vẫn giữ là `OpenKey…` để tương thích với cấu hình sẵn có; tên hiển thị sản phẩm là **ViKey**.

## Build & kiểm thử

Yêu cầu: Visual Studio 2022 hoặc MSVC Build Tools (Windows), Xcode (macOS).

```powershell
# Build Windows x64
& 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\MSBuild\Current\Bin\MSBuild.exe' `
  -m -nologo -p:Configuration=Release -p:Platform=x64 Sources\OpenKey\win32\OpenKey\OpenKey.sln

# Chạy test
tests\engine_sim\run.bat         # 91 test engine (Telex, VNI, Backspace, restore)
tests\startup_cmd_test\run.bat   # chuỗi đăng ký khởi động cùng Windows
tests\key_rules_test\run.bat     # quy tắc Caps Lock / Shift / phím đặc biệt
```

Chi tiết về test xem tại [tests/README.md](tests/README.md).

## Cấu trúc thư mục

```
Sources/OpenKey/engine/      # Engine gõ tiếng Việt dùng chung (C++)
Sources/OpenKey/win32/       # Ứng dụng Win32 (solution MSBuild)
Sources/OpenKey/macOS/       # Ứng dụng macOS (Xcode)
tests/                       # Test tự động (engine simulator + unit test)
```

## Giấy phép & ghi công

- Giấy phép **GPLv3** — xem [LICENSE](LICENSE).
- ViKey là bản fork từ [OpenKey](https://github.com/tuyenvm/OpenKey) của Mai Vũ Tuyên. Nếu bạn tái phân phối bản sửa đổi, phải giữ giấy phép GPL, công khai mã nguồn và ghi rõ nguồn gốc OpenKey.
