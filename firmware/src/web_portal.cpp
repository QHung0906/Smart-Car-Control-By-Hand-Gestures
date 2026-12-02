#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <math.h>
#include "web_portal.h"
#include "motor_controller.h"
#include "display_sensor.h"
#include "config.h"

static WebServer server(80);

static bool ledState = false;
static bool buzzerState = false;

static void applyMotion(const String& action) {
  if (action == "forward") {
    motorSetManualCommand(DIR_FORWARD, 100);
  } else if (action == "backward") {
    motorSetManualCommand(DIR_BACKWARD, 100);
  } else if (action == "forward_left" || action == "left") {
    motorSetManualCommand(DIR_FORWARD_LEFT, 100);
  } else if (action == "forward_right" || action == "right") {
    motorSetManualCommand(DIR_FORWARD_RIGHT, 100);
  } else if (action == "backward_left") {
    motorSetManualCommand(DIR_BACKWARD_LEFT, 100);
  } else if (action == "backward_right") {
    motorSetManualCommand(DIR_BACKWARD_RIGHT, 100);
  } else if (action == "stop") {
    motorStop();
  }
}

static float getEffectiveDistance() {
  return sensorGetDistance();
}

const char PAGE_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Smart Car Telemetry & Control</title>
  <link href="https://fonts.googleapis.com/css2?family=Press+Start+2P&family=VT323&display=swap" rel="stylesheet">
  <style>
    :root {
      --bg: #181425;
      --card-bg: #262b44;
      --card-border: #000000;
      --text-main: #ffffff;
      --text-muted: #8b9bb4;
      --primary: #0095e9;
      --primary-hover: #0077be;
      --primary-active: #38bdf8;
      --success: #63c74d;
      --warning: #feae34;
      --danger: #e43b44;
      --danger-hover: #c02a33;
      --btn-bg: #323859;
      --btn-hover: #3f4770;
      --accent: #feae34;
    }

    * {
      box-sizing: border-box;
      margin: 0;
      padding: 0;
      font-family: 'VT323', monospace;
      image-rendering: pixelated;
      user-select: none;
      -webkit-user-select: none;
    }

    body {
      background-color: var(--bg);
      background-image:
        linear-gradient(rgba(255,255,255,0.03) 1px, transparent 1px),
        linear-gradient(90deg, rgba(255,255,255,0.03) 1px, transparent 1px);
      background-size: 20px 20px;
      color: var(--text-main);
      padding: 18px 12px;
      display: flex;
      justify-content: center;
      min-height: 100vh;
    }

    .container {
      width: 100%;
      max-width: 480px;
      display: flex;
      flex-direction: column;
      gap: 14px;
    }

    header {
      text-align: center;
      padding-bottom: 4px;
    }

    header h1 {
      font-family: 'Press Start 2P', monospace;
      font-size: 0.95rem;
      line-height: 1.5;
      letter-spacing: 1px;
      text-transform: uppercase;
      color: var(--accent);
      text-shadow: 3px 3px 0 #000;
    }

    header p {
      font-size: 1.1rem;
      color: var(--text-muted);
      letter-spacing: 0.5px;
      margin-top: 4px;
    }

    .card {
      background-color: var(--card-bg);
      border: 4px solid #000;
      border-radius: 0;
      padding: 14px 16px;
      box-shadow: inset 3px 3px 0 #5a6988, inset -3px -3px 0 #121420, 5px 5px 0 rgba(0, 0, 0, 0.5);
    }

    button {
      border-radius: 0 !important;
      border: 3px solid #000 !important;
      box-shadow: inset 2px 2px 0 rgba(255,255,255,0.25), inset -2px -2px 0 rgba(0,0,0,0.35), 3px 3px 0 #000 !important;
      font-family: 'Press Start 2P', monospace !important;
    }
    button:active {
      transform: translate(2px, 2px);
      box-shadow: 1px 1px 0 #000 !important;
    }

    .card-title {
      font-size: 0.78rem;
      font-weight: 600;
      text-transform: uppercase;
      letter-spacing: 1px;
      color: var(--accent);
      margin-bottom: 12px;
      display: flex;
      align-items: center;
      gap: 6px;
    }

    /* --- TELEMETRY GRID --- */
    .telemetry-grid {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 8px;
    }

    .telemetry-item {
      background: rgba(17, 24, 39, 0.8);
      border: 1px solid rgba(255, 255, 255, 0.05);
      padding: 9px 12px;
      border-radius: 8px;
    }

    .telemetry-label {
      font-size: 0.68rem;
      color: var(--text-muted);
      text-transform: uppercase;
      letter-spacing: 0.6px;
    }

    .telemetry-value {
      font-size: 0.95rem;
      font-weight: 700;
      color: #ffffff;
      margin-top: 3px;
    }

    .badge {
      display: inline-flex;
      align-items: center;
      padding: 2px 7px;
      border-radius: 4px;
      font-size: 0.72rem;
      font-weight: 600;
      letter-spacing: 0.3px;
    }

    .badge-normal {
      background: rgba(16, 185, 129, 0.15);
      color: var(--success);
      border: 1px solid rgba(16, 185, 129, 0.3);
    }

    .badge-danger {
      background: rgba(239, 68, 68, 0.15);
      color: var(--danger);
      border: 1px solid rgba(239, 68, 68, 0.3);
    }

    .motion-highlight {
      color: var(--accent);
      font-weight: 700;
      letter-spacing: 0.5px;
    }

    /* --- 6-AXIS MOTION CONTROLLER --- */
    .motion-grid {
      display: grid;
      grid-template-columns: repeat(3, 1fr);
      gap: 8px;
      max-width: 360px;
      margin: 0 auto;
    }

    .btn-motion {
      background: var(--btn-bg);
      border: 1px solid var(--card-border);
      border-radius: 10px;
      padding: 14px 4px;
      color: var(--text-main);
      display: flex;
      flex-direction: column;
      align-items: center;
      justify-content: center;
      gap: 5px;
      cursor: pointer;
      transition: all 0.12s ease;
      touch-action: manipulation;
    }

    .btn-motion:hover {
      background: var(--btn-hover);
      border-color: var(--accent);
      transform: translateY(-1px);
    }

    .btn-motion:active, .btn-motion.active {
      background: var(--primary);
      border-color: var(--accent);
      box-shadow: 0 0 10px rgba(14, 165, 233, 0.5);
      transform: scale(0.97);
    }

    .btn-motion .arrow {
      font-size: 1.25rem;
      line-height: 1;
      color: var(--accent);
    }

    .btn-motion .label {
      font-size: 0.68rem;
      font-weight: 700;
      letter-spacing: 0.5px;
      text-transform: uppercase;
    }

    /* Center Stop Button */
    .btn-stop {
      background: rgba(239, 68, 68, 0.12);
      border: 1.5px solid var(--danger);
      color: #fca5a5;
    }

    .btn-stop .arrow {
      color: var(--danger);
      font-size: 1rem;
    }

    .btn-stop:hover {
      background: rgba(239, 68, 68, 0.25);
      border-color: #f87171;
    }

    .btn-stop:active, .btn-stop.active {
      background: var(--danger);
      color: #fff;
      box-shadow: 0 0 14px rgba(239, 68, 68, 0.7);
      transform: scale(0.97);
    }

    .btn-stop:active .arrow, .btn-stop.active .arrow {
      color: #fff;
    }

    .brake-container {
      margin-top: 10px;
    }

    .btn-brake {
      width: 100%;
      background: rgba(239, 68, 68, 0.1);
      border: 1px solid rgba(239, 68, 68, 0.6);
      color: #fca5a5;
      padding: 10px;
      border-radius: 8px;
      font-size: 0.78rem;
      font-weight: 700;
      letter-spacing: 0.8px;
      text-transform: uppercase;
      cursor: pointer;
      display: flex;
      align-items: center;
      justify-content: center;
      gap: 6px;
      transition: all 0.15s;
    }

    .btn-brake:hover {
      background: rgba(239, 68, 68, 0.2);
    }

    .btn-brake.active {
      background: var(--danger);
      color: #fff;
      box-shadow: 0 0 12px rgba(239, 68, 68, 0.6);
    }

    /* --- PERIPHERALS & SENSORS --- */
    .peripheral-grid {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 8px;
    }

    .btn-peripheral {
      background: var(--btn-bg);
      border: 1px solid var(--card-border);
      color: var(--text-muted);
      padding: 9px 8px;
      border-radius: 8px;
      font-size: 0.78rem;
      font-weight: 600;
      letter-spacing: 0.4px;
      text-transform: uppercase;
      cursor: pointer;
      transition: all 0.15s;
    }

    .btn-peripheral:hover {
      background: var(--btn-hover);
      color: var(--text-main);
    }

    .btn-peripheral.active {
      background: rgba(14, 165, 233, 0.18);
      border-color: var(--accent);
      color: var(--accent);
    }

    .btn-peripheral.active-warn {
      background: rgba(245, 158, 11, 0.18);
      border-color: var(--warning);
      color: var(--warning);
    }

    /* Rangefinder */
    .range-box {
      margin-top: 4px;
    }

    .range-header {
      display: flex;
      justify-content: space-between;
      align-items: center;
      font-size: 0.78rem;
      margin-bottom: 6px;
      color: var(--text-muted);
    }

    .range-value {
      font-weight: 700;
      font-size: 1.05rem;
      color: var(--accent);
    }

    .range-bar-track {
      background: #1f2937;
      height: 8px;
      border-radius: 4px;
      overflow: hidden;
    }

    .range-bar-fill {
      height: 100%;
      background: var(--success);
      width: 50%;
      transition: width 0.3s ease, background-color 0.3s ease;
    }

    .range-scale {
      display: flex;
      justify-content: space-between;
      font-size: 0.65rem;
      color: var(--text-muted);
      margin-top: 4px;
      letter-spacing: 0.3px;
    }
  </style>
</head>
<body>
  <div class="container">
    <!-- SYSTEM HEADER -->
    <header>
      <h1>Smart Car Telemetry & Control</h1>
      <p>Edge Node Controller | Yolo UNO ESP32-S3</p>
    </header>

    <!-- 1. TELEMETRY & SYSTEM STATUS -->
    <div class="card">
      <div class="card-title">System Status</div>
      <div class="telemetry-grid">
        <div class="telemetry-item">
          <div class="telemetry-label">IP Address</div>
          <div class="telemetry-value" id="valIp">--</div>
        </div>
        <div class="telemetry-item">
          <div class="telemetry-label">Wi-Fi RSSI</div>
          <div class="telemetry-value" id="valRssi">--</div>
        </div>
        <div class="telemetry-item">
          <div class="telemetry-label">Vehicle Motion</div>
          <div class="telemetry-value"><span class="motion-highlight" id="valState">STOPPED</span></div>
        </div>
        <div class="telemetry-item">
          <div class="telemetry-label">Safety Lock</div>
          <div class="telemetry-value"><span class="badge badge-normal" id="valBrakeBadge">NORMAL</span></div>
        </div>
      </div>
    </div>

    <!-- 2. 6-AXIS MOTION CONTROLLER -->
    <div class="card">
      <div class="card-title">Motion Controller</div>
      
      <div class="motion-grid">
        <!-- ROW 1: FORWARD VECTOR -->
        <button class="btn-motion" onclick="handleMotion('forward_left')" title="Forward Left">
          <span class="arrow">&#8598;</span>
          <span class="label">FWD-L</span>
        </button>

        <button class="btn-motion" onclick="handleMotion('forward')" title="Forward">
          <span class="arrow">&#9650;</span>
          <span class="label">FORWARD</span>
        </button>

        <button class="btn-motion" onclick="handleMotion('forward_right')" title="Forward Right">
          <span class="arrow">&#8599;</span>
          <span class="label">FWD-R</span>
        </button>

        <!-- ROW 2: STOP CENTER -->
        <div style="visibility: hidden;"></div>

        <button class="btn-motion btn-stop" onclick="handleMotion('stop')" title="Immediate Stop">
          <span class="arrow">&#9632;</span>
          <span class="label">STOP</span>
        </button>

        <div style="visibility: hidden;"></div>

        <!-- ROW 3: REVERSE VECTOR -->
        <button class="btn-motion" onclick="handleMotion('backward_left')" title="Backward Left">
          <span class="arrow">&#8601;</span>
          <span class="label">BWD-L</span>
        </button>

        <button class="btn-motion" onclick="handleMotion('backward')" title="Backward">
          <span class="arrow">&#9660;</span>
          <span class="label">REVERSE</span>
        </button>

        <button class="btn-motion" onclick="handleMotion('backward_right')" title="Backward Right">
          <span class="arrow">&#8600;</span>
          <span class="label">BWD-R</span>
        </button>
      </div>

      <div class="brake-container">
        <button class="btn-brake" id="btnBrake" onclick="toggleSafetyBrake()">
          Emergency Brake
        </button>
      </div>
    </div>

    <!-- 3. PERIPHERALS -->
    <div class="card">
      <div class="card-title">Peripherals</div>
      <div class="peripheral-grid">
        <button class="btn-peripheral" id="btnLed" onclick="togglePeripheral('led')">
          Headlight LED
        </button>
        <button class="btn-peripheral" id="btnBuzzer" onclick="togglePeripheral('buzzer')">
          Buzzer Horn
        </button>
      </div>
    </div>

    <!-- 4. RANGEFINDER / ToF SENSOR -->
    <div class="card">
      <div class="card-title">Rangefinder (ToF Laser)</div>
      <div class="range-box">
        <div class="range-header">
          <span>Target Distance</span>
          <span class="range-value"><span id="distVal">--</span> cm</span>
        </div>
        <div class="range-bar-track">
          <div class="range-bar-fill" id="distBar" style="width: 50%;"></div>
        </div>
        <div class="range-scale">
          <span>0 cm (Hazard)</span>
          <span>15 cm (Brake)</span>
          <span>30 cm (Caution)</span>
          <span>80+ cm (Clear)</span>
        </div>
      </div>
    </div>
  </div>

  <script>
    let isBraked = false;
    let ledActive = false;
    let buzzerActive = false;

    const motionLabels = {
      'forward': 'FORWARD',
      'backward': 'REVERSE',
      'forward_left': 'FWD-LEFT',
      'forward_right': 'FWD-RIGHT',
      'backward_left': 'BWD-LEFT',
      'backward_right': 'BWD-RIGHT',
      'left': 'FWD-LEFT',
      'right': 'FWD-RIGHT',
      'stop': 'STOPPED'
    };

    function handleMotion(action) {
      if (isBraked && action !== 'stop') {
        alert('Emergency brake is active! Release brake before moving.');
        return;
      }
      // Optimistic update: Cap nhat giao dien ngay tuc khac trong 0ms
      const label = motionLabels[action] || action.toUpperCase();
      document.getElementById('valState').innerText = label;

      fetch('/cmd?action=' + action).catch(() => {});
    }

    function toggleSafetyBrake() {
      fetch('/cmd?action=brake_toggle')
        .then(r => r.json())
        .then(d => updateUI(d))
        .catch(() => {});
    }

    function togglePeripheral(type) {
      fetch('/cmd?action=' + type + '_toggle')
        .then(r => r.json())
        .then(d => updateUI(d))
        .catch(() => {});
    }

    function updateUI(data) {
      if (!data) return;

      if (data.ip) document.getElementById('valIp').innerText = data.ip;
      if (data.rssi !== undefined) document.getElementById('valRssi').innerText = data.rssi + ' dBm';
      if (data.motor) document.getElementById('valState').innerText = data.motor;

      if (data.distance !== undefined) {
        const d = Math.round(data.distance * 10) / 10;
        document.getElementById('distVal').innerText = d.toFixed(1);
        const bar = document.getElementById('distBar');
        const pct = Math.min(100, Math.max(0, (d / 80) * 100));
        bar.style.width = pct + '%';
        if (d < 15) {
          bar.style.backgroundColor = 'var(--danger)';
        } else if (d < 30) {
          bar.style.backgroundColor = 'var(--warning)';
        } else {
          bar.style.backgroundColor = 'var(--success)';
        }
      }

      if (data.brake !== undefined) {
        isBraked = data.brake;
        const btn = document.getElementById('btnBrake');
        const badge = document.getElementById('valBrakeBadge');
        if (isBraked) {
          btn.classList.add('active');
          btn.innerText = 'Release Safety Brake';
          badge.className = 'badge badge-danger';
          badge.innerText = 'LOCKED';
        } else {
          btn.classList.remove('active');
          btn.innerText = 'Emergency Brake';
          badge.className = 'badge badge-normal';
          badge.innerText = 'NORMAL';
        }
      }

      const btnLed = document.getElementById('btnLed');
      if (data.led !== undefined) {
        ledActive = data.led;
        if (ledActive) btnLed.classList.add('active'); else btnLed.classList.remove('active');
      }

      const btnBuzzer = document.getElementById('btnBuzzer');
      if (data.buzzer !== undefined) {
        buzzerActive = data.buzzer;
        if (buzzerActive) btnBuzzer.classList.add('active-warn'); else btnBuzzer.classList.remove('active-warn');
      }
    }

    function pollData() {
      fetch('/api/data')
        .then(r => r.json())
        .then(d => updateUI(d))
        .catch(() => {});
    }

    setInterval(pollData, 1500);
    pollData();
  </script>
</body>
</html>
)rawliteral";

static void handleRoot() {
  server.send_P(200, "text/html; charset=utf-8", PAGE_HTML);
}

static void handleApiData() {
  float dist = getEffectiveDistance();
  String json = "{";
  json += "\"distance\":" + String(dist, 1) + ",";
  json += "\"brake\":" + String(motorIsEmergencyBrake() ? "true" : "false") + ",";
  json += "\"motor\":\"" + motorGetStateName() + "\",";
  json += "\"led\":" + String(ledState ? "true" : "false") + ",";
  json += "\"buzzer\":" + String(buzzerState ? "true" : "false") + ",";
  json += "\"rssi\":" + String(WiFi.RSSI()) + ",";
  json += "\"ip\":\"" + WiFi.localIP().toString() + "\"";
  json += "}";

  server.send(200, "application/json", json);
}

static void handleCmd() {
  if (!server.hasArg("action")) {
    server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Thieu action\"}");
    return;
  }

  String act = server.arg("action");
  Serial.printf(">>> [WEB CMD] Nhan duoc yeu cau: '%s'\n", act.c_str());
  Serial.flush();

  if (act == "brake_toggle") {
    motorSetEmergencyBrake(!motorIsEmergencyBrake());
    Serial.printf(">>> [BRAKE] Trang thai phanh khan cap: %s\n", motorIsEmergencyBrake() ? "DA KHOA" : "DA MO KHOA");
  } else if (act == "forward" || act == "backward" || 
             act == "forward_left" || act == "forward_right" || 
             act == "backward_left" || act == "backward_right" || 
             act == "left" || act == "right" || act == "stop") {
    applyMotion(act);
  } else if (act == "led_toggle") {
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState ? HIGH : LOW);
    digitalWrite(YOLO_UNO_LED_PIN, ledState ? HIGH : LOW);
    Serial.printf(">>> [PERIPHERAL] LED = %d\n", ledState);
  } else if (act == "buzzer_toggle") {
    buzzerState = !buzzerState;
    digitalWrite(BUZZER_PIN, buzzerState ? HIGH : LOW);
    Serial.printf(">>> [PERIPHERAL] BUZZER = %d\n", buzzerState);
  }

  // Tra ve ngay chuoi JSON ngan gon de giai phong socket HTTP ngay tuc khac (<1ms)
  server.send(200, "application/json", "{\"status\":\"ok\"}");
}

void webPortalInit() {
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  pinMode(YOLO_UNO_LED_PIN, OUTPUT);
  digitalWrite(YOLO_UNO_LED_PIN, LOW);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  delay(100);

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  delay(100);

  Serial.println("\nDang ket noi vao mang Wi-Fi: '" + String(WIFI_SSID) + "' (DHCP)...");
  Serial.flush();
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int retries = 0;
  while (WiFi.status() != WL_CONNECTED && retries < 40) {
    delay(500);
    Serial.print(".");
    Serial.flush();
    retries++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    WiFi.setSleep(false); // Tat che do ngu Wi-Fi de phan hoi lenh Web ngay tuc thi (<3ms)
    Serial.println("\n[OK] Ket noi Wi-Fi thanh cong!");
    Serial.print(">>> DIA CHI IP TRUY CAP WEB PORTAL: http://");
    Serial.print(WiFi.localIP());
    Serial.println(" <<<");
    Serial.flush();
  } else {
    Serial.print("\nKet noi Wi-Fi that bai! Ma trang thai: ");
    Serial.println(WiFi.status());
    Serial.println("Quet cac mang 2.4GHz xung quanh de kiem tra:");
    Serial.flush();
    int n = WiFi.scanNetworks();
    if (n == 0) {
      Serial.println("  (Khong tim thay mang 2.4GHz nao!)");
    } else {
      for (int i = 0; i < n && i < 8; ++i) {
        Serial.print("  - SSID: '"); Serial.print(WiFi.SSID(i));
        Serial.print("' (RSSI: "); Serial.print(WiFi.RSSI(i)); Serial.println(" dBm)");
      }
    }
    Serial.flush();
  }

  server.on("/", handleRoot);
  server.on("/api/data", handleApiData);
  server.on("/cmd", handleCmd);
  server.on("/update", HTTP_GET, []() {
    String html =
      "<!doctype html><html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
      "<title>OTA Firmware Update</title>"
      "<style>body{background:#181425;color:#fff;font-family:monospace;display:flex;justify-content:center;align-items:center;min-height:100vh;margin:0}"
      ".box{background:#262b44;border:4px solid #000;padding:24px;max-width:420px;width:90%;text-align:center}"
      "h2{color:#feae34;margin-bottom:12px}.cfg{background:#1e2236;border:2px solid #000;padding:10px;margin:12px 0;font-size:13px;text-align:left;color:#63c74d}"
      "input[type=file]{margin:16px 0;color:#fff}"
      "button{background:#63c74d;color:#000;border:3px solid #000;padding:10px 20px;font-weight:bold;cursor:pointer}</style></head>"
      "<body><div class='box'><h2>OTA FIRMWARE UPDATE</h2>"
      "<div class='cfg'><b>Current Safety &amp; Control Config:</b><br>"
      "• Brake Distance: " + String(DANGER_DISTANCE_CM, 1) + " cm<br>"
      "• Turn Inner Ratio: " + String(TURN_INNER_RATIO, 2) + "<br>"
      "• Watchdog Timeout: " + String(WATCHDOG_TIMEOUT_MS) + " ms</div>"
      "<form method='POST' action='/update' enctype='multipart/form-data'>"
      "<input type='file' name='update' accept='.bin' required><br>"
      "<button type='submit'>UPLOAD &amp; FLASH</button></form></div></body></html>";
    server.send(200, "text/html", html);
  });
  server.on("/update", HTTP_POST, []() {
    server.sendHeader("Connection", "close");
    server.send(200, "text/plain", Update.hasError() ? "OTA FAILED!" : "OTA SUCCESS! Rebooting...");
    delay(500);
    ESP.restart();
  }, []() {
    HTTPUpload& upload = server.upload();
    if (upload.status == UPLOAD_FILE_START) {
      Serial.printf("[OTA] Start: %s\n", upload.filename.c_str());
      if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
        Update.printError(Serial);
      }
    } else if (upload.status == UPLOAD_FILE_WRITE) {
      if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
        Update.printError(Serial);
      }
    } else if (upload.status == UPLOAD_FILE_END) {
      if (Update.end(true)) {
        Serial.printf("[OTA] Success: %u bytes. Rebooting...\n", upload.totalSize);
      } else {
        Update.printError(Serial);
      }
    }
  });
  server.begin();

  Serial.println("May chu Web Portal da san sang hoat dong.");
}

void webPortalHandle() {
  server.handleClient();
}

void webPortalSetDistance(float cm) {}

float webPortalGetDistance() {
  return sensorGetDistance();
}

bool webPortalIsEmergencyBrake() {
  return motorIsEmergencyBrake();
}

String getLocalIP() {
  return WiFi.localIP().toString();
}
