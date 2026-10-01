# Hướng Dẫn Thu Thập Dataset Cử Chỉ Tay

Tài liệu này hướng dẫn chi tiết quy trình thu thập dữ liệu tọa độ bàn tay nhằm xây dựng bộ dataset chuẩn.

---

## Quy ước điều khiển
- **Tay phải**: Dùng để **điều hướng** (7 nhãn: `0` đến `6`).
- **Tay trái**: Dùng để **chỉnh tốc độ**.

---

## Bảng Minh Họa Các Cử Chỉ

| Nhãn | Tên cử chỉ | Mô tả động tác tay | Hình ảnh minh họa |
| :---: | :--- | :--- | :---: |
| **0** | **STOP** | Nắm chặt bàn tay lại | <img src="gesture_samples/gesture_0_STOP_1.png" width="280" alt="STOP 1" /> |
| **0** | **STOP** | Ngón cái và ngón út giơ ra | <img src="gesture_samples/gesture_0_STOP_2.png" width="280" alt="STOP 2" /> |
| **0** | **STOP** | Bàn tay mở tự nhiên | <img src="gesture_samples/gesture_0_STOP_3.png" width="280" alt="STOP 3" /> |
| **1** | **FORWARD** | Ngón trỏ hướng lên | <img src="gesture_samples/gesture_1_FORWARD.png" width="280" alt="FORWARD" /> |
| **2** | **BACKWARD** | Ngón trỏ hướng xuống | <img src="gesture_samples/gesture_2_BACKWARD.png" width="280" alt="BACKWARD" /> |
| **3** | **FORWARD_LEFT** | Ngón cái + ngón trỏ hướng lên | <img src="gesture_samples/gesture_3_FORWARD_LEFT.png" width="280" alt="FORWARD_LEFT" /> |
| **4** | **FORWARD_RIGHT** | Ngón trỏ + ngón út hướng lên | <img src="gesture_samples/gesture_4_FORWARD_RIGHT.png" width="280" alt="FORWARD_RIGHT" /> |
| **5** | **BACKWARD_LEFT** | Ngón cái + ngón trỏ hướng xuống | <img src="gesture_samples/gesture_5_BACKWARD_LEFT.png" width="280" alt="BACKWARD_LEFT" /> |
| **6** | **BACKWARD_RIGHT** | Ngón trỏ + ngón út hướng xuống | <img src="gesture_samples/gesture_6_BACKWARD_RIGHT.png" width="280" alt="BACKWARD_RIGHT" /> |

> **Lưu ý về nhãn STOP (`0`)**:
> - Khi thu thập nhãn `0`, hãy **chia đều thời gian** để lấy cả 3 biến thể trên (ví dụ mỗi kiểu ~150-200 mẫu).
> - Ngoài 3 biến thể trên, trong mã nguồn thực tế khi **không phát hiện thấy bàn tay** trong khung hình, hệ thống sẽ tự động gán nhãn `0` (Dừng xe an toàn).

---

## Các bước thực hiện thu thập dataset

### Bước 1: Mở Terminal tại thư mục dự án và chạy script

```powershell
python vision/collect_data.py
```

### Bước 2: Thao tác lấy mẫu
1. Đưa **tay phải** vào giữa khung camera để MediaPipe nhận diện đủ 21 khớp xương.
2. Tạo cử chỉ tương ứng với nhãn cần lấy mẫu.
3. **Nhấn và giữ (đè)** phím số tương ứng (`0` đến `6`) trên bàn phím.
4. Trong lúc giữ phím:
   - **Xê dịch tay nhẹ**: Đưa tay lại gần / ra xa camera một chút.
   - **Nghiêng nhẹ góc cổ tay**: Nghiêng trái/phải tầm $10^\circ - 15^\circ$ để bộ dữ liệu phong phú.
5. **Số lượng mẫu yêu cầu**: Mỗi người thu thập **tối thiểu 400 - 500 dòng/nhãn**.
6. Nhấn phím `Q` khi đã thu thập đủ tất cả các nhãn.

---

### Bước 3: Đổi tên file dữ liệu
Sau khi chạy xong, dữ liệu được ghi vào file `vision/data/raw/data_collected.csv`. 

Đổi tên file này tương ứng với tên của mình:
Ví dụ: Hưng -> `data_hung.csv`
Lưu file vào thư mục `vision/data/raw/`

---

### Bước 4: Gộp dữ liệu
Sau khi nhận đủ các file `data_*.csv`, chạy lệnh:

```powershell
python vision/merge_data.py
```
Chương trình sẽ tự động gộp, loại bỏ dòng trống (NaN), kiểm tra phân bố và xuất ra `vision/data/processed/gestures_dataset.csv` bàn giao cho người huấn luyện mô hình.


