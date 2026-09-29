# Smart Car Control By Hand Gestures 🚗🖐️

Đề tài: **Xe tự hành điều khiển bằng cử chỉ tay** sử dụng MediaPipe và ESP32 giao tiếp không dây.

---

## 📌 Tổng quan kiến trúc hệ thống
Hệ thống gồm 2 thành phần chính:
1. **Module Vision**:
   - Thu thập hình ảnh từ webcam, nhận diện 7 nhãn cử chỉ điều hướng và cử chỉ chụm ngón tay điều khiển tốc độ bằng MediaPipe.
   - Gửi dữ liệu điều khiển không dây (giao thức MQTT / Wi-Fi) xuống xe.
2. **Module Firmware**:
   - Nhận gói tin điều khiển từ máy tính.
   - Điều khiển động cơ DC qua mạch cầu H (PWM) tương ứng với hướng và dải tốc độ.

---

## 🚀 Kế hoạch triển khai tổng quát
- [ ] Xây dựng kịch bản thu thập dataset và tiền xử lý tọa độ landmarks.
- [ ] Huấn luyện và đánh giá mô hình nhận diện 7 cử chỉ điều hướng.
- [ ] Xây dựng thuật toán tính tốc độ dựa trên khoảng cách chụm ngón tay.
- [ ] Lập trình firmware ESP32 nhận bản tin MQTT và điều khiển động cơ qua PWM.
- [ ] Lắp ráp phần cứng xe, hoàn thiện sơ đồ nối dây và kiểm thử thực tế.
