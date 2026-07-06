🛠️ Phần 1: Hướng dẫn thiết lập Phần Cứng & File .ino
1. Sơ đồ kết nối linh kiện
Trong quá trình hàn linh kiện lên mạch in, hãy đảm bảo các chân tín hiệu được kết nối đúng chuẩn theo cấu hình sau:

Vòng LED SK6812 (15 bóng): Chân tín hiệu (DIN) nối với chân D32.

Màn hình LED 7 đoạn (MAX7219): Chân Chip Select (CS) nối với chân D4 (Các chân DIN và CLK sử dụng chuẩn SPI mặc định của vi điều khiển).

Hệ thống nút nhấn:

Nút A (Tăng giá trị): Nối chân D13

Nút B (Giảm giá trị): Nối chân D14

Nút C (Chuyển chế độ/Đồng bộ NTP): Nối chân D26

Nút D (Đổi hiệu ứng LED): Nối chân D27

2. Chuẩn bị thư viện trên Arduino IDE
Trước khi biên dịch (compile) và nạp code, bạn cần cài đặt các thư viện sau thông qua Library Manager:

NTPClient

Adafruit_NeoPixel

3. Cấu hình mạng WiFi
Mở file doan1-full.ino và tìm đến dòng 30-31. Cập nhật thông tin mạng WiFi mà hệ thống sẽ sử dụng để lấy thời gian thực:

C++
const char* ssid     = "Tên_WiFi_Của_Bạn";
const char* password = "Mật_Khẩu_WiFi";
4. Thao tác điều khiển trên mạch
Nhấn Nút C (Nhả nhanh): Chuyển đổi giữa chế độ "Chỉnh Giờ" và "Chỉnh Phút".

Nhấn Nút A / B: Tăng / Giảm thời gian tương ứng (1 giờ hoặc 15 phút mỗi lần nhấn). Hệ thống giới hạn trong dải 06:00 - 18:00.

Nhấn Nút D: Chuyển đổi giữa 2 chế độ hiển thị màu:

Mode 1: Chia cụm LED (Trắng, Đỏ, Xanh) và 3 LED cuối trộn màu.

Mode 2: Cả 15 LED đều sáng đồng bộ bằng màu trộn.

Nhấn giữ Nút C (> 1 giây): Bắt buộc hệ thống kết nối lại với server NTP để đồng bộ lại thời gian thực tế.

📊 Phần 2: Hướng dẫn chạy mô phỏng biểu đồ bằng Python
File doan1python.py là một công cụ hỗ trợ tuyệt vời để bạn minh họa thuật toán trộn màu khi thuyết trình đồ án. Script này sẽ tạo ra một file do_thi_pwm.html và tự động hiển thị biểu đồ trên trình duyệt web.

1. Yêu cầu môi trường
Chỉ cần cài đặt Python 3.x trên máy tính.

Đoạn code sử dụng hai thư viện chuẩn có sẵn của Python là os và webbrowser, nên bạn không cần dùng lệnh pip install để cài thêm bất kỳ gói nào.

2. Cách chạy Script
Mở terminal/command prompt tại thư mục chứa file, gõ lệnh sau:

Bash
python doan1python.py
(Nếu bạn đang dùng macOS/Linux, lệnh có thể là python3 doan1python.py)

3. Kết quả đầu ra
Terminal sẽ in thông báo: "Đã tạo file HTML và mở trên trình duyệt thành công!"

Trình duyệt web mặc định sẽ tự động mở lên, hiển thị một biểu đồ đường (Line Chart) rất trực quan với 3 dải màu: xám (Trắng), đỏ (Đỏ) và xanh (Xanh lam).

Mẹo báo cáo: Bạn có thể trỏ chuột vào các điểm trên đồ thị web để xem chính xác thông số xung PWM cấp cho mỗi kênh màu tại từng khung giờ cụ thể.

Lưu ý chung: Khung giờ hoạt động chuẩn của hệ thống mô phỏng là từ 06:00 đến 18:00. Nếu lấy thời gian thực (NTP) hoặc chỉnh tay vượt ra ngoài khoảng này, hệ thống sẽ tự động reset về 06:00 sáng.