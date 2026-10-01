# Module Vision (Xử lý thị giác máy tính)

Module này đảm nhận việc thu thập hình ảnh từ webcam, nhận diện cử chỉ tay  bằng Google MediaPipe và gửi dữ liệu điều khiển qua giao thức không dây (MQTT).

---

## Nhiệm vụ chính của Module
1. **Thu thập dữ liệu**:
   - Trích xuất 21 điểm mốc (landmarks) bàn tay điều hướng bằng MediaPipe.
   - Chuẩn hóa tọa độ đưa về khoảng $[-1, 1]$ để triệt tiêu ảnh hưởng của khoảng cách đứng xa/gần.
   - Lưu trữ tập dữ liệu dạng CSV vào thư mục `data/`.

2. **Huấn luyện mô hình**:
   - Phân loại 7 trạng thái điều hướng (`0`: STOP, `1`: FORWARD, `2`: BACKWARD, `3`: FORWARD_LEFT, `4`: FORWARD_RIGHT, `5`: BACKWARD_LEFT, `6`: BACKWARD_RIGHT).
   - Xuất mô hình sau khi train vào thư mục `models/`.

3. **Điều khiển thời gian thực**:
   - Nhận diện hướng đi từ tay điều hướng.
   - Tính toán khoảng cách chụm 2 ngón tay (ngón cái & ngón trỏ) từ tay điều tốc để quy đổi ra dải tốc độ $0\% - 100\%$.
   - Đóng gói dữ liệu dạng JSON (`{"dir": 1, "spd": 80}`) và gửi qua MQTT Broker.

---

## 📂 Cấu trúc thư mục & Tài liệu liên quan
- **Tài liệu hướng dẫn**: [📖 Hướng dẫn thu thập Dataset chi tiết (docs/vision/GUIDE_DATASET.md)](../docs/vision/GUIDE_DATASET.md)
- `data/raw/`: Dữ liệu tọa độ thô thu thập từ webcam (`data_hung.csv`, `data_huy.csv`, `data_duong.csv`).
- `data/processed/`: Dữ liệu tọa độ đã qua chuẩn hóa (`gestures_dataset.csv`).
- `models/`: Chứa file trọng số mô hình đã huấn luyện.
- `utils/`: Các hàm tiền xử lý chuẩn hóa tọa độ và tính khoảng cách ngón tay.

