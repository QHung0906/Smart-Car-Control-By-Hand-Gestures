#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <Update.h>
#include <Preferences.h>
#include <math.h>
#include "web_portal.h"
#include "motor_controller.h"
#include "display_sensor.h"
#include "config.h"

static AsyncWebServer server(80);
static Preferences prefs;

float g_dangerDistanceCm = DANGER_DISTANCE_CM;
float g_turnInnerRatio = TURN_INNER_RATIO;
unsigned long g_watchdogTimeoutMs = WATCHDOG_TIMEOUT_MS;
int g_manualSpeed = 100;
String g_wifiSsid = WIFI_SSID;
String g_wifiPass = WIFI_PASSWORD;
String g_staticIp = "192.168.137.100";
bool g_useStaticIp = (USE_STATIC_IP != 0);
unsigned long g_rebootAt = 0;
int g_mapFwd = DIR_FORWARD;
int g_mapBack = DIR_BACKWARD;
int g_mapLeft = DIR_FORWARD_LEFT;
int g_mapRight = DIR_FORWARD_RIGHT;
int g_ledBrightness = 100;
int g_buzzerVolume = 100;

static bool ledState = false;
static bool buzzerState = false;

static void applyMotion(const String& action) {
  if (action == "forward") {
    motorSetManualCommand(g_mapFwd, g_manualSpeed);
  } else if (action == "backward") {
    motorSetManualCommand(g_mapBack, g_manualSpeed);
  } else if (action == "forward_left" || action == "left") {
    motorSetManualCommand(g_mapLeft, g_manualSpeed);
  } else if (action == "forward_right" || action == "right") {
    motorSetManualCommand(g_mapRight, g_manualSpeed);
  } else if (action == "backward_left") {
    motorSetManualCommand(DIR_BACKWARD_LEFT, g_manualSpeed);
  } else if (action == "backward_right") {
    motorSetManualCommand(DIR_BACKWARD_RIGHT, g_manualSpeed);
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

    let lastCmdMs = 0;

    function handleMotion(action) {
      if (isBraked && action !== 'stop') {
        alert('Emergency brake is active! Release brake before moving.');
        return;
      }
      lastCmdMs = Date.now();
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
      if (Date.now() - lastCmdMs < 600) return;
      fetch('/api/data')
        .then(r => r.json())
        .then(d => updateUI(d))
        .catch(() => {});
    }

    setInterval(pollData, 3000);
    pollData();
  </script>
</body>
</html>
)rawliteral";

static void handleRoot(AsyncWebServerRequest *request) {
  request->send(200, "text/html; charset=utf-8", PAGE_HTML);
}

static void handleApiData(AsyncWebServerRequest *request) {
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

  request->send(200, "application/json", json);
}

static void handleCmd(AsyncWebServerRequest *request) {
  if (!request->hasParam("action")) {
    request->send(400, "application/json", "{\"status\":\"error\",\"message\":\"Thieu action\"}");
    return;
  }

  String act = request->getParam("action")->value();
  Serial.printf(">>> [WEB CMD t=%lu] Nhan duoc yeu cau: '%s'\n", millis(), act.c_str());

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
#if defined(CONFIG_IDF_TARGET_ESP32S3)
    rgbLedWrite(YOLO_UNO_LED_PIN, 0, ledState ? (g_ledBrightness * 120 / 100) : 0, ledState ? (g_ledBrightness * 255 / 100) : 0);
#else
    analogWrite(LED_PIN, ledState ? (g_ledBrightness * 255 / 100) : 0);
#endif
    Serial.printf(">>> [PERIPHERAL] LED = %d\n", ledState);
  } else if (act == "buzzer_toggle") {
    buzzerState = !buzzerState;
    analogWrite(BUZZER_PIN, buzzerState ? (g_buzzerVolume * 255 / 100) : 0);
    Serial.printf(">>> [PERIPHERAL] BUZZER = %d\n", buzzerState);
  }

  request->send(200, "application/json", "{\"status\":\"ok\"}");
}

void webPortalInit() {
#if !defined(CONFIG_IDF_TARGET_ESP32S3)
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
#endif

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  delay(100);

  prefs.begin("smartcar", false);
  g_dangerDistanceCm = prefs.getFloat("brake", DANGER_DISTANCE_CM);
  g_turnInnerRatio = prefs.getFloat("turn", TURN_INNER_RATIO);
  g_manualSpeed = prefs.getInt("mspd", 100);
  g_wifiSsid = prefs.getString("ssid", WIFI_SSID);
  g_wifiPass = prefs.getString("pass", WIFI_PASSWORD);
  IPAddress defaultIp(STATIC_IP_ADDR);
  g_staticIp = prefs.getString("ip", defaultIp.toString());
  g_useStaticIp = prefs.getBool("uip", USE_STATIC_IP != 0);
  g_mapFwd = prefs.getInt("mf", DIR_FORWARD);
  g_mapBack = prefs.getInt("mb", DIR_BACKWARD);
  g_mapLeft = prefs.getInt("ml", DIR_FORWARD_LEFT);
  g_mapRight = prefs.getInt("mr", DIR_FORWARD_RIGHT);
  g_ledBrightness = constrain(prefs.getInt("led", 100), 0, 100);
  g_buzzerVolume = constrain(prefs.getInt("buz", 100), 0, 100);

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  delay(100);

  if (g_useStaticIp) {
    IPAddress localIp;
    if (!localIp.fromString(g_staticIp)) localIp = defaultIp;
    IPAddress gateway(localIp[0], localIp[1], localIp[2], 1);
    IPAddress subnet(STATIC_SUBNET_ADDR);
    IPAddress dns = gateway;
    if (!WiFi.config(localIp, gateway, subnet, dns)) {
      Serial.println("[WIFI WARN] Cau hinh IP tinh that bai, chuyen ve DHCP!");
    } else {
      Serial.printf("\n[WIFI] Da cau hinh IP tinh: %s\n", localIp.toString().c_str());
    }
    Serial.println("Dang ket noi vao mang Wi-Fi: '" + g_wifiSsid + "' (Static IP)...");
  } else {
    Serial.println("\nDang ket noi vao mang Wi-Fi: '" + g_wifiSsid + "' (DHCP)...");
  }
  Serial.flush();
  WiFi.begin(g_wifiSsid.c_str(), g_wifiPass.c_str());

  int retries = 0;
  while (WiFi.status() != WL_CONNECTED && retries < 20) {
    delay(500);
    Serial.print(".");
    Serial.flush();
    retries++;
  }

  if (WiFi.status() != WL_CONNECTED &&
      (g_wifiSsid != WIFI_SSID || g_wifiPass != WIFI_PASSWORD || g_staticIp != defaultIp.toString() || g_useStaticIp != (USE_STATIC_IP != 0))) {
    Serial.println("\n[WIFI FALLBACK] Ket noi that bai sau 10s! Quay ve cau hinh mac dinh trong config.h...");
    prefs.remove("ssid");
    prefs.remove("pass");
    prefs.remove("ip");
    prefs.remove("uip");
    g_wifiSsid = WIFI_SSID;
    g_wifiPass = WIFI_PASSWORD;
    g_staticIp = defaultIp.toString();
    g_useStaticIp = (USE_STATIC_IP != 0);
    WiFi.disconnect(true);
    delay(100);
#if USE_STATIC_IP
    IPAddress gw(STATIC_GW_ADDR);
    IPAddress sn(STATIC_SUBNET_ADDR);
    IPAddress dns(STATIC_DNS_ADDR);
    WiFi.config(defaultIp, gw, sn, dns);
#else
    WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE);
#endif
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    retries = 0;
    while (WiFi.status() != WL_CONNECTED && retries < 20) {
      delay(500);
      Serial.print(".");
      Serial.flush();
      retries++;
    }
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

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/data", HTTP_GET, handleApiData);
  server.on("/cmd", HTTP_GET, handleCmd);

  server.on("/api/save_config", HTTP_GET, [](AsyncWebServerRequest *request) {
    bool needReboot = false;
    if (request->hasParam("ssid")) { String v = request->getParam("ssid")->value(); if (v != g_wifiSsid) { g_wifiSsid = v; prefs.putString("ssid", v); needReboot = true; } }
    if (request->hasParam("pass")) { String v = request->getParam("pass")->value(); if (v != g_wifiPass) { g_wifiPass = v; prefs.putString("pass", v); needReboot = true; } }
    if (request->hasParam("ip")) { String v = request->getParam("ip")->value(); if (v != g_staticIp) { g_staticIp = v; prefs.putString("ip", v); needReboot = true; } }
    if (request->hasParam("uip")) { bool v = (request->getParam("uip")->value() == "1"); if (v != g_useStaticIp) { g_useStaticIp = v; prefs.putBool("uip", v); needReboot = true; } }
    if (request->hasParam("brake")) { g_dangerDistanceCm = constrain(request->getParam("brake")->value().toFloat(), 5.0f, 100.0f); prefs.putFloat("brake", g_dangerDistanceCm); }
    if (request->hasParam("turn")) { g_turnInnerRatio = constrain(request->getParam("turn")->value().toFloat(), 0.0f, 1.0f); prefs.putFloat("turn", g_turnInnerRatio); }
    if (request->hasParam("mspd")) { g_manualSpeed = constrain(request->getParam("mspd")->value().toInt(), 20, 100); prefs.putInt("mspd", g_manualSpeed); }
    if (request->hasParam("mf")) { g_mapFwd = request->getParam("mf")->value().toInt(); prefs.putInt("mf", g_mapFwd); }
    if (request->hasParam("mb")) { g_mapBack = request->getParam("mb")->value().toInt(); prefs.putInt("mb", g_mapBack); }
    if (request->hasParam("ml")) { g_mapLeft = request->getParam("ml")->value().toInt(); prefs.putInt("ml", g_mapLeft); }
    if (request->hasParam("mr")) { g_mapRight = request->getParam("mr")->value().toInt(); prefs.putInt("mr", g_mapRight); }
    if (request->hasParam("led")) { g_ledBrightness = constrain(request->getParam("led")->value().toInt(), 0, 100); prefs.putInt("led", g_ledBrightness); }
    if (request->hasParam("buz")) { g_buzzerVolume = constrain(request->getParam("buz")->value().toInt(), 0, 100); prefs.putInt("buz", g_buzzerVolume); }
    request->send(200, "text/plain", needReboot ? "REBOOT" : "OK");
    if (needReboot) { g_rebootAt = millis() + 800; }
  });

  server.on("/update", HTTP_GET, [](AsyncWebServerRequest *request) {
    auto opts = [](int sel) {
      String o = "";
      o += "<option value='1'" + String(sel == 1 ? " selected" : "") + ">FORWARD</option>";
      o += "<option value='2'" + String(sel == 2 ? " selected" : "") + ">BACKWARD</option>";
      o += "<option value='3'" + String(sel == 3 ? " selected" : "") + ">LEFT</option>";
      o += "<option value='4'" + String(sel == 4 ? " selected" : "") + ">RIGHT</option>";
      return o;
    };
    String html =
      "<!doctype html><html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
      "<title>Smart Car - Settings &amp; OTA</title>"
      "<style>body{background:#181425;color:#fff;font-family:monospace;display:flex;justify-content:center;align-items:center;min-height:100vh;margin:0;padding:16px}"
      ".wrap{display:grid;grid-template-columns:1fr 1fr;gap:16px;max-width:780px;width:100%}"
      ".box{background:#262b44;border:4px solid #000;padding:20px;box-shadow:5px 5px 0 #000}"
      "h2{color:#feae34;margin:0 0 14px;font-size:15px}"
      ".row{display:flex;justify-content:space-between;align-items:center;background:#1e2236;border:2px solid #000;padding:7px 10px;margin-bottom:8px;font-size:13px}"
      ".row input,.row select{width:130px;background:#0f121d;border:2px solid #000;color:#63c74d;padding:4px 6px;text-align:right;font-family:monospace}"
      "input[type=file]{margin:14px 0;color:#fff;width:100%}"
      "button{border:3px solid #000;padding:11px;font-weight:bold;cursor:pointer;width:100%;font-family:monospace}"
      ".btn-save{background:#0095e9;color:#fff;margin-top:6px}.btn-ota{background:#63c74d;color:#000}"
      "@media(max-width:680px){.wrap{grid-template-columns:1fr}}</style></head>"
      "<body><div class='wrap'>"
      "<div class='box'><h2>SYSTEM SETTINGS (LIVE)</h2>"
      "<div class='row'><span>Wi-Fi SSID</span><input id='ss' type='text' value='" + g_wifiSsid + "'></div>"
      "<div class='row'><span>Wi-Fi Pass</span><input id='pw' type='text' value='" + g_wifiPass + "'></div>"
      "<div class='row'><span>Use Static IP</span><input id='ui' type='checkbox'" + String(g_useStaticIp ? " checked" : "") + " style='width:20px;height:20px'></div>"
      "<div class='row'><span>Static IP</span><input id='ip' type='text' value='" + g_staticIp + "'></div>"
      "<div class='row'><span>Brake Dist (cm)</span><input id='b' type='number' step='0.5' value='" + String(g_dangerDistanceCm, 1) + "'></div>"
      "<div class='row'><span>Turn Ratio</span><input id='t' type='number' step='0.05' value='" + String(g_turnInnerRatio, 2) + "'></div>"
      "<div class='row'><span>Manual Spd (%)</span><input id='m' type='number' step='5' value='" + String(g_manualSpeed) + "'></div>"
      "<div class='row'><span>LED Bright (%)</span><input id='ld' type='number' min='0' max='100' step='5' value='" + String(g_ledBrightness) + "'></div>"
      "<div class='row'><span>Buzzer Vol (%)</span><input id='bz' type='number' min='0' max='100' step='5' value='" + String(g_buzzerVolume) + "'></div>"
      "<div class='row'><span>Btn FWD &rarr;</span><select id='mf'>" + opts(g_mapFwd) + "</select></div>"
      "<div class='row'><span>Btn BACK &rarr;</span><select id='mb'>" + opts(g_mapBack) + "</select></div>"
      "<div class='row'><span>Btn LEFT &rarr;</span><select id='ml'>" + opts(g_mapLeft) + "</select></div>"
      "<div class='row'><span>Btn RIGHT &rarr;</span><select id='mr'>" + opts(g_mapRight) + "</select></div>"
      "<button class='btn-save' onclick='saveCfg()'>SAVE CONFIG</button>"
      "<div id='msg' style='margin-top:8px;color:#63c74d;font-size:12px'></div></div>"
      "<div class='box'><h2>OTA FIRMWARE (.BIN)</h2>"
      "<form method='POST' action='/update' enctype='multipart/form-data'>"
      "<input type='file' name='update' accept='.bin' required>"
      "<button class='btn-ota' type='submit'>UPLOAD &amp; FLASH</button></form></div>"
      "</div><script>async function saveCfg(){const q=`ssid=${encodeURIComponent(ss.value)}&pass=${encodeURIComponent(pw.value)}&uip=${ui.checked?1:0}&ip=${encodeURIComponent(ip.value)}&brake=${b.value}&turn=${t.value}&mspd=${m.value}&led=${ld.value}&buz=${bz.value}&mf=${mf.value}&mb=${mb.value}&ml=${ml.value}&mr=${mr.value}`;"
      "const r=await fetch('/api/save_config?'+q);const txt=await r.text();msg.textContent=txt==='REBOOT'?'Saved! Rebooting with new Wi-Fi/IP...':(r.ok?'Saved! Applied immediately!':'Save failed');}</script></body></html>";
    request->send(200, "text/html", html);
  });
  server.on("/update", HTTP_POST, [](AsyncWebServerRequest *request) {
    bool ok = !Update.hasError();
    AsyncWebServerResponse *response = request->beginResponse(200, "text/plain", ok ? "OTA SUCCESS! Rebooting..." : "OTA FAILED!");
    response->addHeader("Connection", "close");
    request->send(response);
    if (ok) {
      delay(500);
      ESP.restart();
    }
  }, [](AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final) {
    if (!index) {
      Serial.printf("[OTA] Start: %s\n", filename.c_str());
      if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
        Update.printError(Serial);
      }
    }
    if (!Update.hasError() && Update.write(data, len) != len) {
      Update.printError(Serial);
    }
    if (final) {
      if (Update.end(true)) {
        Serial.printf("[OTA] Success: %u bytes. Rebooting...\n", index + len);
      } else {
        Update.printError(Serial);
      }
    }
  });
  server.begin();

  Serial.println("May chu Async Web Portal da san sang hoat dong.");
}

void webPortalHandle() {
  if (g_rebootAt != 0 && millis() >= g_rebootAt) {
    ESP.restart();
  }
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
