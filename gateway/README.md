# Module Local Gateway

Thư mục này chứa các thành phần chạy trên máy tính làm cầu nối giữa mô hình nhận diện cử chỉ, xe ESP32-S3 và nền tảng CoreIOT.

## Thành Phần

* `Script_Gateway_Bridge.py`: Duy trì hai kết nối MQTT song song tới Mosquitto cục bộ tại `127.0.0.1:1883` và CoreIOT tại `app.coreiot.io:1883`, tự động kết nối lại ở luồng nền và cung cấp hàm `send_data_to_car_and_server`.
* `local_dashboard.py`: Ứng dụng FastAPI hiển thị luồng webcam MediaPipe, trạng thái điều khiển AUTO hoặc MANUAL, trạng thái MQTT và bảng nhật ký sự kiện tại `http://localhost:8000`.
* `dashboard_state.py`: Lưu trữ trạng thái vận hành và hàng đợi sự kiện dùng chung giữa các module Python.

## Khởi Chạy

```powershell
python -m uvicorn gateway.local_dashboard:app --host 0.0.0.0 --port 8000
```
