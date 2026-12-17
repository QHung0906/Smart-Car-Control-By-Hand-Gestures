# Module Vision

Module đảm nhận thu thập dữ liệu bàn tay bằng MediaPipe, huấn luyện bộ phân loại cử chỉ, điều khiển xe theo thời gian thực và chạy mô phỏng 2D bằng Pygame.

## Nhiệm Vụ Chính

1. Thu thập dữ liệu: Trích xuất 21 điểm mốc bàn tay phải, chuẩn hóa tọa độ theo cổ tay và lưu thành 63 đặc trưng kèm nhãn vào `data/raw/`.
2. Huấn luyện mô hình: Chạy `python vision/train.py` để so sánh các bộ phân loại và xuất mô hình Hist Gradient Boosting vào `models/gesture_classifier.pkl` cùng biểu đồ `models/confusion_matrix.png`.
3. Điều khiển và mô phỏng: `vision/control.py` nhận diện hướng từ tay phải, tính tốc độ 0–100% theo độ mở ngón cái và ngón trỏ tay trái, gửi lệnh qua Gateway Bridge xuống MQTT và phát gói UDP tới `vision/simulator.py`.

## Tài Liệu và Thành Phần

* `docs/vision/GUIDE_DATASET.md`: Hướng dẫn thu thập và gộp dữ liệu.
* `docs/vision/GUIDE_TRAINING.md`: Hướng dẫn huấn luyện và đánh giá mô hình.
* `docs/vision/GUIDE_CONTROL.md`: Hướng dẫn vận hành điều khiển cử chỉ.
* `docs/vision/GUIDE_SIMULATOR.md`: Hướng dẫn chạy mô phỏng 2D Pygame.
* `data/raw/`, `data/processed/`: Tập dữ liệu thô và dữ liệu đã chuẩn hóa.
* `models/`: Trọng số mô hình, metadata và ma trận nhầm lẫn.
* `utils/`: Hàm chuẩn hóa tọa độ và lớp `GestureClassifier`.
