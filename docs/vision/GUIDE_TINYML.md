# Hướng Dẫn Thiết Lập Dự Án Edge Impulse & Mô Hình TinyML (Tiêu chí T05)

Tài liệu này hướng dẫn chi tiết quy trình tạo tập dữ liệu mẫu mô phỏng, thiết lập dự án trên nền tảng Edge Impulse và đánh giá mô hình TinyML (Edge AI) cho bài toán phát hiện sự cố xe (Chạy bình thường / Va chạm / Kẹt xe). Mô hình sau khi huấn luyện sẽ được tối ưu hóa để nạp trực tiếp vào vi điều khiển ESP32-S3.

---

## 1. Mục Tiêu (Tiêu chí T05)
- Xây dựng thành công mô hình TinyML phân loại 3 trạng thái của xe dựa trên dữ liệu cảm biến gia tốc và con quay hồi chuyển (IMU):
  - `NORMAL`: Xe chạy bình thường trên đường bằng phẳng.
  - `CRASH`: Xe gặp va chạm mạnh, lật xe.
  - `STUCK`: Xe bị kẹt bánh, động cơ gồng lên nhưng không di chuyển.
- Tối ưu hóa mô hình để chạy trực tiếp trên vi điều khiển (Edge AI) với độ trễ suy luận (Inferencing time) < 5ms và dung lượng RAM tiêu tốn < 10KB.

---

## 2. Quy Trình Tạo Dữ Liệu Mẫu (Mô phỏng)

Nhóm sử dụng script Python để sinh dữ liệu mẫu  mô phỏng nhằm xây dựng trước luồng xử lý.

- **File script:** `tinyml/generate_data.py`
- **Cách chạy:** 
  
  python tinyml/generate_data.py

  
## 3. Cơ chế sinh dữ  liệu

Sinh ra 150 file CSV (50 file/trạng thái), mỗi file dài 2 giây ở tần số lấy mẫu 50Hz (100 dòng dữ liệu).

Dữ liệu bao gồm 6 trục cảm biến: accX, accY, accZ (Gia tốc) và gyroX, gyroY, gyroZ (Con quay hồi chuyển).

Sử dụng các hàm toán học (Sin, Exp) để mô phỏng đặc trưng vật lý:

NORMAL: Dao động hình sin nhẹ, nhiễu nền thấp.

CRASH: Tạo xung nhọn cực lớn bằng hàm suy giảm math.exp().

STUCK: Nhiễu hỗn loạn với biên độ trung bình.

## 4. Các Bước Thiết Lập Trên Edge Impulse
Bước 1: Upload dữ liệu
Bước 2: Thiết kế Impulse (T05)
Bước 3: Trích xuất đặc trưng (Generate Features)
Bước 4: Huấn luyện mô hình (Train Model)
