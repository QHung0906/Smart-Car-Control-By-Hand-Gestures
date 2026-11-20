# Hệ Thống Giám Sát Và Điều Khiển Xe Tự Hành Thông Minh (Smart Car Control)

Đề tài: Xe tự hành điều khiển bằng cử chỉ tay sử dụng MediaPipe và ESP32 dựa trên kiến trúc phân tán ba tầng gồm Edge Node, Local Gateway và Cloud CoreIOT.

---

## 1. Kiến Trúc Hệ Thống Ba Tầng Phân Tán

Hệ thống được thiết kế theo mô hình phân tán 3 tầng kết hợp xử lý thị giác máy tính, điện toán biên và nền tảng đám mây:

1. **Tầng Edge (Vi điều khiển ESP32 / ESP32-S3)**:
   * Quản lý bus I2C chung kết nối cảm biến khoảng cách laser VL53L0X và màn hình OLED SSD1306.
   * Điều khiển 4 động cơ DC qua mạch công suất cầu H L298N với thuật toán động học vi sai.
   * Chạy mô hình học máy nhúng TinyML phát hiện sự cố va chạm và kẹt xe.
   * Vận hành Webserver nội bộ làm giao diện HMI chẩn đoán tại chỗ và nút phanh khẩn cấp dự phòng.
2. **Tầng Local Gateway (Laptop Python)**:
   * Sử dụng OpenCV và MediaPipe nhận diện 7 cử chỉ tay điều hướng và tỷ lệ chụm ngón tay điều khiển dải tốc độ.
   * Chạy máy chủ MQTT Broker Mosquitto cục bộ trung chuyển lệnh lái xuống xe với độ trễ thấp.
   * Vận hành Local Dashboard bằng FastAPI stream video trực tiếp và bảng ghi nhận sự kiện thời gian thực.
   * Đồng bộ dữ liệu telemetry hai chiều lên nền tảng đám mây CoreIOT.
3. **Tầng Cloud Platform (CoreIOT / ThingsBoard)**:
   * Giám sát trạng thái hoạt động và lịch sử di chuyển toàn cục qua giao diện CoreIOT Dashboard.
   * Cấu hình RuleChain tự động xử lý sự cố va chạm và kích hoạt lệnh phanh dừng xe.
   * Đẩy cảnh báo tự động về ứng dụng di động của người dùng.

---


## 2. Cấu Trúc dự án

* `vision/`: Module thị giác máy tính, nhận diện cử chỉ 2 tay MediaPipe và kịch bản mô phỏng xe 2D.
* `gateway/`: Module trạm cổng Gateway cục bộ gồm cầu nối MQTT `Script_Gateway_Bridge.py`, giao diện `local_dashboard.py` và quản lý trạng thái `dashboard_state.py`.
* `firmware/`: Mã nguồn nhúng C++ chạy trên ESP32 gồm Webserver nội bộ, driver I2C, điều khiển động cơ L298N và cấu hình chân `config.h`.
* `docs/`: Toàn bộ tài liệu kỹ thuật của dự án