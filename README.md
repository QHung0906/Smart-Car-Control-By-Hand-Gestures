# Smart Car Control By Hand Gestures 🚗🖐️

Đề tài: **Xe tự hành điều khiển bằng cử chỉ tay (Hand Gestures)** sử dụng thị giác máy tính (MediaPipe) và hệ thống nhúng (ESP32) giao tiếp không dây.

---

## 📌 Tổng quan kiến trúc hệ thống
Hệ thống gồm 2 thành phần chính:
1. **Module Vision (PC / Laptop)**:
   - Thu thập hình ảnh từ webcam, nhận diện 7 nhãn cử chỉ điều hướng và cử chỉ chụm ngón tay điều khiển tốc độ bằng MediaPipe.
   - Gửi dữ liệu điều khiển không dây (giao thức MQTT / Wi-Fi) xuống xe.
2. **Module Firmware (ESP32 trên xe)**:
   - Nhận gói tin điều khiển từ máy tính.
   - Điều khiển động cơ DC qua mạch cầu H (PWM) tương ứng với hướng và dải tốc độ.

---

## 📂 Cấu trúc thư mục dự án

```plaintext
Smart-Car-Control-By-Hand-Gestures/
├── .gitignore
├── README.md
├── requirements.txt
│
├── vision/                        # Module xử lý thị giác máy tính trên PC
│   ├── README.md
│   ├── data/
│   │   ├── raw/                   # Dữ liệu tọa độ thô thu thập từ webcam
│   │   └── processed/             # Dữ liệu tọa độ sau chuẩn hóa
│   ├── models/                    # File trọng số mô hình đã huấn luyện
│   └── utils/                     # Các hàm tiền xử lý và tính toán phụ trợ
│
├── firmware/                      # Firmware nhúng điều khiển xe (ESP32)
│   ├── README.md
│   ├── include/                   # File cấu hình chân, mạng Wi-Fi và MQTT
│   └── src/                       # Mã nguồn điều khiển động cơ và nhận tin
│
└── docs/                          # Tài liệu thiết kế, sơ đồ mạch và báo cáo
    └── README.md
```

---

## 🚀 Kế hoạch triển khai tổng quát
- [ ] Xây dựng kịch bản thu thập dataset và tiền xử lý tọa độ landmarks.
- [ ] Huấn luyện và đánh giá mô hình nhận diện 7 cử chỉ điều hướng.
- [ ] Xây dựng thuật toán tính tốc độ dựa trên khoảng cách chụm ngón tay.
- [ ] Lập trình firmware ESP32 nhận bản tin MQTT và điều khiển động cơ qua PWM.
- [ ] Lắp ráp phần cứng xe, hoàn thiện sơ đồ nối dây và kiểm thử thực tế.
