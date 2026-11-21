#include <WiFi.h>
#include <WebServer.h>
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
    motorSetCommand(DIR_FORWARD, 80);
  } else if (action == "backward") {
    motorSetCommand(DIR_BACKWARD, 80);
  } else if (action == "left") {
    motorSetCommand(DIR_FORWARD_LEFT, 80);
  } else if (action == "right") {
    motorSetCommand(DIR_FORWARD_RIGHT, 80);
  } else if (action == "stop") {
    motorStop();
  }
}

static float getEffectiveDistance() {
  return sensorGetDistance();
}

const char PAGE_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="vi">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Bảng Điều Khiển Xe Tự Hành</title>
  <style>
    :root {
      --bg: #090d16;
      --card-bg: #131c2e;
      --card-border: #1e293b;
      --text-main: #f8fafc;
      --text-muted: #94a3b8;
      --primary: #0284c7;
      --primary-hover: #0369a1;
      --success: #16a34a;
      --warning: #eab308;
      --danger: #dc2626;
      --danger-hover: #b91c1c;
    }
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body {
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
      background: var(--bg);
      color: var(--text-main);
      padding: 16px;
      display: flex;
      justify-content: center;
    }
    .wrapper {
      width: 100%;
      max-width: 460px;
      display: flex;
      flex-direction: column;
      gap: 16px;
    }
    .card {
      background: var(--card-bg);
      border: 1px solid var(--card-border);
      border-radius: 12px;
      padding: 16px;
    }
    .card-title {
      font-size: 0.82rem;
      text-transform: uppercase;
      letter-spacing: 0.08em;
      color: var(--text-muted);
      margin-bottom: 12px;
      font-weight: 700;
    }
    .header-card {
      text-align: center;
      padding: 18px 16px;
    }
    .header-card h1 {
      font-size: 1.25rem;
      font-weight: 700;
      color: #38bdf8;
      margin-bottom: 4px;
    }
    .header-card p {
      font-size: 0.82rem;
      color: var(--text-muted);
    }
    .info-grid {
      display: grid;
      grid-template-columns: repeat(2, 1fr);
      gap: 10px;
    }
    .info-item {
      background: #0d1524;
      border: 1px solid #1e293b;
      padding: 10px 12px;
      border-radius: 8px;
    }
    .info-label {
      font-size: 0.75rem;
      color: var(--text-muted);
      margin-bottom: 2px;
    }
    .info-value {
      font-size: 0.95rem;
      font-weight: 600;
    }
    .badge {
      display: inline-block;
      padding: 2px 8px;
      border-radius: 999px;
      font-size: 0.75rem;
      font-weight: 600;
    }
    .badge-ok { background: rgba(34, 197, 94, 0.15); color: #4ade80; }
    .badge-danger { background: rgba(220, 38, 38, 0.2); color: #f87171; }
    .distance-display {
      display: flex;
      align-items: baseline;
      justify-content: center;
      gap: 6px;
      margin: 8px 0 14px;
    }
    .distance-number {
      font-size: 2.8rem;
      font-weight: 800;
      color: #38bdf8;
      line-height: 1;
    }
    .distance-unit {
      font-size: 1rem;
      color: var(--text-muted);
      font-weight: 600;
    }
    .progress-bar-bg {
      width: 100%;
      height: 10px;
      background: #0f172a;
      border-radius: 6px;
      overflow: hidden;
      border: 1px solid #1e293b;
    }
    .progress-bar-fill {
      height: 100%;
      width: 50%;
      background: var(--success);
      transition: width 0.3s ease, background-color 0.3s ease;
    }
    .btn-brake {
      width: 100%;
      padding: 16px;
      border: none;
      border-radius: 10px;
      font-size: 1.05rem;
      font-weight: 800;
      letter-spacing: 0.05em;
      cursor: pointer;
      color: #fff;
      background: var(--danger);
      transition: opacity 0.2s;
    }
    .btn-brake:active { opacity: 0.8; }
    .btn-brake.active {
      background: #475569;
    }
    .dpad-container {
      display: grid;
      grid-template-columns: repeat(3, 1fr);
      gap: 10px;
      max-width: 280px;
      margin: 0 auto;
    }
    .btn-control {
      aspect-ratio: 1;
      border: 1px solid #334155;
      background: #1e293b;
      color: #f8fafc;
      font-size: 1.3rem;
      font-weight: 700;
      border-radius: 10px;
      cursor: pointer;
      display: flex;
      align-items: center;
      justify-content: center;
      user-select: none;
      transition: background 0.15s;
    }
    .btn-control:active { background: #334155; }
    .btn-stop {
      background: #334155;
      font-size: 0.85rem;
      font-weight: 700;
      color: #fca5a5;
    }
    .toggle-grid {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 10px;
    }
    .btn-toggle {
      padding: 12px;
      border: 1px solid #334155;
      border-radius: 8px;
      background: #1e293b;
      color: #cbd5e1;
      font-size: 0.85rem;
      font-weight: 600;
      cursor: pointer;
      display: flex;
      align-items: center;
      justify-content: center;
      gap: 8px;
    }
    .btn-toggle.active {
      background: rgba(2, 132, 199, 0.25);
      border-color: #0284c7;
      color: #38bdf8;
    }
    .dot {
      width: 8px;
      height: 8px;
      border-radius: 50%;
      background: #64748b;
    }
    .btn-toggle.active .dot { background: #38bdf8; }
  </style>
</head>
<body>
  <div class="wrapper">
    <div class="card header-card">
      <h1>HỆ THỐNG ĐIỀU KHIỂN XE TỰ HÀNH</h1>
      <p>Cổng Chẩn Đoán & Giám Sát Cục Bộ</p>
    </div>

    <div class="card">
      <div class="card-title">Cảm Biến Khoảng Cách Vật Cản (ToF VL53L0X)</div>
      <div class="distance-display">
        <span class="distance-number" id="distVal">--</span>
        <span class="distance-unit">cm</span>
      </div>
      <div class="progress-bar-bg">
        <div class="progress-bar-fill" id="distBar"></div>
      </div>
    </div>

    <button class="btn-brake" id="btnBrake" onclick="toggleBrake()">PHANH KHẨN CẤP</button>

    <div class="card">
      <div class="card-title">Điều Khiển Hướng Động Cơ</div>
      <div class="dpad-container">
        <div></div>
        <button class="btn-control" onclick="sendCmd('forward')">▲</button>
        <div></div>
        <button class="btn-control" onclick="sendCmd('left')">◄</button>
        <button class="btn-control btn-stop" onclick="sendCmd('stop')">DỪNG</button>
        <button class="btn-control" onclick="sendCmd('right')">►</button>
        <div></div>
        <button class="btn-control" onclick="sendCmd('backward')">▼</button>
        <div></div>
      </div>
    </div>

    <div class="card">
      <div class="card-title">Kiểm Tra Ngoại Vi</div>
      <div class="toggle-grid">
        <button class="btn-toggle" id="btnLed" onclick="sendCmd('led_toggle')">
          <span class="dot"></span> Đèn LED
        </button>
        <button class="btn-toggle" id="btnBuzzer" onclick="sendCmd('buzzer_toggle')">
          <span class="dot"></span> Còi Buzzer
        </button>
      </div>
    </div>

    <div class="card">
      <div class="card-title">Thông Tin Kết Nối</div>
      <div class="info-grid">
        <div class="info-item">
          <div class="info-label">Địa Chỉ IP</div>
          <div class="info-value" id="valIp">--</div>
        </div>
        <div class="info-item">
          <div class="info-label">Cường Độ Sóng</div>
          <div class="info-value" id="valRssi">-- dBm</div>
        </div>
        <div class="info-item">
          <div class="info-label">Trạng Thái Xe</div>
          <div class="info-value" id="valState">--</div>
        </div>
        <div class="info-item">
          <div class="info-label">An Toàn</div>
          <div class="info-value"><span class="badge badge-ok" id="valBrakeBadge">Bình thường</span></div>
        </div>
      </div>
    </div>
  </div>

  <script>
    let isBraked = false;

    function sendCmd(action) {
      fetch('/cmd?action=' + action)
        .then(r => r.json())
        .then(d => updateUI(d))
        .catch(err => console.error(err));
    }

    function toggleBrake() {
      sendCmd('brake_toggle');
    }

    function updateUI(data) {
      if (!data) return;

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
        const btnBrake = document.getElementById('btnBrake');
        const badge = document.getElementById('valBrakeBadge');
        if (isBraked) {
          btnBrake.innerText = 'MỞ KHÓA PHANH';
          btnBrake.classList.add('active');
          badge.className = 'badge badge-danger';
          badge.innerText = 'Đã phanh';
        } else {
          btnBrake.innerText = 'PHANH KHẨN CẤP';
          btnBrake.classList.remove('active');
          badge.className = 'badge badge-ok';
          badge.innerText = 'Bình thường';
        }
      }

      if (data.motor) document.getElementById('valState').innerText = data.motor;
      if (data.ip) document.getElementById('valIp').innerText = data.ip;
      if (data.rssi !== undefined) document.getElementById('valRssi').innerText = data.rssi + ' dBm';

      const btnLed = document.getElementById('btnLed');
      if (data.led) btnLed.classList.add('active'); else btnLed.classList.remove('active');

      const btnBuzzer = document.getElementById('btnBuzzer');
      if (data.buzzer) btnBuzzer.classList.add('active'); else btnBuzzer.classList.remove('active');
    }

    function pollData() {
      fetch('/api/data')
        .then(r => r.json())
        .then(d => updateUI(d))
        .catch(err => {});
    }

    setInterval(pollData, 600);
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
    server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Thieu tham so action\"}");
    return;
  }

  String act = server.arg("action");

  if (act == "brake_toggle") {
    motorSetEmergencyBrake(!motorIsEmergencyBrake());
  } else if (act == "forward" || act == "backward" || act == "left" || act == "right" || act == "stop") {
    applyMotion(act);
  } else if (act == "led_toggle") {
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState ? HIGH : LOW);
    digitalWrite(YOLO_UNO_LED_PIN, ledState ? HIGH : LOW);
  } else if (act == "buzzer_toggle") {
    buzzerState = !buzzerState;
    digitalWrite(BUZZER_PIN, buzzerState ? HIGH : LOW);
  }

  handleApiData();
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
  WiFi.setSleep(false); // Bat che do day du de khong bo sot goi tin bat tay Wi-Fi
  delay(100);

  Serial.println("\nDang ket noi vao mang Wi-Fi: '" + String(WIFI_SSID) + "'");
  if (!WiFi.config(WIFI_STATIC_IP, WIFI_GATEWAY, WIFI_SUBNET, WIFI_DNS)) {
    Serial.println("Cau hinh IP tinh that bai!");
  }
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int retries = 0;
  while (WiFi.status() != WL_CONNECTED && retries < 40) {
    delay(500);
    Serial.print(".");
    retries++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    WiFi.setSleep(true); // Sau khi da ket noi moi bat tiet kiem nang luong giai nhiet
    Serial.println("\nKet noi Wi-Fi thanh cong!");
    Serial.print("Dia chi IP truy cap: http://");
    Serial.println(WiFi.localIP());
  } else {
    Serial.print("\nKet noi Wi-Fi that bai! Ma trang thai: ");
    Serial.println(WiFi.status());
    Serial.println("Quet cac mang 2.4GHz xung quanh de kiem tra:");
    int n = WiFi.scanNetworks();
    if (n == 0) {
      Serial.println("  (Khong tim thay mang 2.4GHz nao!)");
    } else {
      for (int i = 0; i < n && i < 8; ++i) {
        Serial.print("  - SSID: '"); Serial.print(WiFi.SSID(i));
        Serial.print("' (RSSI: "); Serial.print(WiFi.RSSI(i)); Serial.println(" dBm)");
      }
    }
  }

  server.on("/", handleRoot);
  server.on("/api/data", handleApiData);
  server.on("/cmd", handleCmd);
  server.begin();

  Serial.println("May chu Web Portal da san sang hoat dong.");
}

void webPortalHandle() {
  server.handleClient();
}

void webPortalSetDistance(float cm) {
  // Khoang cach duoc dong bo qua display_sensor
}

float webPortalGetDistance() {
  return sensorGetDistance();
}

bool webPortalIsEmergencyBrake() {
  return motorIsEmergencyBrake();
}

String getLocalIP() {
  return WiFi.localIP().toString();
}
