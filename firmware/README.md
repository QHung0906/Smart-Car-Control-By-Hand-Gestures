# Module Firmware (Hệ thống nhúng điều khiển xe)

Module này chứa toàn bộ mã nguồn nhúng chạy trên vi điều khiển ESP32, chịu trách nhiệm nhận dữ liệu không dây từ máy tính và điều khiển động cơ qua mạch cầu H L298N.

---

## 📌 Các bước triển khai chính
1. **Kết nối mạng & Giao thức IoT (Wi-Fi & MQTT)**:
   - Kết nối Wi-Fi nội bộ và đăng ký (Subscribe) nhận dữ liệu từ MQTT Topic.
   - Giải mã (parse) chuỗi dữ liệu JSON (`dir`: hướng, `spd`: tốc độ) để lấy thông số điều khiển.

2. **Điều khiển động cơ (Motor Control & PWM)**:
   - Cấu hình các chân PWM điều khiển tốc độ 2 động cơ (bánh trái và bánh phải).
   - Xử lý 7 trạng thái chuyển động:
     - `0` - **STOP**: Dừng toàn bộ động cơ.
     - `1` - **FORWARD**: Tiến thẳng.
     - `2` - **BACKWARD**: Lùi thẳng.
     - `3` - **FORWARD_LEFT**: Tiến rẽ trái.
     - `4` - **FORWARD_RIGHT**: Tiến rẽ phải.
     - `5` - **BACKWARD_LEFT**: Lùi cua trái.
     - `6` - **BACKWARD_RIGHT**: Lùi cua phải.

3. **Cơ chế an toàn (Fail-Safe Mechanism)**:
   - Tự động dừng xe (STOP) khi mất kết nối hoặc không nhận được tín hiệu điều khiển trong một khoảng thời gian quy định.

---

## 📂 Cấu trúc thư mục
- `include/`: Chứa các file cấu hình chân GPIO, Wi-Fi SSID, MQTT Server.
- `src/`: Chứa mã nguồn chính thực thi logic điều khiển xe.
