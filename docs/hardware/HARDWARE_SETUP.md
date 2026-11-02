# Tài Liệu Kỹ Thuật Phần Cứng Và Sơ Đồ Đấu Nối

Tài liệu này cung cấp toàn bộ thông số linh kiện, bảng ánh xạ chân GPIO vi điều khiển và nguyên tắc cấp nguồn an toàn cho hệ thống Xe Tự hành Thông minh.

---

## 1. Danh Sách Linh Kiện Phần Cứng

| TT | Tên linh kiện | Thông số kỹ thuật và Phiên bản | Số lượng | Vai trò trong hệ thống |
|---|---|---|---|---|
| 1 | Bo mạch vi điều khiển | ESP32-S3 DevKitC-1 hoặc ESP32 WROOM DevKit V1 | 01 | Bộ xử lý trung tâm tầng Edge, chạy TinyML, I2C và Webserver |
| 2 | Cảm biến khoảng cách Laser | VL53L0X bản màu tím V2, giao tiếp I2C, chân VIN, GND, SCL, SDA, GPIO1, XSHUT | 01 | Đo khoảng cách vật cản phía trước xe với độ chính xác cao |
| 3 | Màn hình hiển thị | OLED SSD1306 kích thước 0.96 inch, độ phân giải 128x64, giao tiếp I2C | 01 | Hiển thị địa chỉ IP kết nối, trạng thái xe và khoảng cách đo được |
| 4 | Mạch điều khiển động cơ | Module cầu H L298N màu đỏ, điện áp động cơ tối đa 35V, dòng đỉnh 2A mỗi kênh | 01 | Điều khiển hướng và tốc độ 4 động cơ DC |
| 5 | Động cơ và Bánh xe | Động cơ DC giảm tốc TT tỷ số truyền 1:48 kèm bánh xe robot | 04 | Cơ cấu chấp hành chuyển động xe |
| 6 | Khung xe robot | Khung xe mica 4 bánh kèm ốc vít và trụ đồng cố định | 01 | Khung bệ cơ khí nâng đỡ toàn bộ hệ thống |
| 7 | Nguồn cấp động cơ | 2 cell pin Li-ion 18650 mắc nối tiếp, điện áp danh định 7.4V kèm khay pin | 01 | Cấp năng lượng riêng cho mạch công suất L298N |
| 8 | Còi báo động | Buzzer chủ động 5V | 01 | Phát tín hiệu âm thanh cảnh báo va chạm |
| 9 | Đèn LED báo trạng thái | LED đơn màu đỏ đường kính 5mm kèm điện trở hạn dòng 220 Ohm | 01 | Báo hiệu trạng thái hoạt động và phản hồi kiểm thử |
| 10 | Dây nối mạch | Dây cắm breadboard đực - cái, cái - cái, đực - đực | 01 bộ | Kết nối tín hiệu giữa các module |

---

## 2. Bảng Ma Trận Đấu Nối Chân GPIO

### 2.1. Kết Nối Mạch Công Suất L298N

* Chân IN1 nối GPIO 4 trên ESP32, điều khiển chiều quay động cơ bên trái.
* Chân IN2 nối GPIO 5 trên ESP32, điều khiển chiều quay động cơ bên trái.
* Chân IN3 nối GPIO 6 trên ESP32, điều khiển chiều quay động cơ bên phải.
* Chân IN4 nối GPIO 7 trên ESP32, điều khiển chiều quay động cơ bên phải.
* Cọc OUT1 và OUT2 nối song song 2 động cơ phía bên trái.
* Cọc OUT3 và OUT4 nối song song 2 động cơ phía bên phải.

### 2.2. Kết Nối Bus I2C Dùng Chung

Cảm biến Laser VL53L0X và màn hình OLED SSD1306 dùng chung đường truyền I2C:

* Chân SDA của VL53L0X và SSD1306 nối chung vào GPIO 21 trên ESP32.
* Chân SCL của VL53L0X và SSD1306 nối chung vào GPIO 20 trên ESP32.
* Chân VIN hoặc VCC của cả hai linh kiện nối vào chân 3V3 trên ESP32.
* Chân GND của cả hai linh kiện nối vào chân GND trên ESP32.
* Chân XSHUT của cảm biến VL53L0X nối vào mức logic cao 3V3 để kích hoạt cảm biến.
* Địa chỉ I2C phần cứng: Màn hình OLED SSD1306 là 0x3C, Cảm biến Laser VL53L0X là 0x29.

### 2.3. Kết Nối Thiết Bị Cảnh Báo

* Cực dương Buzzer nối vào GPIO 18 trên ESP32, cực âm nối GND.
* Chân Anode của LED đỏ nối qua điện trở 220 Ohm vào GPIO 2 trên ESP32, chân Cathode nối GND.

---

## 3. Nguyên Tắc Cấp Nguồn Và An Toàn Điện

1. Nguồn động cơ độc lập: Cực dương pin 7.4V nối trực tiếp vào cọc +12V hoặc VS của mạch L298N. Tuyệt đối không nối nguồn 7.4V vào bất kỳ chân nào của bo ESP32.
2. Nguồn vi điều khiển: Cấp điện áp 5V từ cọc 5V của L298N hoặc cáp USB máy tính vào chân 5V hoặc VIN của ESP32.
3. Mass chung: Cực âm của khối pin 7.4V, chân GND của L298N, chân GND của ESP32 cùng toàn bộ cảm biến, OLED, Buzzer và LED bắt buộc phải nối thông mạch với nhau về cùng một điểm chung GND.

---

## 4. Tệp Tin Bản Vẽ Kỹ Thuật

Các tệp bản vẽ đã được chuẩn hóa và lưu trữ trong thư mục này:

* Sơ đồ nguyên lý mạch hoàn chỉnh dạng vector: BTL_IOT.PDF
* Bản vẽ sơ đồ nguyên lý định dạng ảnh: BTL_IOT.bmp
* Sơ đồ lắp ráp mô phỏng cắm dây trực quan: BTL_IOT_bb.png

