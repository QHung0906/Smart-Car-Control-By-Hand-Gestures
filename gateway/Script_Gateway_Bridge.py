import json
import logging
import os
import threading
import time
import paho.mqtt.client as mqtt
from paho.mqtt.enums import CallbackAPIVersion

IS_DEBUG = os.getenv("SMARTCAR_DEBUG", "0") == "1"
logger = logging.getLogger("smartcar.mqtt")
if not logger.handlers:
    _handler = logging.StreamHandler()
    _handler.setFormatter(logging.Formatter("%(asctime)s [%(levelname)s] [%(name)s] %(message)s", datefmt="%H:%M:%S"))
    logger.addHandler(_handler)
    logger.propagate = False
logger.setLevel(logging.DEBUG if IS_DEBUG else logging.INFO)

# --- CẤU HÌNH MQTT LOCAL (Cho ESP32) ---
LOCAL_BROKER = "127.0.0.1"
LOCAL_PORT = 1883
TOPIC_CMD = "smartcar/command"

# --- CẤU HÌNH COREIOT SERVER (ThingsBoard) ---
COREIOT_HOST = "app.coreiot.io"
COREIOT_PORT = 1883
ACCESS_TOKEN = "TRl8EaBL88SaI32xULnX"
TOPIC_TELEMETRY = "v1/devices/me/telemetry"

client_local = mqtt.Client(CallbackAPIVersion.VERSION2, client_id="Vision_Node")
client_coreiot = mqtt.Client(CallbackAPIVersion.VERSION2, client_id="Gateway_Node")
client_coreiot.username_pw_set(ACCESS_TOKEN)

is_local_connected = False
is_coreiot_connected = False
_local_loop_started = False
_coreiot_loop_started = False
_last_warn_time = 0.0
RECONNECT_INTERVAL_SEC = 5.0
OFFLINE_LOG_INTERVAL_SEC = 10.0


def on_local_connect(client, userdata, flags, rc, properties=None):
    global is_local_connected
    if rc == 0:
        is_local_connected = True
        logger.info("Ket noi thanh cong Mosquitto Broker (%s:%d)", LOCAL_BROKER, LOCAL_PORT)
    else:
        is_local_connected = False
        logger.warning("Ket noi Mosquitto that bai (rc=%s)", rc)


def on_local_disconnect(client, userdata, disconnect_flags_or_rc, reason_code=None, properties=None):
    global is_local_connected
    if is_local_connected:
        logger.warning("Mat ket noi Mosquitto Broker, se thu lai ngam moi %ds", int(RECONNECT_INTERVAL_SEC))
    is_local_connected = False


def on_coreiot_connect(client, userdata, flags, rc, properties=None):
    global is_coreiot_connected
    is_coreiot_connected = (rc == 0)
    if is_coreiot_connected:
        logger.info("Ket noi thanh cong CoreIOT (%s:%d)", COREIOT_HOST, COREIOT_PORT)


def on_coreiot_disconnect(client, userdata, disconnect_flags_or_rc, reason_code=None, properties=None):
    global is_coreiot_connected
    is_coreiot_connected = False


client_local.on_connect = on_local_connect
client_local.on_disconnect = on_local_disconnect
client_coreiot.on_connect = on_coreiot_connect
client_coreiot.on_disconnect = on_coreiot_disconnect


def _mqtt_reconnect_worker():
    """Keep MQTT connections alive in the background without blocking camera frames."""
    global _local_loop_started, _coreiot_loop_started
    warned_local_once = False
    while True:
        if not is_local_connected:
            try:
                client_local.connect(LOCAL_BROKER, LOCAL_PORT, 60)
                if not _local_loop_started:
                    client_local.loop_start()
                    _local_loop_started = True
                warned_local_once = False
            except Exception as e:
                if not warned_local_once:
                    logger.warning("Mosquitto chua san sang (thu lai ngam moi %ds): %s", int(RECONNECT_INTERVAL_SEC), e)
                    warned_local_once = True

        if not is_coreiot_connected:
            try:
                client_coreiot.connect(COREIOT_HOST, COREIOT_PORT, 60)
                if not _coreiot_loop_started:
                    client_coreiot.loop_start()
                    _coreiot_loop_started = True
            except Exception:
                pass

        time.sleep(RECONNECT_INTERVAL_SEC)


def init_connections():
    worker = threading.Thread(target=_mqtt_reconnect_worker, daemon=True)
    worker.start()


init_connections()


def send_data_to_car_and_server(gesture_label, speed_val):
    global _last_warn_time
    cmd_payload = f"{gesture_label}:{speed_val}"
    local_ok = False

    if is_local_connected:
        try:
            res = client_local.publish(TOPIC_CMD, cmd_payload)
            if res.rc == mqtt.MQTT_ERR_SUCCESS:
                logger.info("CMD '%s' -> %s", cmd_payload, TOPIC_CMD)
                local_ok = True
        except Exception:
            logger.exception("Loi gui lenh toi xe '%s'", cmd_payload)
    else:
        now = time.time()
        if now - _last_warn_time >= OFFLINE_LOG_INTERVAL_SEC:
            logger.warning("MQTT offline - bo qua lenh '%s' (camera van hoat dong)", cmd_payload)
            _last_warn_time = now

    if is_coreiot_connected:
        telemetry_data = {
            "current_gesture": gesture_label,
            "target_speed": speed_val,
            "system_status": "Active" if gesture_label.upper() != "STOP" else "Idle"
        }
        try:
            client_coreiot.publish(TOPIC_TELEMETRY, json.dumps(telemetry_data))
        except Exception:
            logger.debug("CoreIOT publish failed", exc_info=True)

    return local_ok
