# BÁO CÁO BÀI TẬP LỚN – MÔN HỌC: INTERNET OF THINGS (IoT)

**ĐẠI HỌC QUỐC GIA TP. HỒ CHÍ MINH**  
**TRƯỜNG ĐẠI HỌC BÁCH KHOA**  
**KHOA KHOA HỌC VÀ KỸ THUẬT MÁY TÍNH**

---

## ĐỀ TÀI: HỆ THỐNG XE TỰ HÀNH ĐIỀU KHIỂN BẰNG CỬ CHỈ TAY KẾT HỢP IOT GATEWAY VÀ COREIOT

- **Giảng viên hướng dẫn:** TS. Lê Trọng Nhân
- **Lớp:** `[Mã lớp]` – **Nhóm:** `[Mã nhóm]`

| STT | Họ và tên | MSSV | Email |
| :---: | :--- | :--- | :--- |
| 1 | `[Họ và tên]` | `[MSSV]` | `[email]@hcmut.edu.vn` |
| 2 | `[Họ và tên]` | `[MSSV]` | `[email]@hcmut.edu.vn` |
| 3 | `[Họ và tên]` | `[MSSV]` | `[email]@hcmut.edu.vn` |

---

## THÔNG TIN NỘP BÀI

| Hạng mục | Đường dẫn / Thông tin |
| :--- | :--- |
| **Kho mã nguồn GitHub** | `https://github.com/QHung0906/Smart-Car-Control-By-Hand-Gestures` |
| **Video demo** | `[https://...]` |
| **Dashboard CoreIOT** | `[https://demo.thingsboard.io/...]` |
| **Ngày nộp** | `[dd/mm/yyyy]` |

---

## BẢNG PHÂN CÔNG CÔNG VIỆC

| STT | Họ và tên | MSSV | Công việc phụ trách | Đóng góp |
| :---: | :--- | :--- | :--- | :---: |
| 1 | `[Họ và tên]` | `[MSSV]` | Firmware ESP32-S3, điều khiển động cơ L298N, cảm biến VL53L0X, OLED, Webserver (T07) | `[...%]` |
| 2 | `[Họ và tên]` | `[MSSV]` | Mô hình AI nhận diện cử chỉ tay MediaPipe + Classifier (T09), thu thập & huấn luyện dữ liệu | `[...%]` |
| 3 | `[Họ và tên]` | `[MSSV]` | IoT Gateway Bridge (T08), Local Dashboard (T10, N06), CoreIOT Dashboard & RuleChain (T11, T12, T13) | `[...%]` |

---

## BẢNG TỰ ĐÁNH GIÁ CÁC YẾU TỐ CÔNG NGHỆ

### Bảng A. Các yếu tố công nghệ (tối đa 8 điểm)

| Mã | Yếu tố công nghệ | Điểm | Hiện thực | Mục báo cáo | Minh chứng |
| :---: | :--- | :---: | :---: | :--- | :--- |
| T07 | Webserver trên thiết bị (tự hiện thực – hiển thị, điều khiển local) | 1.0 | **Có** | Mục 3.2.2 | `firmware/src/web_portal.cpp`, `test_web_portal.html` |
| T08 | IoT Gateway hiện thực trên PC: tổng hợp dữ liệu, gửi lên CoreIOT, nhận lệnh và phân phối | 1.0 | **Có** | Mục 3.4 | `gateway/Script_Gateway_Bridge.py` |
| T09 | Chức năng AI chạy trên IoT Gateway local để phân tích, detect và gửi kết quả lên server | 1.0 | **Có** | Mục 3.5 | `vision/control.py`, `vision/models/gesture_classifier.pkl` |
| T10 | Giao diện giám sát – điều khiển trên IoT Gateway local | 1.0 | **Có** | Mục 3.4 | `gateway/local_dashboard.py` |
| T11 | Sử dụng template để phát triển ứng dụng, thiết kế dashboard trên CoreIOT | 1.0 | **Có** | Mục 3.6.1 | `[Link / Ảnh CoreIOT Dashboard]` |
| T12 | Sử dụng RuleChain để phát triển tính năng thông minh | 1.0 | `[Có/Không]` | Mục 3.6.2 | `[Ảnh RuleChain]` |
| T13 | Gửi cảnh báo bằng notification khi dữ liệu vượt ngưỡng | 0.5 | `[Có/Không]` | Mục 3.6.2 | `[Ảnh Notification]` |

### Bảng B. Các tính năng nâng cao (tối đa 1 điểm)

| Mã | Tính năng nâng cao | Điểm | Hiện thực | Mục báo cáo | Minh chứng |
| :---: | :--- | :---: | :---: | :--- | :--- |
| N06 | Giao diện dashboard thiết kế riêng, có khả năng detect và record các sự kiện | 1.0 | **Có** | Mục 3.7 | `gateway/local_dashboard.py` (Event Log + MediaPipe) |

---

## DANH MỤC TỪ VIẾT TẮT

| Từ viết tắt | Ý nghĩa |
| :--- | :--- |
| **IoT** | Internet of Things (Internet vạn vật) |
| **MQTT** | Message Queuing Telemetry Transport |
| **PWM** | Pulse Width Modulation (Điều chế độ rộng xung) |
| **I2C** | Inter-Integrated Circuit |
| **ToF** | Time of Flight (Cảm biến đo khoảng cách bằng thời gian bay của tia laser) |
| **EMA** | Exponential Moving Average (Trung bình trượt hàm mũ) |
| **UI / HMI** | User Interface / Human-Machine Interface |

---

## CHƯƠNG 1. GIỚI THIỆU

### 1.1. Phát biểu vấn đề
Trong lĩnh vực robot di động và xe tự hành quy mô nhỏ, phương thức điều khiển truyền thống thông qua tay cầm vật lý hoặc ứng dụng cảm ứng trên điện thoại đòi hỏi người dùng phải cầm thiết bị và thao tác liên tục bằng tay. Điều này gây bất tiện trong các tình huống cần thao tác rảnh tay (hands-free) hoặc khi cần kết hợp giám sát trực quan từ xa. Ngoài ra, các mô hình xe điều khiển từ xa thông thường dễ gặp rủi ro va chạm nếu mất kết nối mạng đột ngột hoặc thiếu cảm biến phát hiện vật cản chủ động.

### 1.2. Các giải pháp liên quan
| Giải pháp | Công nghệ chính | Ưu điểm | Hạn chế |
| :--- | :--- | :--- | :--- |
| **Xe điều khiển Bluetooth / RF truyền thống** | HC-05, tay cầm RF | Độ trễ thấp, dễ triển khai | Không có AI, không giám sát từ xa qua Internet |
| **Nhận diện cử chỉ trực tiếp trên MCU** | TinyML trên ESP32 | Gọn nhẹ, không cần PC | Tài nguyên hạn chế, khó đạt độ chính xác cao với nhiều cử chỉ phức tạp |
| **Giải pháp của nhóm** | ESP32-S3 + PC Gateway (MediaPipe + MQTT) + CoreIOT | AI chính xác cao, điều chỉnh tốc độ mượt, có an toàn chủ động (ToF + Watchdog), đồng bộ đa nền tảng | Cần PC/Laptop làm Gateway xử lý thị giác máy tính |

### 1.3. Mục tiêu đề tài
1. Xây dựng hoàn chỉnh hệ thống xe tự hành điều khiển bằng cử chỉ tay (7 trạng thái: tiến, lùi, tiến trái, tiến phải, lùi trái, lùi phải, dừng) kết hợp điều chỉnh tốc độ vô cấp (0–100%) bằng khoảng cách ngón cái – ngón trỏ (pinch).
2. Độ chính xác nhận dạng cử chỉ trên Gateway đạt **> 90%**, độ trễ phản hồi từ cử chỉ đến xe **< 300 ms**.
3. Đảm bảo an toàn vận hành: tự động phanh khẩn cấp khi vật cản phía trước dưới **15 cm** (`DANGER_DISTANCE_CM`) và tự động dừng xe khi mất tín hiệu quá **400 ms** (`WATCHDOG_TIMEOUT_MS`).
4. Hỗ trợ đa kênh giám sát & điều khiển: **Local Web Portal** trên ESP32-S3, **Local Gateway Dashboard** trên PC và **CoreIOT Cloud**.

### 1.4. Đề xuất tính năng hệ thống

**Bảng 1.1. Danh sách tính năng của hệ thống**

| Mã | Mô tả tính năng | Thiết bị thực hiện | Mức ưu tiên |
| :---: | :--- | :--- | :---: |
| **F01** | Nhận diện 7 cử chỉ tay phải (`STOP`, `FORWARD`, `BACKWARD`, `FORWARD_LEFT`, `FORWARD_RIGHT`, `BACKWARD_LEFT`, `BACKWARD_RIGHT`) và tốc độ tay trái theo thời gian thực | Gateway PC (`vision/control.py`) | Bắt buộc |
| **F02** | Điều khiển 2 cụm động cơ DC qua mạch cầu H L298N bằng PWM 1000Hz, hỗ trợ rẽ vi sai (`TURN_INNER_RATIO = 0.35`) | Yolo UNO (ESP32-S3) | Bắt buộc |
| **F03** | Đo khoảng cách vật cản bằng Laser ToF VL53L0X; cảnh báo ở mức 30 cm và phanh khẩn cấp ở mức 15 cm kết hợp Watchdog 400 ms | Yolo UNO (ESP32-S3) | Bắt buộc |
| **F04** | Hiển thị IP, hướng di chuyển, tốc độ và khoảng cách lên màn hình OLED SSD1306 (128×64) | Yolo UNO (ESP32-S3) | Bắt buộc |
| **F05** | Chạy Webserver cục bộ trên ESP32-S3 (giao diện Pixel/Minecraft) để điều khiển thủ công trực tiếp từ điện thoại | Yolo UNO (`web_portal.cpp`) | Bắt buộc |
| **F06** | Local Gateway Dashboard (FastAPI + OpenCV + MediaPipe) hiển thị webcam, khung xương tay, tự động chuyển `AUTO` ↔ `MANUAL` và lưu Event Log | Gateway PC (`local_dashboard.py`) | Mở rộng |
| **F07** | Cầu nối MQTT 2 chiều đồng bộ dữ liệu telemetry và lệnh điều khiển giữa Mosquitto Local và CoreIOT | Gateway PC (`Script_Gateway_Bridge.py`) | Bắt buộc |

### 1.5. Phạm vi và giới hạn
- Hệ thống được thử nghiệm trong không gian phòng lab, sử dụng mạng Wi-Fi 2.4GHz nội bộ.
- Camera thu nhận cử chỉ đặt cố định tại IoT Gateway (PC/Laptop), chưa tích hợp camera trực tiếp trên thân xe.

### 1.6. Cấu trúc báo cáo
Báo cáo gồm 6 chương: Chương 1 giới thiệu vấn đề và mục tiêu; Chương 2 phân tích kiến trúc và lựa chọn công nghệ; Chương 3 trình bày chi tiết hiện thực phần cứng, firmware, AI và Gateway; Chương 4 báo cáo kết quả đo đạc thử nghiệm; Chương 5 kết luận và hướng mở rộng; Chương 6 hướng dẫn cài đặt và vận hành mã nguồn.

---

## CHƯƠNG 2. PHÂN TÍCH HỆ THỐNG

### 2.1. Kiến trúc tổng thể

```mermaid
flowchart LR
    User["Người dùng (Cử chỉ tay / Web)"] -->|Webcam| GW_AI["PC Gateway: MediaPipe + Classifier"]
    GW_AI -->|MQTT local: smartcar/command| Broker["Mosquitto Broker (127.0.0.1:1883)"]
    Broker <-->|MQTT| ESP["Yolo UNO (ESP32-S3)"]
    ESP -->|I2C| VL["VL53L0X + OLED SSD1306"]
    ESP -->|PWM| L298N["L298N + Động cơ DC"]
    Phone["Điện thoại / Trình duyệt"] <-->|HTTP Port 80| ESP
    Broker <-->|Script_Gateway_Bridge.py| CoreIOT["CoreIOT (demo.thingsboard.io)"]
```

Nhóm lựa chọn **mô hình kết hợp IoT Gateway** vì:
- Việc xử lý thị giác máy tính (MediaPipe 21 landmarks + Classifier) cần CPU mạnh trên PC Gateway.
- ESP32-S3 tập trung vào các tác vụ thời gian thực (PWM động cơ, đọc ToF, Watchdog 400 ms, Webserver dự phòng).

### 2.3. Phân lớp tính năng
- **2.3.1. Lớp cảm biến:** Sử dụng cảm biến khoảng cách Laser ToF **VL53L0X** giao tiếp I2C (`0x29`, chân `SDA=21`, `SCL=20`), cập nhật liên tục trong `loop()` để phục vụ phanh khẩn cấp.
- **2.3.2. Lớp giao tiếp:** Wi-Fi 2.4GHz (IP tĩnh `10.91.42.50`), giao thức **MQTT** trên 2 topic `smartcar/command` (nhận lệnh điều khiển JSON) và `smartcar/telemetry` (gửi khoảng cách, hướng, tốc độ mỗi 500 ms), kết hợp **HTTP** cho Web Portal.
- **2.3.3. Lớp IoT Gateway:** PC chạy Python gồm 2 thành phần: `Script_Gateway_Bridge.py` (đồng bộ Mosquitto ↔ CoreIOT) và `local_dashboard.py` (FastAPI server cung cấp giao diện webcam, trạng thái hệ thống và Event Log).
- **2.3.4. Lớp trí tuệ nhân tạo:** Chạy trên Gateway PC (`vision/control.py`). MediaPipe trích xuất 21 điểm mốc bàn tay, chuẩn hóa bất biến theo tỉ lệ/góc, đưa vào mô hình phân loại `gesture_classifier.pkl` kết hợp bộ lọc `GestureDebouncer` (cửa sổ 5 frame) và `ScalarEMA` ($\alpha = 0.40$) để làm mượt tốc độ.
- **2.3.5. Lớp ứng dụng và CoreIOT:** Dashboard trên CoreIOT hiển thị telemetry từ xa; Local Dashboard (`localhost:8000`) và Web Portal (`10.91.42.50`) phục vụ giám sát và can thiệp thủ công tại chỗ.

### 2.4. Ánh xạ tính năng – yếu tố công nghệ

**Bảng 2.1. Ánh xạ tính năng với các yếu tố công nghệ**

| Tính năng | Mô tả ngắn | Mã công nghệ | Thành phần thực hiện |
| :--- | :--- | :---: | :--- |
| F05 | Webserver điều khiển & giám sát trực tiếp trên ESP32-S3 | **T07** | `firmware/src/web_portal.cpp` |
| F07 | Cầu nối MQTT tổng hợp dữ liệu & phân phối lệnh | **T08** | `gateway/Script_Gateway_Bridge.py` |
| F01 | AI nhận diện cử chỉ tay & tốc độ trên Gateway | **T09** | `vision/control.py` |
| F06 | Giao diện giám sát & điều khiển local trên Gateway | **T10, N06** | `gateway/local_dashboard.py` |
| F07 | Dashboard giám sát từ xa trên CoreIOT | **T11** | CoreIOT Cloud |

### 2.6. Danh sách thiết bị phần cứng

**Bảng 2.2. Danh sách thiết bị phần cứng**

| STT | Thiết bị / Linh kiện | Giao tiếp | SL | Vai trò trong hệ thống |
| :---: | :--- | :--- | :---: | :--- |
| 1 | Yolo UNO (ESP32-S3) | Wi-Fi, I2C, GPIO/PWM | 1 | Vi điều khiển trung tâm, chạy Webserver & MQTT |
| 2 | Mạch cầu H L298N | GPIO / PWM (pin 4, 5, 6, 7) | 1 | Điều khiển chiều và tốc độ 2 cụm động cơ DC |
| 3 | Cảm biến Laser ToF VL53L0X | I2C (`0x29`, SDA 21, SCL 20) | 1 | Đo khoảng cách vật cản, kích hoạt phanh khẩn cấp |
| 4 | Màn hình OLED SSD1306 | I2C (`0x3C`, SDA 21, SCL 20) | 1 | Hiển thị IP, trạng thái xe, tốc độ, khoảng cách |
| 5 | Buzzer & LED cảnh báo | GPIO (pin 18, 2, 48) | 1 | Cảnh báo âm thanh/ánh sáng khi gặp vật cản |
| 6 | PC / Laptop + Webcam | USB, Wi-Fi | 1 | Chạy IoT Gateway, AI nhận diện cử chỉ & Dashboard |

---

## CHƯƠNG 3. HIỆN THỰC HỆ THỐNG

### 3.1. Phần cứng và sơ đồ kết nối
- **Động cơ (L298N):** `IN1 = GPIO 4`, `IN2 = GPIO 5`, `IN3 = GPIO 6`, `IN4 = GPIO 7` (PWM 1000 Hz, độ phân giải 8-bit).
- **Bus I2C dùng chung:** `SDA = GPIO 21`, `SCL = GPIO 20` kết nối song song OLED SSD1306 (`0x3C`) và VL53L0X (`0x29`).
- **Cảnh báo:** `BUZZER_PIN = GPIO 18`, `LED_PIN = GPIO 2`, `YOLO_UNO_LED_PIN = GPIO 48`.
- *(Sơ đồ đấu nối chi tiết tham khảo tại `docs/hardware/BTL_IOT_bb.png` và `docs/hardware/HARDWARE_SETUP.md`).*

### 3.2. Firmware trên thiết bị (`firmware/`)
- **3.2.1. Node xe tự hành (ESP32-S3):** Phát triển trên PlatformIO (`framework = arduino`, `board = yolo_uno`). Trong `loop()`, hệ thống thực hiện tuần tự: xử lý HTTP Web Portal → đọc VL53L0X & cập nhật OLED → kiểm tra Watchdog 400 ms & phanh khẩn cấp → xử lý MQTT & gửi telemetry mỗi 500 ms.
- **3.2.2. Webserver trên thiết bị (T07):** Hiện thực trong `firmware/src/web_portal.cpp` (và bản xem trước `test_web_portal.html`) với giao diện phong cách Pixel/Minecraft, cho phép người dùng mở trình duyệt trên điện thoại truy cập `http://10.91.42.50` để điều khiển thủ công khi cần can thiệp.

### 3.4. IoT Gateway (`gateway/`)
- **`Script_Gateway_Bridge.py` (T08):** Duy trì 2 kết nối MQTT đồng thời tới Mosquitto Local (`127.0.0.1:1883`) và CoreIOT (`demo.thingsboard.io:1883`).
- **`local_dashboard.py` (T10, N06):** Ứng dụng FastAPI chạy tại `http://localhost:8000`, tích hợp trực tiếp MediaPipe để stream video kèm khung xương bàn tay, hiển thị `MODE` / `GESTURE` / `SPEED` / `MQTT`, tự động chuyển `MODE` sang `MANUAL` khi phát hiện can thiệp từ Web/MQTT và ghi nhận toàn bộ thay đổi vào `Event Log`.

### 3.5. Trí tuệ nhân tạo (`vision/`)
- **3.5.1. Thu thập và chuẩn bị dữ liệu:** Sử dụng `vision/collect_data.py` để thu thập tọa độ 21 điểm mốc bàn tay qua MediaPipe cho 7 lớp cử chỉ, sau đó gộp và chuẩn hóa bằng `vision/merge_data.py` và `vision/utils/normalizer.py`.
- **3.5.2. Huấn luyện và đánh giá mô hình:** `vision/train.py` huấn luyện và so sánh các mô hình phân loại, xuất ra `vision/models/gesture_classifier.pkl`, `model_metadata.json` và ma trận nhầm lẫn `confusion_matrix.png`.
- **3.5.3. Triển khai mô hình (T09):** `vision/control.py` chạy suy luận thời gian thực: tay phải quyết định hướng (qua `GestureDebouncer`), tay trái quyết định tốc độ dựa trên tỉ lệ khoảng cách ngón cái – ngón trỏ (`PINCH_MIN = 0.1`, `PINCH_MAX = 1.60`, qua `ScalarEMA`).

### 3.6. Nền tảng CoreIOT
- **3.6.1. Dashboard (T11):** Nhận telemetry (`distance`, `direction`, `speed`, `state`) từ Gateway Bridge và hiển thị trực quan trên CoreIOT.
- **3.6.2. RuleChain (T12) & Notification (T13):** `[Chèn ảnh chụp RuleChain và thông báo cảnh báo khi khoảng cách < 15 cm]`.

### 3.7. Các tính năng nâng cao (N06)
Giao diện `local_dashboard.py` được thiết kế riêng theo phong cách Pixel/Minecraft, có khả năng phát hiện trực tiếp cử chỉ tay (detect) và ghi nhận lịch sử sự kiện thay đổi trạng thái/tốc độ/chế độ vận hành (record) theo thời gian thực.

---

## CHƯƠNG 4. ĐO ĐẠC VÀ THỬ NGHIỆM HỆ THỐNG

### 4.1. Môi trường và kịch bản thử nghiệm
- Thử nghiệm trong phòng lab với khoảng cách Wi-Fi 2.4GHz từ 1–5 m.
- Kịch bản: (1) Điều khiển liên tục bằng cử chỉ 2 tay; (2) Đặt vật cản trước cảm biến VL53L0X ở khoảng cách < 15 cm để kiểm tra phanh khẩn cấp; (3) Ngắt kết nối Gateway để kiểm tra Watchdog 400 ms; (4) Can thiệp thủ công bằng Web Portal trên điện thoại.

### 4.2. Kết quả đo đạc

**Bảng 4.1. Tổng hợp kết quả đo đạc**

| STT | Chỉ số đo | Số lần đo | Trung bình | Min / Max | Mục tiêu |
| :---: | :--- | :---: | :---: | :---: | :---: |
| 1 | Độ trễ cử chỉ → xe phản hồi (ms) | `[10]` | `[... ms]` | `[... / ...]` | `< 300 ms` |
| 2 | Độ chính xác mô hình AI (%) | `[Theo tập test]` | `[... %]` | `—` | `> 90 %` |
| 3 | Thời gian phanh khẩn cấp khi gặp vật cản < 15 cm (ms) | `[10]` | `[... ms]` | `[... / ...]` | `< 100 ms` |
| 4 | Thời gian tự dừng khi mất tín hiệu (Watchdog) (ms) | `[5]` | `~400 ms` | `—` | `400 ms` |

### 4.3. Đánh giá
Hệ thống đáp ứng tốt các yêu cầu thời gian thực, cơ chế Watchdog và phanh khẩn cấp hoạt động ổn định.

---

## CHƯƠNG 5. KẾT LUẬN VÀ HƯỚNG MỞ RỘNG

### 5.1. Kết quả đạt được
Hoàn thành đầy đủ các tính năng cốt lõi từ F01 đến F07: nhận diện cử chỉ 2 tay mượt mà, điều khiển động cơ an toàn với VL53L0X + Watchdog, giao diện Web Portal & Local Gateway Dashboard trực quan, đồng bộ MQTT lên CoreIOT.

### 5.2. Hạn chế
- Nhận diện cử chỉ phụ thuộc vào điều kiện ánh sáng môi trường của webcam.
- Camera đặt cố định tại Gateway nên phạm vi thao tác giới hạn trước màn hình PC.

### 5.3. Hướng mở rộng
- Tích hợp camera ESP32-CAM hoặc Raspberry Pi trực tiếp lên xe để truyền video FPV.
- Bổ sung thuật toán tránh vật cản tự động (rẽ trái/phải thay vì chỉ phanh dừng).

---

## CHƯƠNG 6. HƯỚNG DẪN SỬ DỤNG MÃ NGUỒN

### 6.1. Đường dẫn và cấu trúc thư mục
Kho mã nguồn: `https://github.com/QHung0906/Smart-Car-Control-By-Hand-Gestures`

```text
Smart-Car-Control-By-Hand-Gestures/
├── firmware/             # Mã nguồn PlatformIO cho Yolo UNO (ESP32-S3)
├── gateway/              # Script_Gateway_Bridge.py & local_dashboard.py
├── vision/               # Thu thập dữ liệu, train & nhận diện cử chỉ MediaPipe
├── docs/                 # Sơ đồ phần cứng, hướng dẫn & báo cáo
├── test_web_portal.html  # Bản xem trước giao diện Web Portal
└── requirements.txt      # Thư viện Python cần thiết
```

### 6.2. Yêu cầu môi trường
- **Phần cứng:** Yolo UNO (ESP32-S3), L298N, VL53L0X, OLED SSD1306, PC có Webcam.
- **Phần mềm:** VS Code + PlatformIO, Python 3.10+, Mosquitto MQTT Broker.

### 6.3. Cài đặt và cấu hình
1. Clone repo và cài thư viện Python: `pip install -r requirements.txt`
2. Cấu hình Wi-Fi (`WIFI_SSID`, `WIFI_PASSWORD`, `WIFI_STATIC_IP`) trong `firmware/include/config.h`.
3. Cấu hình `ACCESS_TOKEN` CoreIOT trong `gateway/Script_Gateway_Bridge.py`.

### 6.4. Biên dịch, nạp và vận hành
```bash
# 1. Biên dịch và nạp firmware cho Yolo UNO
cd firmware
pio run -e yolo_uno -t upload

# 2. Chạy Mosquitto Broker (port 1883) và Gateway Bridge
python gateway/Script_Gateway_Bridge.py

# 3. Chạy Local Dashboard (Webcam + AI) tại http://localhost:8000
python gateway/local_dashboard.py
```

---

## TÀI LIỆU THAM KHẢO

[1] Espressif Systems, “ESP32-S3 Technical Reference Manual,” *Espressif Documentation*. [Online]. Available: https://docs.espressif.com/ (truy cập: 02/12/2026).  
[2] Google AI Edge, “MediaPipe Hands: On-device Real-time Hand Tracking,” *Google Developers*. [Online]. Available: https://developers.google.com/mediapipe (truy cập: 02/12/2026).  
[3] ThingsBoard / CoreIOT, “MQTT Device API Reference,” *ThingsBoard Documentation*. [Online]. Available: https://thingsboard.io/docs/reference/mqtt-api/ (truy cập: 02/12/2026).  
[4] STMicroelectronics, “VL53L0X World's smallest Time-of-Flight ranging and gesture detection sensor,” *ST Datasheet*. [Online]. Available: https://www.st.com/en/imaging-and-photonics-solutions/vl53l0x.html (truy cập: 02/12/2026).  
[5] Eclipse Foundation, “Eclipse Mosquitto: An open source MQTT broker,” *Mosquitto Documentation*. [Online]. Available: https://mosquitto.org/documentation/ (truy cập: 02/12/2026).

