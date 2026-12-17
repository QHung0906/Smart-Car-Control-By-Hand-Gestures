# Hệ Thống Điều Khiển Xe Tự Hành Bằng Cử Chỉ Tay

Dự án xây dựng xe mô hình điều khiển bằng cử chỉ hai tay trên nền tảng ESP32-S3 Yolo UNO, kết hợp Local Gateway trên Python và giám sát từ xa qua CoreIOT.

## 1. Kiến Trúc Hệ Thống

Hệ thống tổ chức theo mô hình 3 tầng:

1. Tầng Edge trên bo Yolo UNO ESP32-S3:
   - Tách riêng 2 bus I2C phần cứng: `Wire` 400 kHz cho màn hình OLED SSD1306 và `Wire1` 100 kHz cho cảm biến Laser ToF VL53L0X.
   - Chạy đa nhân FreeRTOS với `SensorTask` và `MqttTask` trên Core 0; `ESPAsyncWebServer` và vòng lặp điều khiển động cơ trên Core 1.
   - Tích hợp mô hình TinyML từ Edge Impulse suy luận 100 mẫu khoảng cách ToF để cảnh báo sớm nguy cơ va chạm bằng đèn và còi.
   - Điều khiển 4 động cơ DC qua cầu H L298N theo phân tầng ưu tiên: Emergency Brake -> Manual Web -> Auto-Avoidance khi VL53L0X dưới 15 cm -> lệnh từ Camera AI qua MQTT, kèm Watchdog tự dừng sau 400 ms nếu mất luồng lệnh Auto.
   - Cung cấp Web Portal nội bộ tại `http://192.168.137.100` để điều khiển thủ công, theo dõi thông số và cập nhật firmware OTA kết hợp lưu cấu hình Preferences tại `/update`.

2. Tầng Local Gateway trên máy tính:
   - Nhận diện 7 cử chỉ điều hướng tay phải và điều tốc theo độ mở ngón cái – ngón trỏ tay trái bằng MediaPipe và bộ phân loại Hist Gradient Boosting.
   - Chạy Mosquitto MQTT Broker cục bộ với topic `smartcar/command` và `smartcar/telemetry`.
   - Cung cấp Local Dashboard bằng FastAPI và Uvicorn tại `http://localhost:8000` hiển thị luồng webcam, trạng thái AUTO/MANUAL và nhật ký sự kiện thời gian thực.
   - Đồng bộ dữ liệu cử chỉ, tốc độ mục tiêu và trạng thái hoạt động lên CoreIOT.

3. Tầng Cloud Platform trên CoreIOT:
   - Hiển thị đồng hồ tốc độ, trạng thái cử chỉ và nhật ký lịch sử vận hành theo thời gian thực.
   - Cấu hình RuleChain lọc dữ liệu và phát cảnh báo mức Critical khi `target_speed > 80%`.

## 2. Cấu Trúc Thư Mục

* `firmware/`: Mã nguồn PlatformIO cho bo Yolo UNO ESP32-S3, bao gồm điều khiển động cơ, cảm biến VL53L0X, OLED, MQTT, Web Portal và thư viện TinyML tại `firmware/lib/tinyml/`.
* `gateway/`: Cầu nối MQTT `Script_Gateway_Bridge.py`, giao diện giám sát cục bộ `local_dashboard.py` và bộ lưu trạng thái `dashboard_state.py`.
* `vision/`: Công cụ thu thập dữ liệu, huấn luyện mô hình cử chỉ MediaPipe, điều khiển thời gian thực `control.py` và mô phỏng 2D Pygame `simulator.py`.
* `docs/`: Tài liệu phần cứng, hướng dẫn sử dụng và mẫu báo cáo.
* `mosquitto.conf`: Cấu hình Mosquitto MQTT Broker cho mạng nội bộ.
* `requirements.txt`: Danh sách thư viện Python cần thiết.

## 3. Hướng Dẫn Chạy Nhanh

### Nạp firmware cho Yolo UNO

```powershell
cd firmware
pio run -e yolo_uno -t upload
```

### Khởi chạy Broker, Gateway và Vision

Cài đặt thư viện Python từ thư mục gốc của dự án rồi mở các tiến trình sau:

```powershell
# 1. Khởi chạy Mosquitto Broker
mosquitto -c mosquitto.conf -v

# 2. Khởi chạy Local Dashboard và Gateway Bridge tại http://localhost:8000
python -m uvicorn gateway.local_dashboard:app --host 0.0.0.0 --port 8000

# 3. Chạy nhận diện cử chỉ qua cửa sổ OpenCV hoặc kèm mô phỏng 2D Pygame
python vision/control.py
python vision/simulator.py
```

Truy cập `http://192.168.137.100` để điều khiển Manual hoặc `http://192.168.137.100/update` để cấu hình tham số và nạp firmware OTA.
