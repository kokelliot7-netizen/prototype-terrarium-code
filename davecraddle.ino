#include <WiFi.h>
#include <WebServer.h>
#include <time.h>
#include <math.h>

const char* ssid     = "Katherine";
const char* password = "Kat190171";

// --- Pins ---
const int LED_PIN    = 4;   
const int PUMP_PIN   = 18;  
const int SENSOR_PIN = 34; 

// --- Fan (Motor Driver) ---
const int ENA_PIN    = 19;  
const int IN1_PIN    = 21;  
const int IN2_PIN    = 22;  

// --- Sensor Constants ---
const int B = 4275;
const int R0 = 100000;

WebServer server(80);

struct tm timeinfo;
bool timeSet = false;
bool autoMode = false;
bool pumpState = false;
bool manualLightState = false;
int fanSpeed = 0;
float currentTemp = 0.0;

int startTime = 360;  
int endTime   = 1200; 
float tempThreshold = 30.0; 

const char index_html[] = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>Garden Dashboard</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    :root { --bg: #0d1117; --card: #161b22; --accent: #58a6ff; --neon-green: #3fb950; --neon-red: #f85149; --text: #c9d1d9; }
    body { font-family: 'Segoe UI', sans-serif; background: var(--bg); color: var(--text); margin: 0; padding-bottom: 50px; }
    
    /* Header Area */
    .header { background: linear-gradient(90deg, #1f6feb, #238636); padding: 20px; box-shadow: 0 4px 15px rgba(0,0,0,0.5); margin-bottom: 20px; }
    .header h1 { margin: 0; font-size: 1.5rem; text-transform: uppercase; letter-spacing: 2px; color: white; }
    
    .container { display: flex; flex-direction: column; align-items: center; gap: 15px; }
    
    /* Glass Card Style */
    .card { background: var(--card); border: 1px solid #30363d; border-radius: 12px; width: 90%; max-width: 450px; padding: 20px; box-sizing: border-box; }
    
    /* Status Displays */
    .temp-circle { font-size: 2.5rem; font-weight: bold; color: var(--neon-green); margin: 10px 0; }
    .time-text { font-family: 'Courier New', monospace; font-size: 1.2rem; color: var(--accent); }
    
    /* Interactive Elements */
    .slider { width: 100%; height: 8px; border-radius: 4px; background: #30363d; outline: none; margin: 15px 0; accent-color: var(--accent); }
    .btn { padding: 14px; margin: 10px 0; cursor: pointer; border-radius: 8px; border: none; font-weight: bold; width: 100%; transition: 0.2s; font-size: 1rem; }
    
    .on { background: var(--neon-green); color: white; box-shadow: 0 0 10px rgba(63, 185, 80, 0.4); }
    .off { background: #21262d; color: #8b949e; border: 1px solid #30363d; }
    
    input[type="time"], input[type="number"] { background: #0d1117; color: white; border: 1px solid #30363d; padding: 8px; border-radius: 6px; }
    label { font-size: 0.9rem; color: #8b949e; }
    .footer-info { font-size: 0.7rem; color: #484f58; margin-top: 20px; }
  </style>
</head>
<body onload="syncTime()">
  <div class="header">
    <h1>Garden Control</h1>
    <div class="time-text" id="espTime">--:--:--</div>
  </div>

  <div class="container">
    <div class="card">
      <label>Current Environment</label>
      <div class="temp-circle"><span id="tempDisplay">--</span>°C</div>
      <button onclick="syncTime()" style="background:none; border:1px solid #30363d; color:#58a6ff; cursor:pointer; font-size:0.8rem; padding:5px 10px; border-radius:4px;">Sync System Time</button>
    </div>

    <div class="card">
      <label>Cooling System</label>
      <div style="margin: 10px 0;">Auto-ON if > <input type="number" class="temp-input" id="tempLimit" value="30" onchange="updateTempLimit()" style="width:50px;"> °C</div>
      <input type="range" min="0" max="255" value="0" class="slider" oninput="updateFan(this.value)">
      <div style="font-size:0.8rem;">Manual Speed: <span id="fanVal">0</span></div>
    </div>

    <div class="card">
      <label>Irrigation</label>
      <button id="pumpBtn" class="btn off" onclick="togglePump()">PUMP OFF</button>
    </div>

    <div class="card">
      <label>Grow Lights</label>
      <button id="autoBtn" class="btn off" onclick="toggleAuto()">SCHEDULE: OFF</button>
      <div id="manualLightDiv"><button id="lightBtn" class="btn off" onclick="toggleLight()">MANUAL LIGHT: OFF</button></div>
      <div id="scheduleDiv" style="display:none; margin-top:15px; border-top: 1px solid #30363d; padding-top:10px;">
        <div style="display:flex; justify-content:space-around;">
          <div><label>Start</label><br><input type="time" id="startTime" value="06:00" onchange="updateSchedule()"></div>
          <div><label>End</label><br><input type="time" id="endTime" value="20:00" onchange="updateSchedule()"></div>
        </div>
      </div>
    </div>

    <div class="footer-info">
      DEVICE IP: <span id="deviceIp">--</span>
    </div>
  </div>

  <script>
    document.getElementById('deviceIp').innerText = window.location.hostname;
    function syncTime() {
      const now = new Date();
      fetch(`/setTime?h=${now.getHours()}&m=${now.getMinutes()}&s=${now.getSeconds()}`)
        .then(r => r.text()).then(t => document.getElementById('espTime').innerText = t);
    }
    function updateFan(val) {
      document.getElementById('fanVal').innerText = val;
      fetch(`/fan?value=${val}`);
    }
    function updateTempLimit() {
      fetch(`/setTempLimit?value=${document.getElementById('tempLimit').value}`);
    }
    function togglePump() {
      fetch('/togglePump').then(r => r.json()).then(data => {
        const btn = document.getElementById('pumpBtn');
        btn.innerText = data.state ? "PUMP ACTIVE" : "PUMP OFF";
        btn.className = data.state ? "btn on" : "btn off";
      });
    }
    function toggleLight() {
      fetch('/toggleLight').then(r => r.json()).then(data => {
        const btn = document.getElementById('lightBtn');
        btn.innerText = data.state ? "LIGHT ON" : "LIGHT OFF";
        btn.className = data.state ? "btn on" : "btn off";
      });
    }
    function toggleAuto() {
      fetch('/toggleAuto').then(r => r.json()).then(data => {
        const btn = document.getElementById('autoBtn');
        btn.innerText = data.auto ? "SCHEDULE: ACTIVE" : "SCHEDULE: OFF";
        btn.className = data.auto ? "btn on" : "btn off";
        document.getElementById('scheduleDiv').style.display = data.auto ? "block" : "none";
        document.getElementById('manualLightDiv').style.display = data.auto ? "none" : "block";
      });
    }
    function updateSchedule() {
      const start = document.getElementById('startTime').value;
      const end = document.getElementById('endTime').value;
      fetch(`/setSchedule?start=${start}&end=${end}`);
    }
    setInterval(() => {
      fetch('/getTime').then(r => r.text()).then(t => document.getElementById('espTime').innerText = t);
      fetch('/getTemp').then(r => r.text()).then(t => { if(t!=="") document.getElementById('tempDisplay').innerText = t; });
    }, 2000);
  </script>
</body>
</html>
)rawliteral";

// --- Handlers (Remaining code is the same as previous) ---

void handleGetTemp() { server.send(200, "text/plain", String(currentTemp, 1)); }
void handleSetTempLimit() { if (server.hasArg("value")) { tempThreshold = server.arg("value").toFloat(); server.send(200, "text/plain", "OK"); } }
void handleFan() { if (server.hasArg("value")) { fanSpeed = server.arg("value").toInt(); server.send(200, "text/plain", "OK"); } }
void handleTogglePump() { pumpState = !pumpState; digitalWrite(PUMP_PIN, pumpState ? HIGH : LOW); server.send(200, "application/json", "{\"state\":" + String(pumpState ? "true" : "false") + "}"); }
void handleToggleLight() { manualLightState = !manualLightState; server.send(200, "application/json", "{\"state\":" + String(manualLightState ? "true" : "false") + "}"); }
void handleSetSchedule() { if (server.hasArg("start") && server.hasArg("end")) { String start = server.arg("start"); String end = server.arg("end"); startTime = (start.substring(0,2).toInt() * 60) + start.substring(3,5).toInt(); endTime = (end.substring(0,2).toInt() * 60) + end.substring(3,5).toInt(); server.send(200, "text/plain", "OK"); } }
void handleSetTime() { int h = server.arg("h").toInt(); int m = server.arg("m").toInt(); int s = server.arg("s").toInt(); struct tm tm; tm.tm_year = 2026 - 1900; tm.tm_mon = 0; tm.tm_mday = 1; tm.tm_hour = h; tm.tm_min = m; tm.tm_sec = s; time_t t = mktime(&tm); struct timeval now = { .tv_sec = t }; settimeofday(&now, NULL); timeSet = true; server.send(200, "text/plain", "Synced"); }
void handleGetTime() { getLocalTime(&timeinfo); char timeStr[9]; strftime(timeStr, sizeof(timeStr), "%H:%M:%S", &timeinfo); server.send(200, "text/plain", timeStr); }
void handleToggleAuto() { autoMode = !autoMode; server.send(200, "application/json", "{\"auto\":" + String(autoMode ? "true" : "false") + "}"); }

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  pinMode(PUMP_PIN, OUTPUT); pinMode(IN1_PIN, OUTPUT); pinMode(IN2_PIN, OUTPUT); pinMode(ENA_PIN, OUTPUT); pinMode(LED_PIN, OUTPUT);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.print("  URL: http://"); Serial.println(WiFi.localIP());

  server.on("/", []() { server.send(200, "text/html", index_html); });
  server.on("/fan", handleFan); server.on("/getTemp", handleGetTemp); server.on("/setTempLimit", handleSetTempLimit);
  server.on("/togglePump", handleTogglePump); server.on("/toggleLight", handleToggleLight);
  server.on("/setSchedule", handleSetSchedule); server.on("/setTime", handleSetTime);
  server.on("/getTime", handleGetTime); server.on("/toggleAuto", handleToggleAuto);
  server.begin();
}

void loop() {
  server.handleClient();
  int a = analogRead(SENSOR_PIN);
  if (a > 0) {
    float R = 4095.0 / (float)a - 1.0; R = R0 * R;
    currentTemp = 1.0 / (log(R / R0) / B + 1 / 298.15) - 273.15;
  }
  digitalWrite(IN1_PIN, HIGH); digitalWrite(IN2_PIN, LOW);
  if (currentTemp >= tempThreshold) { analogWrite(ENA_PIN, 255); } 
  else { analogWrite(ENA_PIN, fanSpeed); }
  if (autoMode && timeSet) {
    getLocalTime(&timeinfo);
    int currentMin = (timeinfo.tm_hour * 60) + timeinfo.tm_min;
    if (currentMin >= startTime && currentMin < endTime) {
      int midPoint = (startTime + endTime) / 2;
      int b = (currentMin <= midPoint) ? map(currentMin, startTime, midPoint, 0, 255) : map(currentMin, midPoint, endTime, 255, 0);
      analogWrite(LED_PIN, b);
    } else { analogWrite(LED_PIN, 0); }
  } else { analogWrite(LED_PIN, manualLightState ? 255 : 0); }
  delay(100); 
}