# Module Firmware: Hệ Thống Nhúng Điều Khiển Xe (ESP32)

Thư mục này chứa toàn bộ mã nguồn C++ chạy trực tiếp trên vi điều khiển ESP32, đảm nhiệm vai trò là nút biên trong kiến trúc phân tán ba tầng.

---

## 1. Các Khối Chức Năng Cốt Lõi Trên Vi Điều Khiển

Mã nguồn firmware tích hợp 5 khối chức năng chính:

1. **Cổng Giám Sát Cục Bộ & Web Chẩn Đoán Nội Bộ (Edge HMI Web Portal)**:
   * Kết nối trực tiếp vào mạng Wi-Fi theo thông số cấu hình định sẵn trong `include/config.h` với chế độ tiết kiệm năng lượng tránh quá nhiệt vi điều khiển.
   * Cung cấp giao diện Web HMI thời gian thực phục vụ chẩn đoán ngoại vi, hiển thị khoảng cách cảm biến ToF VL53L0X, nút phanh khẩn cấp dự phòng, bảng điều hướng tay D-pad và các công tắc kiểm tra phần cứng (LED, Buzzer).
2. **Quản Lý Bus I2C Dùng Chung**:
   * Giao tiếp cảm biến laser VL53L0X đo khoảng cách vật cản phía trước xe với độ chính xác cao.
   * Điều khiển màn hình OLED SSD1306 hiển thị địa chỉ IP kết nối, trạng thái hệ thống và số liệu đo đạc.
3. **Điều Khiển Động Cơ Động Học Vi Sai**:
   * Cấu hình băm xung PWM điều khiển tốc độ và chiều quay của 4 động cơ DC qua mạch cầu H L298N.
   * Xử lý 7 trạng thái chuyển động: STOP, FORWARD, BACKWARD, FORWARD_LEFT, FORWARD_RIGHT, BACKWARD_LEFT, BACKWARD_RIGHT.
4. **Cơ Chế An Toàn Ngắt Khẩn Cấp (Watchdog)**:
   * Tự động ngắt toàn bộ xung PWM dừng xe nếu quá 400ms không nhận được gói tin điều khiển mới từ Gateway hoặc khi cảm biến phát hiện vật cản quá gần dưới ngưỡng nguy hiểm.
5. **Giao Tiếp Mạng MQTT Client**:
   * Kết nối Wi-Fi nội bộ, đăng ký nhận dữ liệu từ kênh `smartcar/command`.
   * Nhận và xử lý chuỗi lệnh điều khiển từ Gateway.
   * Gửi ngược dữ liệu trạng thái cảm biến lên hệ thống giám sát.

---

## 2. Hướng Dẫn Nạp Chương Trình (PlatformIO)

1. Mở thư mục dự án trong VS Code với tiện ích PlatformIO.
2. Cắm cáp USB Type-C từ bo mạch Yolo UNO (ESP32-S3) vào máy tính.
3. Kiểm tra môi trường nạp tại thanh trạng thái dưới cùng: `env:yolo_uno`.
4. Bấm **Build** (`✓`) để biên dịch mã nguồn và tải các thư viện phụ thuộc.
5. Bấm **Upload** (`→`) để nạp chương trình vào chip ESP32-S3.
6. Mở **Serial Monitor** với tốc độ baud `115200` để xem thông tin kết nối và địa chỉ IP của xe.
