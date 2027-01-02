# ViKey

Bộ gõ tiếng Việt nguồn mở cho **Windows** và **macOS** — bản fork cá nhân của [OpenKey](https://github.com/tuyenvm/OpenKey) (tác giả gốc: Mai Vũ Tuyên), phát hành theo giấy phép GPLv3.

> Bản 2.5.1 tối ưu phản hồi giao diện (chuyển English Interface tức thì, bật/tắt Khởi động cùng Windows không treo), xóa shortcut Desktop khi bỏ tích "Tạo biểu tượng ngoài Desktop", cùng với Tùy chỉnh Tray icon dạng chữ và giao diện gõ tắt mới từ 2.5.0.

## Tính năng

- Kiểu gõ: **Telex**, **VNI**, **Telex đơn giản**, **Telex đơn giản 2**.
- Bảng mã: Unicode, TCVN3 (ABC), VNI Windows, Unicode tổ hợp, Vietnamese Locale CP 1258, VISCII, VPS, BK HCM 1, BK HCM 2, Vietware X, Vietware F.
- Gõ tắt (Macro), công cụ chuyển mã, tự ghi nhớ bảng mã / chế độ gõ theo ứng dụng.
- Kiểm tra chính tả, khôi phục phím với từ sai, gõ nhanh (Quick Telex), phím tắt chuyển Việt/Anh.
- Tự khởi động cùng hệ điều hành, chạy với quyền Admin (Windows), nhiều người dùng macOS.

## Có gì mới trong ViKey 2.5.1

- **Tạo / xóa shortcut Desktop**: tích "Tạo biểu tượng ngoài Desktop" sẽ tạo `ViKey.lnk`; bỏ tích sẽ xóa shortcut (kể cả `OpenKey.lnk` cũ). Thao tác chạy trên luồng nền nên không treo giao diện.
- **Chuyển ngôn ngữ tức thì**: bật/tắt **English Interface** áp dụng ngay không còn hiện tượng reload hay nháy giao diện — các trang ẩn được dịch khi cần, chữ nút/checkbox được vẽ từ bộ đệm trong `UIStyle`, cửa sổ chính dùng `WS_EX_COMPOSITED` và vẽ bất đồng bộ một lần.
- **Khởi động cùng Windows mượt**: lệnh `schtasks` chạy nền không chờ, nên tích/bỏ tích không còn khựng; khởi động ứng dụng cũng không bị chặn.
- **Tray icon** có cache biểu tượng và chỉ cập nhật khi có thay đổi liên quan, các tùy chọn khác phản hồi ngay lập tức.

## Có gì mới trong ViKey 2.5.0

- **Tùy chỉnh Tray icon**: biểu tượng V / E được vẽ đúng dáng chữ đậm như icon mặc định, nền trong suốt (không còn khung nền / viền bo quanh chữ). Hộp thoại rút gọn còn một lựa chọn **Màu biểu tượng** cho mỗi chữ E / V, xem trước ngay trên nền hộp thoại.
- **Thiết lập gõ tắt**: làm lại bố cục theo pixel đồng bộ với các hộp thoại khác — ô nhập và khung danh sách bo góc, không còn viền đôi; danh sách gõ tắt tự vẽ hai cột (Từ gõ tắt / Nội dung đầy đủ) có dòng phân cách, màu nền/viền theo chủ đề sáng & tối; nút + Thêm / - Xóa thẳng hàng với ô nhập.
- Kiểm tra cập nhật so sánh theo số phiên bản (major.minor.patch) nên các bản vá nhỏ cũng được phát hiện.

## Có gì mới trong ViKey 2.4.0

- **Tên file ViKey**: file chạy đổi thành `ViKey64.exe`, `ViKey32.exe`, `ViKeyUpdate.exe` (trước đây là `OpenKey64.exe`, `OpenKey32.exe`, `OpenKeyUpdate.exe`). Cấu hình Registry cũ, `ViKey.ini` và dữ liệu gõ tắt / Trường hợp đặc biệt vẫn được giữ nguyên; shortcut Desktop mới có tên `ViKey.lnk`.
- **English Interface**: tùy chọn mới trong tab **Hệ thống** — bật lên là toàn bộ giao diện (bảng điều khiển, hộp thoại phụ, tooltip, menu tray, thông báo) chuyển sang tiếng Anh ngay lập tức; lưu trong Registry (`vEnglishInterface`) và `ViKey.ini`.
- **Tab Hệ thống**: sắp xếp lại 2 cột cân đối (6 mục cột trái + Chế độ màu, 6 mục cột phải).
- Cập nhật ảnh chụp giao diện trong `store/screenshots/` (tiếng Việt & tiếng Anh, sáng & tối).

## Có gì mới trong ViKey 2.3.0

- **Giao diện Windows mới đồng bộ**: 3 tab **Cơ bản / Phím tắt / Hệ thống**, thẻ & tab bo góc, font Segoe UI 9pt, nút / checkbox / radio / ô nhập bo góc, dropdown tự vẽ cuộn được bằng chuột & kéo thanh cuộn, chế độ màu **Theo hệ thống / Sáng / Tối**.
- **Trường hợp đặc biệt** cho từng ứng dụng (Tiếng Việt, Bảng mã, Kiểu gõ, Cơ chế) với danh sách đầy đủ tiến trình kèm icon + tên + exe; chọn cửa sổ bằng kéo thả nút hồng tâm (viền xanh bao quanh cửa sổ đích).
- **Bảng mã mở rộng**: thêm VISCII, VPS, BK HCM 1, BK HCM 2, Vietware X, Vietware F; **kiểu gõ**: thêm Telex đơn giản, Telex đơn giản 2.
- **Tùy chỉnh Tray icon**: chọn màu nền / màu viền cho biểu tượng V và E, xem trước và cập nhật ngay.
- **ViKey.ini** cạnh file chạy: tự lưu cấu hình mỗi khi thay đổi, ưu tiên đọc khi khởi động để dễ sao lưu / mang đi nơi khác.
- Mặc định: Unicode, Telex, phím chuyển Ctrl + Shift.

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
- **Windows:** tải file zip trong mục Releases, giải nén và chạy `ViKey64.exe` (hoặc `ViKey32.exe` cho Windows 32-bit). Giữ `ViKeyUpdate.exe` cạnh file chạy nếu muốn dùng tính năng cập nhật.
- **macOS:** cần tự build từ mã nguồn bằng Xcode (`Sources/OpenKey/macOS/OpenKey.xcodeproj`) vì bản release hiện chỉ đóng gói sẵn cho Windows.

Lưu ý: tên file thực thi là `ViKey…`; khoá Registry (`HKCU\Software\TuyenMai\OpenKey`), tên giá trị cấu hình và mã định danh nội bộ vẫn giữ `OpenKey` để tương thích với cấu hình sẵn có; tên hiển thị sản phẩm là **ViKey**.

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
