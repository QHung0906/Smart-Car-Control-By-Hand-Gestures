import paho.mqtt.client as mqtt
import json
import time

# --- CẤU HÌNH MQTT LOCAL (Cho ESP32) ---
LOCAL_BROKER = "127.0.0.1"
LOCAL_PORT = 1883
TOPIC_CMD = "smartcar/command"

# --- CẤU HÌNH COREIOT SERVER (ThingsBoard) ---
COREIOT_HOST = "demo.thingsboard.io"
COREIOT_PORT = 1883
ACCESS_TOKEN = "TRl8EaBL88SaI32xULnX"
TOPIC_TELEMETRY = "v1/devices/me/telemetry"

from paho.mqtt.enums import CallbackAPIVersion

client_local = mqtt.Client(CallbackAPIVersion.VERSION2, client_id="Vision_Node")
client_coreiot = mqtt.Client(CallbackAPIVersion.VERSION2, client_id="Gateway_Node")
client_coreiot.username_pw_set(ACCESS_TOKEN)

is_local_connected = False

def on_local_connect(client, userdata, flags, rc, properties=None):
    global is_local_connected
    if rc == 0:
        is_local_connected = True
        print("\n>>> [MQTT BRIDGE] Ket noi thanh cong vao Mosquitto Broker Local (127.0.0.1:1883)!")
    else:
        is_local_connected = False
        print(f"\n[!] Ket noi Mosquitto that bai voi ma rc={rc}")

def on_local_disconnect(client, userdata, disconnect_flags_or_rc, reason_code=None, properties=None):
    global is_local_connected
    is_local_connected = False

client_local.on_connect = on_local_connect
client_local.on_disconnect = on_local_disconnect

def init_connections():
    global is_local_connected
    try:
        client_local.connect(LOCAL_BROKER, LOCAL_PORT, 60)
        client_local.loop_start()
    except Exception as e:
        print(f"[!] Chua the ket noi Mosquitto Broker: {e}")

    try:
        client_coreiot.connect(COREIOT_HOST, COREIOT_PORT, 60)
        client_coreiot.loop_start()
    except Exception:
        pass

init_connections()

def send_data_to_car_and_server(gesture_label, speed_val):
    global is_local_connected
    if not is_local_connected:
        try:
            client_local.reconnect()
        except Exception:
            pass

    # 1. Gui lenh truc tiep cho ESP32 qua Mosquitto
    cmd_payload = f"{gesture_label}:{speed_val}"
    try:
        client_local.publish(TOPIC_CMD, cmd_payload)
        print(f">>> [LENH XE] Da ban lenh: '{cmd_payload}' -> Topic: '{TOPIC_CMD}'")
    except Exception as e:
        print(f"[!] Loi gui lenh toi xe: {e}")

    # 2. Dong goi JSON gui len CoreIOT lam Dashboard
    telemetry_data = {
        "current_gesture": gesture_label,
        "target_speed": speed_val,
        "system_status": "Active" if gesture_label.upper() != "STOP" else "Idle"
    }
    try:
        client_coreiot.publish(TOPIC_TELEMETRY, json.dumps(telemetry_data))
    except Exception:
        pass
