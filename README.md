# Smart Car Control By Hand Gestures

Đề tài: Xe tự hành điều khiển bằng cử chỉ tay sử dụng MediaPipe và ESP32 dựa trên kiến trúc phân tán ba tầng gồm Edge Node, Local Gateway và Cloud CoreIOT.

---

## 1. Trạng Thái Dự Án Và Hướng Dẫn Điều Phối

---

## 2. Cấu Trúc Dự Án

* `docs/`: Chứa toàn bộ tài liệu thiết kế hệ thống, sơ đồ mạch và báo cáo:
  * `docs/hardware/`: Chứa bản vẽ sơ đồ nguyên lý mạch Proteus vector `BTL_IOT.PDF`, ảnh `BTL_IOT.bmp`, ảnh mô phỏng `BTL_IOT_bb.png` và tài liệu kỹ thuật chi tiết `HARDWARE_SETUP.md`.
  * `docs/reports/`: Chứa mẫu báo cáo và thông báo quy định đồ án bài tập lớn.
  * `docs/vision/`: Hướng dẫn thu thập dữ liệu và huấn luyện mô hình cử chỉ tay.
* `firmware/`: Mã nguồn nhúng cho vi điều khiển ESP32 bao gồm Webserver nội bộ, driver cảm biến I2C và điều khiển động cơ qua PWM.
* `vision/`: Mã nguồn thu thập dữ liệu webcam, tiền xử lý và mô hình phân loại cử chỉ tay 7 nhãn đã huấn luyện.

---

## 3. Kiến Trúc Ba Tầng Phân Tán

1. **Tầng Edge**: Bo mạch ESP32 đọc cảm biến Laser VL53L0X và OLED SSD1306 qua I2C, điều khiển động cơ qua cầu H L298N, tích hợp Webserver chẩn đoán nội bộ và chạy TinyML phát hiện sự cố.
2. **Tầng Local Gateway**: Máy tính chạy MediaPipe nhận diện cử chỉ điều hướng, chạy máy chủ MQTT cục bộ và giao diện giám sát Local Dashboard bằng FastAPI.
3. **Tầng Cloud**: Nền tảng CoreIOT lưu trữ dữ liệu, thiết lập RuleChain tự động phanh khẩn cấp và gửi cảnh báo về điện thoại.
