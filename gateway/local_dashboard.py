import os
import sys
import time
import cv2
from datetime import datetime
from threading import Lock

from fastapi import FastAPI
from fastapi.responses import HTMLResponse, StreamingResponse, JSONResponse

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
if ROOT not in sys.path:
    sys.path.append(ROOT)

try:
    from dashboard_state import add_event, get_events, get_status, update_status
except ImportError:
    from gateway.dashboard_state import add_event, get_events, get_status, update_status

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
        return camera


@app.on_event("startup")
def startup_event():
    add_event("INFO", "Local dashboard started")
    add_event("INFO", "Webcam stream ready")
    update_status(mode="AUTO", gesture="STOP", speed=0, mqtt="OK", camera="OK", system="ONLINE")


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
        <style>
            :root {
                --bg: #0b1020;
                --panel: #121a2c;
                --panel-2: #1b2540;
                --accent: #6ee7b7;
                --accent-2: #7dd3fc;
                --warning: #fbbf24;
                --danger: #f87171;
                --text: #edf2ff;
                --muted: #a7b0c3;
                --line: rgba(255,255,255,0.08);
            }
            * { box-sizing: border-box; }
            body {
                margin: 0;
                font-family: Arial, Helvetica, sans-serif;
                background: linear-gradient(135deg, #09111d, #101827 35%, #0f172a);
                color: var(--text);
            }
            .topbar {
                display: flex;
                justify-content: space-between;
                align-items: center;
                padding: 16px 28px;
                border-bottom: 1px solid var(--line);
                background: rgba(7, 10, 20, 0.7);
                backdrop-filter: blur(10px);
            }
            .logo {
                font-size: 1.2rem;
                font-weight: 700;
                letter-spacing: 0.08em;
                text-transform: uppercase;
            }
            .status {
                padding: 8px 14px;
                border-radius: 999px;
                background: rgba(110, 231, 183, 0.12);
                color: var(--accent);
                border: 1px solid rgba(110, 231, 183, 0.3);
                font-size: 0.8rem;
                font-weight: 700;
            }
            .container {
                padding: 28px;
            }
            .grid {
                display: grid;
                grid-template-columns: 1.5fr 0.9fr;
                gap: 24px;
            }
            .panel {
                background: rgba(18, 26, 44, 0.9);
                border: 1px solid var(--line);
                border-radius: 18px;
                box-shadow: 0 8px 20px rgba(0,0,0,0.25);
                overflow: hidden;
            }
            .panel-header {
                padding: 16px 18px;
                border-bottom: 1px solid var(--line);
                font-weight: 700;
                letter-spacing: 0.04em;
                text-transform: uppercase;
                color: var(--muted);
            }
            .video-wrap {
                padding: 12px;
                background: #0a0f1a;
            }
            img {
                display: block;
                width: 100%;
                height: 470px;
                object-fit: cover;
                border-radius: 12px;
                background: #090d15;
            }
            .stats {
                display: grid;
                grid-template-columns: repeat(2, minmax(0, 1fr));
                gap: 16px;
                padding: 16px;
            }
            .stat-card {
                padding: 18px;
                border-radius: 14px;
                background: var(--panel-2);
                border: 1px solid var(--line);
            }
            .label {
                color: var(--muted);
                font-size: 0.75rem;
                text-transform: uppercase;
                letter-spacing: 0.06em;
            }
            .value {
                margin-top: 10px;
                font-size: 1.8rem;
                font-weight: 700;
            }
            .event-list {
                list-style: none;
                margin: 0;
                padding: 0;
                max-height: 420px;
                overflow: auto;
            }
            .event-item {
                display: flex;
                gap: 12px;
                padding: 12px 16px;
                border-bottom: 1px solid var(--line);
            }
            .event-item:last-child { border-bottom: none; }
            .chip {
                padding: 4px 8px;
                border-radius: 999px;
                font-size: 0.7rem;
                font-weight: 700;
                align-self: center;
                text-transform: uppercase;
            }
            .info { background: rgba(125, 211, 252, 0.12); color: var(--accent-2); }
            .warning { background: rgba(251, 191, 36, 0.12); color: var(--warning); }
            .danger { background: rgba(248, 113, 113, 0.12); color: var(--danger); }
            .event-content {
                flex: 1;
            }
            .event-time {
                color: var(--muted);
                font-size: 0.76rem;
                margin-bottom: 4px;
            }
            .event-message {
                color: var(--text);
                font-size: 0.92rem;
            }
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
            setInterval(updateStatus, 1500);
            setInterval(loadEvents, 2000);
        </script>
    </body>
    </html>
    """


@app.get("/video_feed")
async def video_feed():
    def generate_frames():
        cap = get_camera()
        while True:
            ok, frame = cap.read()
            if not ok:
                time.sleep(0.1)
                continue

            ok, buffer = cv2.imencode(".jpg", frame, [cv2.IMWRITE_JPEG_QUALITY, 70])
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
            time.sleep(0.033)

    return StreamingResponse(generate_frames(), media_type="multipart/x-mixed-replace; boundary=frame")


@app.get("/api/events")
async def get_event_log_api():
    return {"events": get_events()}


@app.get("/api/status")
async def get_status_api():
    return get_status()


@app.post("/api/events")
async def add_event_api(payload: dict):
    add_event(payload.get("level", "INFO"), payload.get("message", "System event"))
    return {"status": "ok"}


@app.get("/health")
async def health_check():
    cap = get_camera()
    is_open = bool(cap.isOpened()) if cap is not None else False
    return JSONResponse({"status": "ok", "camera_open": is_open})
