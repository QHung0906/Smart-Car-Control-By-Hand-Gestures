# Firmware Yolo UNO ESP32-S3

Thư mục này chứa mã nguồn C++ chạy trên bo Yolo UNO ESP32-S3, đóng vai trò nút biên thực thi điều khiển động cơ, đọc cảm biến, suy luận TinyML và cung cấp Web Portal nội bộ.

## 1. Các Module Chính

1. Web Portal và Web OTA trong `src/web_portal.cpp`:
   - Kết nối Wi-Fi theo cấu hình trong `include/config.h` hoặc tham số lưu trong `Preferences`, hỗ trợ IP tĩnh mặc định `192.168.137.100`.
   - Phục vụ giao diện điều khiển bất đồng bộ qua `ESPAsyncWebServer` tại `/`, API trạng thái tại `/api/data` và `/cmd`.
   - Hỗ trợ chỉnh sửa cấu hình động tại `/api/save_config` và nạp firmware OTA qua trình duyệt tại `/update`.

2. Cảm biến, Màn hình và TinyML trong `src/display_sensor.cpp`:
   - Tách riêng `Wire` 400 kHz cho màn hình OLED SSD1306 và `Wire1` 100 kHz cho cảm biến Laser VL53L0X.
   - Đọc khoảng cách kiểu single-shot không chặn trên `SensorTask` Core 0, đồng thời chạy mô hình TinyML Edge Impulse trên cửa sổ trượt 100 mẫu.

3. Điều khiển động cơ và An toàn trong `src/motor_controller.cpp`:
   - Xuất xung PWM tần số 1000 Hz tới mạch L298N qua 4 chân GPIO 5, 6, 7, 8 để điều khiển 7 trạng thái chuyển động.
   - Áp dụng Watchdog 400 ms cho luồng lệnh Auto và tự động phanh, lùi, lùi rẽ tránh vật cản khi Laser đo dưới 15 cm ở chế độ Auto; chế độ Manual Web có quyền ghi đè cao nhất trừ khi bật Emergency Brake.

4. Giao tiếp MQTT trong `src/mqtt_manager.cpp`:
   - Chạy `MqttTask` trên Core 0 kết nối tới Mosquitto Broker tại `192.168.137.1:1883`, nhận lệnh ở `smartcar/command` và phát telemetry ở `smartcar/telemetry` mỗi 500 ms.

## 2. Biên Dịch và Nạp Firmware

```powershell
cd firmware
pio run -e yolo_uno
pio run -e yolo_uno -t upload
pio device monitor -e yolo_uno
```
