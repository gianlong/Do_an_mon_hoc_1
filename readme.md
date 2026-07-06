\# Dự Án: Hệ Thống Chiếu Sáng Sinh Học (CCT) \& Mô Phỏng Dữ Liệu



Dự án này bao gồm hai thành phần chính: 

1\. Hệ thống nhúng (vi điều khiển) điều khiển vòng LED SK6812 RGBW thay đổi nhiệt độ màu (CCT) theo thời gian trong ngày và hiển thị giờ trên LED 7 đoạn MAX7219.

2\. Công cụ phần mềm bằng Python để xuất biểu đồ trực quan hóa dữ liệu tỷ lệ xung PWM của các kênh màu theo thời gian thực.



\## 📂 Cấu trúc dự án



\* `doan1-full.ino`: Mã nguồn C++ dành cho vi điều khiển (ESP32/ESP8266). Xử lý kết nối WiFi, lấy thời gian NTP, tính toán giá trị PWM từ bảng CCT và điều khiển phần cứng.

\* `doan1python.py`: Mã nguồn Python dùng để khởi tạo file HTML chứa biểu đồ (Chart.js) mô phỏng sự biến thiên của 3 kênh màu (Trắng, Đỏ, Xanh lam) trong dải thời gian từ 06:00 đến 18:00.



\---



\## 🛠️ Phần 1: Hướng dẫn thiết lập Phần Cứng \& File `.ino`



\### 1. Sơ đồ kết nối linh kiện

Trong quá trình hàn linh kiện lên mạch in, hãy đảm bảo các chân tín hiệu được kết nối đúng chuẩn theo cấu hình sau:



\* \*\*Vòng LED SK6812 (15 bóng):\*\* Chân tín hiệu (DIN) nối với chân \*\*D32\*\*.

\* \*\*Màn hình LED 7 đoạn (MAX7219):\*\* Chân Chip Select (CS) nối với chân \*\*D4\*\* (Các chân DIN và CLK sử dụng chuẩn SPI mặc định của vi điều khiển).

\* \*\*Hệ thống nút nhấn:\*\*

&#x20;   \* \*\*Nút A (Tăng giá trị):\*\* Nối chân \*\*D13\*\*

&#x20;   \* \*\*Nút B (Giảm giá trị):\*\* Nối chân \*\*D14\*\*

&#x20;   \* \*\*Nút C (Chuyển chế độ/Đồng bộ NTP):\*\* Nối chân \*\*D26\*\*

&#x20;   \* \*\*Nút D (Đổi hiệu ứng LED):\*\* Nối chân \*\*D27\*\*



\### 2. Chuẩn bị thư viện trên Arduino IDE

Trước khi biên dịch (compile) và nạp code, bạn cần cài đặt các thư viện sau thông qua Library Manager:

\* `NTPClient`

\* `Adafruit\_NeoPixel`



\### 3. Cấu hình mạng WiFi

Mở file `doan1-full.ino` và tìm đến dòng cấu hình WiFi để cập nhật thông tin mạng:

```cpp

const char\* ssid     = "Tên\_WiFi\_Của\_Bạn";

const char\* password = "Mật\_Khẩu\_WiFi";

