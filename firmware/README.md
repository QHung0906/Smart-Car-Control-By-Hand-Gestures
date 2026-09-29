# Module Firmware (Hệ thống nhúng điều khiển xe)

Module này chứa toàn bộ mã nguồn nhúng chạy trên vi điều khiển ESP32, chịu trách nhiệm nhận dữ liệu không dây từ máy tính và điều khiển động cơ qua mạch cầu H (L298N / TB6612).

---

## 📌 Các bước triển khai chính
1. **Kết nối mạng & Giao thức IoT (Wi-Fi & MQTT)**:
   - Kết nối Wi-Fi nội bộ và đăng ký (Subscribe) nhận dữ liệu từ MQTT Topic.
   - Giải mã (parse) chuỗi dữ liệu JSON (`dir`: hướng, `spd`: tốc độ) để lấy thông số điều khiển.

2. **Điều khiển động cơ (Motor Control & PWM)**:
   - Điều khiển tốc độ và chiều quay của các bánh xe qua xung PWM tương ứng với 7 trạng thái điều hướng.

3. **Cơ chế an toàn (Fail-Safe Mechanism)**:
   - Tự động dừng xe (STOP) khi mất kết nối hoặc không nhận được tín hiệu điều khiển trong một khoảng thời gian quy định (Watchdog timer).

---

## 📂 Cấu trúc thư mục
- `include/`: Chứa các file cấu hình chân GPIO, Wi-Fi SSID, MQTT Server.
- `src/`: Chứa mã nguồn chính thực thi logic điều khiển xe.
