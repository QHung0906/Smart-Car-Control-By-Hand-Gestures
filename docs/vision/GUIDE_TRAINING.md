# Hướng Dẫn Huấn Luyện, So Sánh Mô Hình & Đánh Giá Confusion Matrix

Tài liệu này hướng dẫn chi tiết quy trình huấn luyện, so sánh lựa chọn thuật toán Machine Learning tối ưu và phân tích biểu đồ Confusion Matrix cho module nhận diện cử chỉ tay.

---

## 1. Quy Trình Tổng Quan

```
+---------------------+     +-----------------------+     +------------------------+
| 1. Collect Dataset  | --> | 2. Merge & Clean Data | --> | 3. Train & Evaluate    |
| (collect_data.py)   |     | (merge_data.py)       |     | (train.py)             |
+---------------------+     +-----------------------+     +------------------------+
                                                                     |
                                                                     v
+---------------------+     +-----------------------+     +------------------------+
| Real-time Inference | <-- | Export Best Model     | <-- | Confusion Matrix       |
| (classifier.py)     |     | (gesture_classifier)  |     | & Imbalance Diagnosis  |
+---------------------+     +-----------------------+     +------------------------+
```

---

## 2. Các Bước Thực Hiện

### Bước 1: Gộp Dữ Liệu Từ Các Thành Viên
Sau khi tất cả thành viên trong nhóm thu thập xong các file `data_name.csv` lưu trong `vision/data/raw/`, tiến hành gộp dữ liệu bằng lệnh:

```powershell
python vision/merge_data.py
```
*(Kết quả gộp và chuẩn hóa sẽ xuất ra `vision/data/processed/gestures_dataset.csv`)*

---

### Bước 2: Chạy Training & So Sánh Mô Hình

Thực hiện lệnh training tự động:

```powershell
python vision/train.py
```

Hệ thống sẽ tự động thực hiện:
1. Nạp tập dữ liệu và phân tích mức độ cân bằng nhãn (**Imbalance Ratio**).
2. Chia tập dữ liệu thành Train (80%) và Test (20%) có bảo toàn tỷ lệ nhãn (**Stratified Split**).
3. Huấn luyện và đánh giá **5 mô hình ML**:
   - **Random Forest (RF)**
   - **Support Vector Machine (SVM RBF)**
   - **Multi-Layer Perceptron (MLP Neural Network)**
   - **K-Nearest Neighbors (KNN)**
   - **Hist Gradient Boosting (GBM)**
4. Đo lường chỉ số chi tiết: `Train Accuracy`, `Test Accuracy`, `Precision`, `Recall`, `Macro F1-Score`, `5-Fold Cross Validation Mean ± Std`, và **Inference Latency (độ trễ dự đoán)**.
5. Tự động chọn mô hình có **F1-Score cao nhất và độ trễ phù hợp nhất** để xuất trọng số ra file `vision/models/gesture_classifier.pkl`.
6. Xuất biểu đồ **Confusion Matrix** trực quan dạng ảnh PNG tại `vision/models/confusion_matrix.png`.

---

## 3. Bảng Kết Quả Thực Nghiệm & Tiêu Chí Chọn Mô Hình

Mỗi lần chạy `python vision/train.py`, hệ thống sẽ xuất kết quả đo đạc thực tế của 5 mô hình ra file [vision/models/model_comparison.json](file:///d:/Downloads/IOT%20Project/Smart-Car-Control-By-Hand-Gestures/vision/models/model_comparison.json). Dưới đây là bảng số liệu thực nghiệm đo đạc được:

### 📊 Bảng So Sánh Các Mô Hình (Trích xuất từ `model_comparison.json`)

| Mô hình (Algorithm) | Train Acc | Test Acc | Macro F1-Score | 5-Fold CV Mean ± Std | Inference Latency (ms) | Đánh giá phù hợp |
| :--- | :---: | :---: | :---: | :---: | :---: | :--- |
| **Random Forest** | 100.00% | 99.53% | 99.50% | 96.64% ± 1.6% | 0.05 ms | **Rất tốt**: F1 cao, dự đoán nhanh, train nhanh (0.9s). |
| **Support Vector Machine (RBF)** | 96.88% | 96.21% | 95.94% | 96.11% ± 1.3% | 0.13 ms | **Khá**: Ổn định nhưng F1 thấp hơn nhóm cây quyết định. |
| **Hist Gradient Boosting** ⭐ *(Được chọn)* | **100.00%** | **99.79%** | **99.78%** | **97.38% ± 1.7%** | **0.03 ms** | **Tối ưu nhất**: F1 cao nhất, độ trễ rất thấp (train 2.5s). |
| **MLP (Neural Network)** | 97.83% | 96.99% | 96.77% | 71.13% ± 28.4% | 0.001 ms | **Kém ổn định**: Latency thấp nhất nhưng CV dao động rất lớn. |
| **K-Nearest Neighbors (KNN)** | 100.00% | 99.74% | 99.72% | 97.75% ± 1.6% | 0.02 ms | **Rất tốt**: F1 sát mức cao nhất, nhưng chậm dần khi dữ liệu lớn. |

### 🎯 Quy Trình & Tiêu Chí Tự Động Chọn Mô Hình Trong `train.py`:
1. **Tiêu chí 1 - Chỉ số F1-Score (Macro)**: Ưu tiên chọn mô hình có `f1_score` trên tập Test cao nhất (đảm bảo nhận diện đúng cân bằng giữa 7 nhãn cử chỉ).
2. **Tiêu chí 2 - Độ ổn định (5-Fold CV Score)**: Độ lệch chuẩn `cv_std` càng nhỏ càng chứng minh mô hình không bị quá phụ thuộc vào dữ liệu ngẫu nhiên.
3. **Tiêu chí 3 - Tốc độ thời gian thực (Inference Latency)**: Yêu cầu độ trễ `< 5ms` mỗi khung hình để khi kết hợp với webcam MediaPipe ($30$ FPS) không bị giật lag khung hình.

-> **Kết luận**: **Hist Gradient Boosting** đạt Macro F1 cao nhất (99.78%) với độ trễ chỉ 0.03 ms trên không gian đặc trưng 63 tọa độ chuẩn hóa, nên được chọn làm mô hình mặc định. **KNN** và **Random Forest** bám sát phía sau.

---

## 4. Hướng Dẫn Đọc Confusion Matrix & Khắc Phục Lỗi Dataset

Biểu đồ Confusion Matrix được lưu tại: `vision/models/confusion_matrix.png`.

### Cách đọc biểu đồ:
- **Hàng ngang (True Label)**: Cử chỉ thực tế thực hiện.
- **Cột dọc (Predicted Label)**: Cử chỉ mô hình dự đoán.
- **Đường chéo chính (từ trên-trái xuống dưới-phải)**: Tỷ lệ nhận diện đúng. Giá trị càng tiệm cận 100% càng tốt.
- **Các ô nằm ngoài đường chéo chính**: Tỷ lệ mô hình bị nhận diện nhầm.

### Nguyên nhân & Gợi ý khắc phục khi nhận diện nhầm nhiều:

#### 1. Nhầm lẫn giữa cử chỉ đi thẳng (`FORWARD`) và rẽ (`FORWARD_LEFT` / `FORWARD_RIGHT`):
- **Nguyên nhân**: Góc nghiêng cổ tay khi rẽ quá nhỏ ($< 5^\circ$), landmarks ngón tay gần như trùng với cử chỉ đi thẳng.
- **Khắc phục**: Khi thu thập dữ liệu rẽ, nghiêng nhẹ góc cổ tay và xòe ngón cái/út rõ ràng hơn ($15^\circ - 30^\circ$).

#### 2. Cử chỉ Dừng (`STOP`) bị nhầm với cử chỉ hướng đi:
- **Nguyên nhân**: Nhãn `STOP` (`0`) có 3 biến thể động tác (nắm tay, ngón cái+út, mở tay) nhưng lúc thu thập chỉ lấy 1 kiểu làm mô hình bị thiếu thông tin.
- **Khắc phục**: Thu thập đều thời gian cho cả 3 biến thể nhãn `STOP` (mỗi kiểu ~150 mẫu).

#### 3. Dataset bị mất cân bằng (Imbalance Ratio > 1.5):
- **Nguyên nhân**: Một số thành viên bấm giữ phím thu thập quá lâu ở nhãn này nhưng lại lấy quá ít ở nhãn khác.
- **Khắc phục**: 
  - Kiểm tra kết quả hiển thị từ `merge_data.py`.
  - Thành viên nào thiếu nhãn nào thì mở `collect_data.py` bổ sung thêm mẫu cho nhãn đó để cân bằng.

---

## 5. Sử Dụng Mô Hình Trong Code Real-time (Webcam)

```python
from vision.utils.classifier import GestureClassifier

# Nạp mô hình đã train
classifier = GestureClassifier()

# Trong vòng lặp đọc webcam từ MediaPipe:
# landmarks: 21 điểm mốc từ MediaPipe
label_id, label_name, confidence = classifier.predict(landmarks)

print(f"Cử chỉ nhận diện: {label_name} (Confidence: {confidence*100:.1f}%)")
```
