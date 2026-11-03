# Hướng Dẫn Vận Hành Module Vision Real-time 

Tài liệu này hướng dẫn chi tiết cách vận hành module Vision thời gian thực: từ thu thập hình ảnh webcam, nhận diện cử chỉ điều hướng, cho đến thuật toán tính tốc độ và các bộ lọc chống rung/lọc nhiễu.

---

## 1. Kiến Trúc Luồng Dữ Liệu

Module hoạt động theo luồng xử lý sau:
[Webcam] → Lật ảnh (Flip) → [MediaPipe Hands] → Tách 2 tay
[Tay PHẢI]: Model AI → Bộ lọc Voting → Hướng đi (dir: 0-6)
[Tay TRÁI]: Trích  xuất ngón → Tỷ lệ Pinch → Lọc EMA → Tốc độ (spd: 0-100%)
*Lưu ý: Code chỉ xuất ra 2 giá trị `dir` và `spd`. Phần gửi dữ liệu (MQTT) được tách sang module khác.*

---

## 2. Các Thuật Toán Cốt Lõi

### 2.1. Thuật toán tính tốc độ (Tay trái)
Để tốc độ không bị thay đổi khi người dùng đứng xa/gần camera, hệ thống không dùng khoảng cách tuyệt đối mà dùng **Tỷ lệ chuẩn hóa (Pinch Ratio)**:
> **Ratio = Khoảng cách (Ngón cái - Ngón trỏ) / Chiều dài lòng bàn tay**

   Bù trừ méo ảnh (Aspect Ratio): Tọa độ X được nhân với tỷ lệ `w/h` để đảm bảo khoảng cách vật lý đo được là chính xác.
   Ánh xạ (Piecewise-linear): Tỷ lệ này được chia làm 3 khúc để map ra dải PWM 0-100%: Vi chỉnh ở mức thấp (0-25%), chạy bình thường (25-70%), và tăng tốc tối đa (70-100%).

### 2.2. Thuật toán chống rung & Lọc nhiễu
  Lọc nhiễu EMA (Cho tốc độ):** Dùng công thức `S = 0.4*Giá_trị_mới + 0.6*Giá_trị_cũ`. Giúp làm mượt tín hiệu, triệt tiêu các dao động nhỏ do rung tay, bảo vệ động cơ DC.
  Chống rung Voting (Cho hướng đi): Lưu kết quả của 5 frame gần nhất. Chỉ khi có ít nhất 4/5 phiếu đồng ý một cử chỉ, xe mới đổi hướng. Loại bỏ hoàn toàn việc xe bị "đảo lái" do AI nhận diện nhầm 1-2 frame.
   **Xử lý mất tay:** Nếu mất dấu tay quá 3 frame, tốc độ tự động về 0% và hướng đi tự động về STOP.



## 3. Quy Trình Hiệu Chuẩn (Calibrate)

Mỗi người có kích thước tay khác nhau, nên cần calibrate để tìm ngưỡng tốc độ chuẩn:
1. Mở `vision/control.py`, đổi `CALIBRATE_MODE = True`.
2. Chạy `python vision/control.py`. Hệ thống sẽ ép xe không chạy và in `pinch_ratio` ra màn hình.
3. **Chụm sát 2 ngón** → ghi lại số nhỏ nhất (VD: `0.05`).
4. **Mở rộng 2 ngón** → ghi lại số lớn nhất (VD: `1.60`).
5. Cập nhật lại thông số (cộng/trừ biên an toàn 0.02): `PINCH_MIN = 0.07`, `PINCH_MAX = 1.55`.
6. Đổi `CALIBRATE_MODE = False` và chạy lại.



## 4. Hướng Dẫn Khởi Chạy

Chạy từ **thư mục gốc của dự án**:
```powershell
# 1. Kích hoạt môi trường ảo (Python 3.11)
.venv\Scripts\Activate.ps1

# 2. Chạy file
python vision/control.py
