import paho.mqtt.client as mqtt
import json
import time

# --- CẤU HÌNH MQTT LOCAL (Cho ESP32) ---
LOCAL_BROKER = "127.0.0.1" # Đổi thành IP LAN nếu chạy khác máy
LOCAL_PORT = 1883
TOPIC_CMD = "smartcar/command"

# --- CẤU HÌNH COREIOT SERVER (ThingsBoard) ---
COREIOT_HOST = "demo.thingsboard.io" # Đổi thành domain server CoreIOT của trường/lab
COREIOT_PORT = 1883
ACCESS_TOKEN = "TRl8EaBL88SaI32xULnX" # Lấy ở bước 3
TOPIC_TELEMETRY = "v1/devices/me/telemetry"

# Khởi tạo 2 Client
# Thay vì:
# client_local = mqtt.Client("Vision_Node")
# client_coreiot = mqtt.Client("Gateway_Node")

# SỬA THÀNH:
from paho.mqtt.enums import CallbackAPIVersion

client_local = mqtt.Client(CallbackAPIVersion.VERSION2, client_id="Vision_Node")
client_coreiot = mqtt.Client(CallbackAPIVersion.VERSION2, client_id="Gateway_Node")
client_coreiot.username_pw_set(ACCESS_TOKEN)

try:
    client_local.connect(LOCAL_BROKER, LOCAL_PORT, 60)
    client_coreiot.connect(COREIOT_HOST, COREIOT_PORT, 60)
except Exception:
    pass

def send_data_to_car_and_server(gesture_label, speed_val):
    # 1. Gửi lệnh JSON cho ESP32 điều khiển motor ngay lập tức
    cmd_payload = json.dumps({"dir": gesture_label, "spd": speed_val})
    try:
        client_local.publish(TOPIC_CMD, cmd_payload)
    except Exception:
        pass
    
    # 2. Đóng gói JSON gửi lên CoreIOT làm Dashboard
    telemetry_data = {
        "current_gesture": gesture_label,
        "target_speed": speed_val,
        "system_status": "Active" if gesture_label != "Stop" else "Idle"
    }
    try:
        client_coreiot.publish(TOPIC_TELEMETRY, json.dumps(telemetry_data))
        print(f"Đã gửi: {telemetry_data}")
    except Exception:
        pass

