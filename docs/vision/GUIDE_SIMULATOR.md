# Hướng Dẫn Vận Hành Mô Phỏng Xe 2D (Pygame Simulator)

Tài liệu này hướng dẫn chi tiết cách vận hành màn hình mô phỏng xe 2D bằng Pygame. Đây là công cụ trực quan hóa dữ liệu (Visualization Tool) được thiết kế riêng để bạn B (phụ trách Gateway) có thể kiểm thử luồng dữ liệu điều khiển (Data Stream) từ module Vision trước khi tích hợp lên Dashboard thực tế.

---

## 1. Kiến Trúc Luồng Dữ Liệu

Module sử dụng giao thức **UDP Socket** (giao thức truyền tin độ trễ cực thấp, phù hợp cho Real-time) để truyền dữ liệu giữa 2 tiến trình độc lập trên cùng một máy tính.
[Vision Control] ──(Gửi JSON qua UDP Port 5005)──> [Pygame Simulator]
│ │
└── Đọc Webcam, tính (dir, spd) └── Vẽ xe 2D di chuyển

- **Địa chỉ IP**: `127.0.0.1` (Localhost)
- **Cổng (Port)**: `5005`
- **Định dạng dữ liệu (Payload)**: Chuỗi JSON, ví dụ: `{"dir": 1, "spd": 50}`

> **Lưu ý về Logic Tốc Độ:** 
> Nếu chỉ phát hiện tay phải (điều hướng), tốc độ mặc định sẽ tự động được set là **50%** để xe luôn di chuyển. Tay trái (nếu xuất hiện) sẽ can thiệp để điều chỉnh tốc độ từ 0-100%. 

---

## 2. Các Thuật Toán & Cơ Chế Cốt Lõi

### 2.1. Truyền nhận dữ liệu bất đồng bộ (Multithreading)
- **Bên gửi (`control.py`)**: Sử dụng thư viện `socket` có sẵn của Python. Tọa độ và tốc độ sau khi được làm mượt qua bộ lọc EMA và Debouncer sẽ được đóng gói thành JSON và bắn liên tục qua cổng `5005` ở mỗi frame hình (tần số ~30Hz).
- **Bên nhận (`simulator.py`)**: Sử dụng `threading.Thread` để chạy một luồng (thread) ngầm liên tục lắng nghe cổng `5005`. Việc này đảm bảo luồng vẽ giao diện Pygame chính không bị đơ (block) khi chờ dữ liệu mạng.

### 2.2. Ánh xạ chuyển động (Motion Mapping)
- Tốc độ `spd` (từ 0-100%) được map ra khoảng cách pixel di chuyển trên màn hình (tối đa 5 pixel/frame).
- Nhãn `dir` (từ 1 đến 6) tương ứng với 6 vector hướng di chuyển (Tiến, Lùi, Tiến-Trái, Tiến-Phải, Lùi-Trái, Lùi-Phải). Nhãn `0` (STOP) sẽ giữ nguyên vị trí xe.

---

## 3. Hướng Dẫn Khởi Chạy

Do hệ thống gồm 2 tiến trình chạy song song, bạn cần mở **2 cửa sổ Terminal (PowerShell)** khác nhau và đều phải kích hoạt môi trường ảo (venv).

### Cửa sổ 1: Khởi chạy Màn hình mô phỏng (Pygame)
```powershell
.venv\Scripts\Activate.ps1

# Chạy module mô phỏng
python vision/simulator.py

# Chạy module vision
python vision/control.py
(Cửa sổ webcam mở lên. Lúc này bạn giơ tay lên, chiếc xe bên cửa sổ 1 sẽ di chuyển theo cử chỉ của bạn).