# Tài Liệu Kỹ Thuật Phần Cứng Và Sơ Đồ Đấu Nối

Tài liệu này cung cấp toàn bộ thông số linh kiện, bảng ánh xạ chân GPIO vi điều khiển và nguyên tắc cấp nguồn an toàn cho hệ thống Xe Tự hành Thông minh.

---

## 1. Danh Sách Linh Kiện Phần Cứng

| TT | Tên linh kiện | Thông số kỹ thuật và Phiên bản | Số lượng | Vai trò trong hệ thống |
|---|---|---|---|---|
| 1 | Bo mạch vi điều khiển | ESP32-S3 Yolo Uno | 01 | Bộ xử lý trung tâm tầng Edge, chạy TinyML, I2C và Webserver |
| 2 | Cảm biến khoảng cách Laser | VL53L0X V2, giao tiếp I2C | 01 | Đo khoảng cách vật cản phía trước xe với độ chính xác cao |
| 3 | Màn hình hiển thị | OLED SSD1306 kích thước 0.96 inch, độ phân giải 128x64, giao tiếp I2C | 01 | Hiển thị địa chỉ IP kết nối, trạng thái xe và khoảng cách đo được |
| 4 | Mạch điều khiển động cơ | Module cầu H L298N màu đỏ, điện áp động cơ tối đa 35V, dòng đỉnh 2A mỗi kênh | 01 | Điều khiển hướng và tốc độ 4 động cơ DC |
| 5 | Động cơ và Bánh xe | Động cơ DC giảm tốc TT tỷ số truyền 1:48 kèm bánh xe robot | 04 | Cơ cấu chấp hành chuyển động xe |
| 6 | Khung xe | Khung xe mica 4 bánh kèm ốc vít và trụ đồng cố định | 01 | Khung bệ cơ khí nâng đỡ toàn bộ hệ thống |
| 7 | Nguồn cấp động cơ | 2 cell pin Li-ion 18650 mắc nối tiếp, điện áp danh định 7.4V kèm khay pin | 01 | Cấp năng lượng riêng cho mạch công suất L298N |
| 8 | Còi báo động | Buzzer 5V | 01 | Phát tín hiệu âm thanh cảnh báo va chạm |
| 9 | Dây nối mạch | Dây cắm breadboard đực - cái, cái - cái, đực - đực | 01 bộ | Kết nối tín hiệu giữa các module |
| 10 | Công tắc chuyển đổi nguồn | Switch on/off | 01 | Bật/tắt nguồn hệ thống |


---

## 2. Bảng Ma Trận Đấu Nối Chân GPIO

### 2.1. Kết Nối Mạch Công Suất L298N

Sử dụng dải chân Digital D2 đến D5 liên tiếp ở góc phải bo Yolo UNO:
* Chân IN1 nối cọc D2 (GPIO 5) trên Yolo UNO, điều khiển chiều quay động cơ bên trái.
* Chân IN2 nối cọc D3 (GPIO 6) trên Yolo UNO, điều khiển chiều quay động cơ bên trái.
* Chân IN3 nối cọc D4 (GPIO 7) trên Yolo UNO, điều khiển chiều quay động cơ bên phải.
* Chân IN4 nối cọc D5 (GPIO 8) trên Yolo UNO, điều khiển chiều quay động cơ bên phải.
* Cọc OUT1 và OUT2 nối song song 2 động cơ phía bên trái.
* Cọc OUT3 và OUT4 nối song song 2 động cơ phía bên phải.

### 2.2. Kết Nối Bus I2C 

Để tránh xung đột và nghẽn bus I2C, màn hình OLED và cảm biến Laser VL53L0X được tách ra 2 bus I2C phần cứng độc lập trên Yolo UNO:

* **Bus OLED SSD1306 @ 400kHz:**
  * `SDA` nối vào cọc **`SDA` (GPIO 11 / A4)** trên Yolo UNO.
  * `SCL`/`SCK` nối vào cọc **`SCL` (GPIO 12 / A5)** trên Yolo UNO.
* **Bus Laser ToF VL53L0X @ 100kHz:**
  * `SDA` nối vào cọc **`D6` (GPIO 9)** trên Yolo UNO.
  * `SCL` nối vào cọc **`D7` (GPIO 10)** trên Yolo UNO.
* **Nguồn 3.3V & GND (Lưu ý thứ tự chân bị đảo giữa 2 module):**
  * Trên **GY-VL53L0X (mạch xanh):** thứ tự là **`VIN` – `GND` – `SCL` – `SDA`** $\rightarrow$ nối `VIN` vào **`3V3`**, `GND` vào **`GND`**.
  * Trên **OLED 0.96":** thứ tự là **`GND` – `VDD` – `SCK` – `SDA`** $\rightarrow$ nối `VDD` vào **`3V3`**, `GND` vào **`GND`**.
* **Lưu ý:** Khi lắp lên khung xe chạy thật, hãy hàn chắc chân header và cố định đầu giắc bằng keo nến/băng keo để tránh rung lắc làm chớp nguồn bus I2C.

### 2.3. Kết Nối Thiết Bị Cảnh Báo

* Cực dương Buzzer nối vào cọc D9 (GPIO 18) trên Yolo UNO, cực âm nối GND.
* Đèn LED: Sử dụng trực tiếp đèn LED tích hợp sẵn trên bo tại cọc D13 (GPIO 48), hoặc nối LED ngoài vào cọc A1 (GPIO 2) qua điện trở 220 Ohm xuống GND.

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

