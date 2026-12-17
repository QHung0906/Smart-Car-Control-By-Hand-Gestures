# Hướng Dẫn Vận Hành Mô Phỏng Xe 2D (Pygame Simulator)

Tài liệu này hướng dẫn chi tiết cách vận hành màn hình mô phỏng xe 2D bằng Pygame nhằm kiểm thử luồng dữ liệu điều khiển từ module Vision trước khi chạy trên phần cứng thực tế.

---

## 1. Kiến Trúc Luồng Dữ Liệu

Module sử dụng giao thức UDP Socket để truyền dữ liệu độ trễ thấp giữa 2 tiến trình độc lập trên cùng một máy tính:

```text
[Vision Control] ──(Gửi JSON qua UDP Port 5005)──> [Pygame Simulator]
     │                                                    │
     └── Đọc Webcam, tính (dir, spd)                      └── Vẽ xe 2D di chuyển
```

* Địa chỉ IP: `127.0.0.1` (Localhost)
* Cổng: `5005`
* Định dạng dữ liệu: Chuỗi JSON, ví dụ `{"dir": 1, "spd": 50}`

> Lưu ý: Nếu chỉ phát hiện tay phải điều hướng, tốc độ mặc định được đặt là 50% để xe di chuyển. Tay trái khi xuất hiện sẽ điều chỉnh tốc độ trong dải 0–100%.

---

## 2. Cơ Chế Hoạt Động

* Bên gửi (`vision/control.py`): Dữ liệu hướng và tốc độ sau khi qua bộ lọc EMA và `GestureDebouncer` được đóng gói thành JSON và gửi qua UDP port `5005`.
* Bên nhận (`vision/simulator.py`): Dùng `threading.Thread` lắng nghe cổng `5005` để không làm nghẽn vòng lặp vẽ Pygame chính.
* Ánh xạ chuyển động: Tốc độ `spd` từ 0–100% quy đổi ra tối đa `5 pixel/frame`; nhãn `dir` từ `1` đến `6` tương ứng 6 vector hướng di chuyển và `0` là `STOP`.

---

## 3. Hướng Dẫn Khởi Chạy

Mở 2 cửa sổ Terminal tại thư mục gốc và kích hoạt môi trường ảo Python:

### Cửa sổ 1: Khởi chạy mô phỏng 2D
```powershell
.venv\Scripts\Activate.ps1
python vision/simulator.py
```

### Cửa sổ 2: Khởi chạy nhận diện cử chỉ
```powershell
.venv\Scripts\Activate.ps1
python vision/control.py
```

Cửa sổ webcam mở lên; khi thực hiện cử chỉ tay, xe 2D ở cửa sổ mô phỏng sẽ di chuyển tương ứng.
