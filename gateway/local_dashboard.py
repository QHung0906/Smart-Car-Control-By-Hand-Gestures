import logging
import os
import sys
import time
import cv2
from datetime import datetime
from threading import Lock

from fastapi import FastAPI
from fastapi.responses import HTMLResponse, StreamingResponse, JSONResponse


class _PollingAccessFilter(logging.Filter):
    """Hide high-frequency UI polling endpoints from uvicorn access logs."""

    def filter(self, record):
        msg = record.getMessage()
        return "/api/status" not in msg and "/api/events" not in msg


logging.getLogger("uvicorn.access").addFilter(_PollingAccessFilter())

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
if ROOT not in sys.path:
    sys.path.append(ROOT)

try:
    from dashboard_state import add_event, get_events, get_status, update_status
except ImportError:
    from gateway.dashboard_state import add_event, get_events, get_status, update_status

try:
    import mediapipe as mp
    from vision.control import (
        GestureClassifier,
        LABEL_NAMES,
        SpeedController,
        GestureDebouncer,
        split_hands,
        DEFAULT_SPD,
        PINCH_MIN,
        PINCH_MAX,
        PINCH_EMA_ALPHA,
        DIR_WINDOW,
        DIR_MIN_VOTES,
        DIR_MIN_CONF,
        HAND_RESET_FRAMES,
        send_data_to_car_and_server,
    )
    VISION_AVAILABLE = True
except Exception as e:
    logging.getLogger("smartcar.dashboard").warning("Vision module unavailable: %s", e)
    VISION_AVAILABLE = False

app = FastAPI(
    title="Smart Car Local Dashboard",
    version="1.0.0",
    description="Local gateway dashboard for webcam monitoring and IoT event log.",
)

camera = None
camera_lock = Lock()


def get_camera():
    global camera
    with camera_lock:
        if camera is None:
            camera = cv2.VideoCapture(0)
            camera.set(cv2.CAP_PROP_FRAME_WIDTH, 640)
            camera.set(cv2.CAP_PROP_FRAME_HEIGHT, 480)
            camera.set(cv2.CAP_PROP_BUFFERSIZE, 1)
        return camera


@app.on_event("startup")
def startup_event():
    add_event("INFO", "Local dashboard started")
    add_event("INFO", "Webcam stream ready")
    update_status(mode="AUTO", gesture="STOP", speed=0, mqtt="OK", camera="OK", system="ONLINE")

    try:
        import json
        import paho.mqtt.client as mqtt

        def on_message(client, userdata, msg):
            try:
                data = json.loads(msg.payload.decode("utf-8"))
                src = str(data.get("source", "")).lower()
                mode = str(data.get("mode", "")).upper()
                if mode == "MANUAL" or src in ("web", "manual", "coreiot"):
                    if get_status().get("mode") != "MANUAL":
                        update_status(mode="MANUAL")
                        add_event("WARNING", "Web/Manual override -> Mode: MANUAL")
            except Exception:
                pass

        mqtt_client = mqtt.Client()
        mqtt_client.on_message = on_message
        mqtt_client.connect("127.0.0.1", 1883, 60)
        mqtt_client.subscribe("smartcar/command")
        mqtt_client.subscribe("smartcar/telemetry")
        mqtt_client.loop_start()
    except Exception:
        pass


@app.on_event("shutdown")
def shutdown_event():
    add_event("INFO", "Local dashboard stopped")
    global camera
    if camera is not None:
        camera.release()
        camera = None


@app.get("/", response_class=HTMLResponse)
async def dashboard_page():
    return """
    <!doctype html>
    <html lang="vi">
    <head>
        <meta charset="utf-8" />
        <meta name="viewport" content="width=device-width, initial-scale=1" />
        <title>Smart Car Local Dashboard</title>
        <link href="https://fonts.googleapis.com/css2?family=Press+Start+2P&family=VT323&display=swap" rel="stylesheet">
        <style>
            :root {
                --bg: #181425;
                --panel: #262b44;
                --panel-2: #1e2236;
                --accent: #63c74d;
                --accent-2: #0095e9;
                --warning: #feae34;
                --danger: #e43b44;
                --text: #ffffff;
                --muted: #8b9bb4;
                --border-light: #5a6988;
                --border-dark: #0f111c;
            }
            * { box-sizing: border-box; image-rendering: pixelated; }
            body {
                margin: 0;
                font-family: 'VT323', monospace;
                background-color: var(--bg);
                background-image:
                    linear-gradient(rgba(255,255,255,0.03) 1px, transparent 1px),
                    linear-gradient(90deg, rgba(255,255,255,0.03) 1px, transparent 1px);
                background-size: 24px 24px;
                color: var(--text);
            }
            .topbar {
                display: flex;
                justify-content: space-between;
                align-items: center;
                padding: 16px 28px;
                border-bottom: 4px solid var(--border-dark);
                background: #2b304a;
                box-shadow: inset 0 -4px 0 #1b1e30;
            }
            .logo {
                font-family: 'Press Start 2P', monospace;
                font-size: 0.95rem;
                letter-spacing: 0.05em;
                text-transform: uppercase;
                color: #feae34;
                text-shadow: 3px 3px 0 #000;
            }
            .status {
                font-family: 'Press Start 2P', monospace;
                padding: 8px 14px;
                background: var(--accent);
                color: #0b1020;
                border: 3px solid #000;
                box-shadow: inset -3px -3px 0 #3e8948, inset 3px 3px 0 #a3f78b;
                font-size: 0.7rem;
            }
            .container {
                padding: 24px;
                max-width: 1400px;
                margin: 0 auto;
            }
            .grid {
                display: grid;
                grid-template-columns: 1.5fr 0.9fr;
                gap: 24px;
            }
            .panel {
                background: var(--panel);
                border: 4px solid #000;
                box-shadow: inset 4px 4px 0 var(--border-light), inset -4px -4px 0 var(--border-dark), 6px 6px 0 rgba(0,0,0,0.45);
                overflow: hidden;
            }
            .panel-header {
                font-family: 'Press Start 2P', monospace;
                font-size: 0.75rem;
                padding: 14px 18px;
                border-bottom: 4px solid #000;
                background: #323859;
                text-transform: uppercase;
                color: #c0cbdc;
                text-shadow: 2px 2px 0 #000;
            }
            .video-wrap {
                padding: 12px;
                background: #0d0f18;
            }
            img {
                display: block;
                width: 100%;
                height: 460px;
                object-fit: contain;
                border: 3px solid #000;
                background: #090d15;
            }
            .stats {
                display: grid;
                grid-template-columns: repeat(2, minmax(0, 1fr));
                gap: 16px;
                padding: 16px;
            }
            .stat-card {
                padding: 16px;
                background: var(--panel-2);
                border: 3px solid #000;
                box-shadow: inset 3px 3px 0 #3a4466, inset -3px -3px 0 #121420;
            }
            .label {
                font-family: 'Press Start 2P', monospace;
                color: var(--muted);
                font-size: 0.65rem;
                text-transform: uppercase;
            }
            .value {
                font-family: 'Press Start 2P', monospace;
                margin-top: 12px;
                font-size: 0.85rem;
                line-height: 1.4;
                word-break: break-word;
                color: #63c74d;
                text-shadow: 2px 2px 0 #000;
            }
            .mode-btn {
                margin-top: 10px;
                font-family: 'Press Start 2P', monospace;
                font-size: 0.6rem;
                padding: 6px 10px;
                background: #feae34;
                color: #000;
                border: 2px solid #000;
                cursor: pointer;
                box-shadow: inset -2px -2px 0 #c87d12, inset 2px 2px 0 #ffe08a;
            }
            .mode-btn:active { transform: translateY(2px); }
            .event-list {
                list-style: none;
                margin: 0;
                padding: 0;
                max-height: 360px;
                overflow: auto;
            }
            .event-item {
                display: flex;
                gap: 12px;
                padding: 10px 16px;
                border-bottom: 2px solid #141724;
                font-size: 1.25rem;
            }
            .event-item:last-child { border-bottom: none; }
            .chip {
                font-family: 'Press Start 2P', monospace;
                padding: 5px 8px;
                font-size: 0.55rem;
                border: 2px solid #000;
                align-self: center;
                text-transform: uppercase;
            }
            .info { background: #0095e9; color: #fff; }
            .warning { background: #feae34; color: #000; }
            .danger { background: #e43b44; color: #fff; }
            .event-content { flex: 1; }
            .event-time { color: var(--muted); font-size: 1rem; }
            .event-message { color: var(--text); font-size: 1.25rem; }
            @media (max-width: 980px) {
                .grid { grid-template-columns: 1fr; }
            }
        </style>
    </head>
    <body>
        <div class="topbar">
            <div class="logo">Smart Car Local Gateway</div>
            <div class="status">ONLINE</div>
        </div>

        <div class="container">
            <div class="grid">
                <div class="panel">
                    <div class="panel-header">Webcam Live</div>
                    <div class="video-wrap">
                        <img src="/video_feed" alt="Webcam stream" />
                    </div>
                </div>

                <div class="panel">
                    <div class="panel-header">System Summary</div>
                    <div class="stats">
                        <div class="stat-card">
                            <div class="label">Mode</div>
                            <div class="value" id="modeValue">AUTO</div>
                        </div>
                        <div class="stat-card">
                            <div class="label">Gesture</div>
                            <div class="value" id="gestureValue">STOP</div>
                        </div>
                        <div class="stat-card">
                            <div class="label">Speed</div>
                            <div class="value" id="speedValue">0</div>
                        </div>
                        <div class="stat-card">
                            <div class="label">MQTT</div>
                            <div class="value" id="mqttValue">OK</div>
                        </div>
                    </div>
                </div>
            </div>

            <div class="panel" style="margin-top: 24px;">
                <div class="panel-header">Event Log</div>
                <ul id="eventList" class="event-list"></ul>
            </div>
        </div>

        <script>
            async function updateStatus() {
                try {
                    const response = await fetch('/api/status');
                    const data = await response.json();
                    document.getElementById('modeValue').textContent = data.mode || 'AUTO';
                    document.getElementById('gestureValue').textContent = data.gesture || 'STOP';
                    document.getElementById('speedValue').textContent = data.speed ?? 0;
                    document.getElementById('mqttValue').textContent = data.mqtt || 'OK';
                } catch (error) {
                    console.error('Status update failed', error);
                }
            }

            async function loadEvents() {
                try {
                    const response = await fetch('/api/events');
                    const data = await response.json();
                    const list = document.getElementById('eventList');
                    list.innerHTML = '';

                    (data.events || []).slice().reverse().forEach(item => {
                        const li = document.createElement('li');
                        li.className = 'event-item';
                        const chip = document.createElement('div');
                        chip.className = 'chip ' + (item.level === 'WARNING' ? 'warning' : item.level === 'DANGER' ? 'danger' : 'info');
                        chip.textContent = item.level;

                        const body = document.createElement('div');
                        body.className = 'event-content';
                        body.innerHTML = `
                            <div class="event-time">${item.time}</div>
                            <div class="event-message">${item.message}</div>
                        `;

                        li.appendChild(chip);
                        li.appendChild(body);
                        list.appendChild(li);
                    });
                } catch (error) {
                    console.error('Load events failed', error);
                }
            }

            updateStatus();
            loadEvents();
            setInterval(updateStatus, 300);
            setInterval(loadEvents, 400);
        </script>
    </body>
    </html>
    """


@app.get("/video_feed")
async def video_feed():
    def generate_frames():
        cap = get_camera()
        hands = None
        mp_draw = None
        mp_hands = None
        classifier = None
        speed_ctrl = None
        debouncer = None
        right_missing = 0
        last_gesture = "STOP"
        last_speed = 0
        last_send_time = 0.0

        if VISION_AVAILABLE:
            mp_hands = mp.solutions.hands
            mp_draw = mp.solutions.drawing_utils
            hands = mp_hands.Hands(
                max_num_hands=2,
                min_detection_confidence=0.7,
                min_tracking_confidence=0.6,
            )
            classifier = GestureClassifier()
            speed_ctrl = SpeedController(PINCH_MIN, PINCH_MAX, PINCH_EMA_ALPHA)
            debouncer = GestureDebouncer(DIR_WINDOW, DIR_MIN_VOTES, DIR_MIN_CONF)

        try:
            while True:
                ok, frame = cap.read()
                if not ok:
                    time.sleep(0.1)
                    continue

                frame = cv2.flip(frame, 1)

                if VISION_AVAILABLE and hands is not None:
                    h, w = frame.shape[:2]
                    aspect = w / h if h else 1.0
                    rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
                    results = hands.process(rgb)
                    right_lms, left_lms = split_hands(results)

                    if right_lms is None:
                        right_missing += 1
                        if right_missing >= HAND_RESET_FRAMES:
                            debouncer.reset()
                        dir_label, dir_conf = debouncer.label, debouncer.conf
                        spd_out = 0
                        speed_ctrl.ema.reset()
                    else:
                        right_missing = 0
                        label_id, _, conf = classifier.predict(right_lms)
                        dir_label, dir_conf = debouncer.update(label_id, conf)
                        if left_lms is None:
                            speed_ctrl.ema.reset()
                            spd_out = 0 if dir_label == 0 else DEFAULT_SPD
                        else:
                            spd_out = speed_ctrl.update(left_lms, aspect=aspect)

                    if results.multi_hand_landmarks:
                        for hlm in results.multi_hand_landmarks:
                            mp_draw.draw_landmarks(frame, hlm, mp_hands.HAND_CONNECTIONS)

                    dir_name = LABEL_NAMES.get(dir_label, "STOP")

                    now = time.time()
                    if right_lms is not None and dir_name != "STOP":
                        if get_status().get("mode") != "AUTO":
                            update_status(mode="AUTO")
                            add_event("INFO", "Hand gesture active -> Mode: AUTO")
                    if dir_name != last_gesture or spd_out != last_speed or (now - last_send_time) >= 0.25:
                        mqtt_ok = False
                        if send_data_to_car_and_server:
                            try:
                                mqtt_ok = bool(send_data_to_car_and_server(dir_name, spd_out))
                            except Exception:
                                mqtt_ok = False
                        update_status(gesture=dir_name, speed=spd_out, mqtt="OK" if mqtt_ok else "OFFLINE")
                        if dir_name != last_gesture or spd_out != last_speed:
                            add_event("INFO", f"Gesture: {dir_name} | speed={spd_out}%")
                        last_gesture = dir_name
                        last_speed = spd_out
                        last_send_time = now

                ok, buffer = cv2.imencode(".jpg", frame, [cv2.IMWRITE_JPEG_QUALITY, 65])
                if not ok:
                    continue

                frame_bytes = buffer.tobytes()
                yield (
                    b"--frame\r\n"
                    b"Content-Type: image/jpeg\r\n"
                    b"Content-Length: " + str(len(frame_bytes)).encode() + b"\r\n\r\n"
                    + frame_bytes
                    + b"\r\n"
                )
        finally:
            if hands is not None:
                hands.close()

    return StreamingResponse(generate_frames(), media_type="multipart/x-mixed-replace; boundary=frame")


@app.get("/api/events")
async def get_event_log_api():
    return {"events": get_events()}


@app.get("/api/status")
async def get_status_api():
    return get_status()


@app.post("/api/status")
async def update_status_api(payload: dict):
    update_status(**payload)
    return {"status": "ok"}


@app.post("/api/events")
async def add_event_api(payload: dict):
    add_event(payload.get("level", "INFO"), payload.get("message", "System event"))
    return {"status": "ok"}


@app.get("/health")
async def health_check():
    cap = get_camera()
    is_open = bool(cap.isOpened()) if cap is not None else False
    return JSONResponse({"status": "ok", "camera_open": is_open})


if __name__ == "__main__":
    import uvicorn
    uvicorn.run(app, host="0.0.0.0", port=8000)
