
#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

// SMART LASER MATERIAL DETECTOR 2027
// Lifehackstogo

// GPIO
const int LDR_PIN = 34;
const int METAL_PIN = 35;
const int SERVO_PIN = 18;

const int LED_RED = 25;
const int LED_YELLOW = 26;
const int LED_GREEN = 27;
const int BUZZER_PIN = 23;

// Einstellungen
int laserThreshold = 1200;

const int ANGLE_METAL = 0;
const int ANGLE_READY = 90;
const int ANGLE_NON_METAL = 180;

// WiFi
const char* ssid = "Lifehackstogo-Material";
const char* password = "12345678";

WebServer server(80);
Servo pointerServo;

enum State { READY, METAL, NON_METAL };

State currentState = READY;
State candidateState = READY;

unsigned long candidateSince = 0;
unsigned long lastPrint = 0;

int ldrValue = 0;
bool objectDetected = false;
bool metalDetected = false;

// ========================================
// SMARTPHONE WEB INTERFACE
// ========================================

const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport"
content="width=device-width, initial-scale=1">
<title>SMART MATERIAL DETECTOR</title>

<style>
* { box-sizing: border-box; }

body {
  background: #101720;
  color: white;
  font-family: Arial, sans-serif;
  text-align: center;
  margin: 0;
  padding: 20px;
}

.container {
  max-width: 500px;
  margin: auto;
}

h1 {
  font-size: 24px;
  margin-bottom: 5px;
}

.subtitle {
  color: #aab5c4;
  font-size: 15px;
}

svg {
  width: 100%;
  margin-top: 20px;
}

#needle {
  transform-origin: 150px 150px;
  transition: transform 0.3s ease;
}

.status {
  padding: 22px;
  border-radius: 12px;
  font-size: 32px;
  font-weight: bold;
  margin: 15px 0;
  background: #eac02b;
  color: black;
}

.info {
  background: #202b38;
  border-radius: 12px;
  padding: 15px;
  margin-top: 15px;
}

.line {
  display: flex;
  justify-content: space-between;
  padding: 12px 0;
  border-bottom: 1px solid #39434e;
}

.footer {
  margin-top: 25px;
  font-size: 20px;
  font-weight: bold;
}

.online {
  color: #22b96b;
  font-size: 13px;
  margin-top: 10px;
}
</style>
</head>

<body>
<div class="container">

<h1>SMART MATERIAL DETECTOR</h1>
<div class="subtitle">2027 | WiFi Live Monitor</div>

<svg viewBox="0 0 300 180">

  <path d="M25 150 A125 125 0 0 1 87.5 41.75"
    stroke="#22b96b" stroke-width="30"
    fill="none"/>

  <path d="M87.5 41.75 A125 125 0 0 1 212.5 41.75"
    stroke="#eac02b" stroke-width="30"
    fill="none"/>

  <path d="M212.5 41.75 A125 125 0 0 1 275 150"
    stroke="#e33e42" stroke-width="30"
    fill="none"/>

  <text x="47" y="106" fill="white"
    font-size="11" text-anchor="middle"
    transform="rotate(-55 47 106)">
    NON-METAL
  </text>

  <text x="150" y="29" fill="black"
    font-size="12" font-weight="bold"
    text-anchor="middle">READY</text>

  <text x="252" y="105" fill="white"
    font-size="12" text-anchor="middle"
    transform="rotate(55 252 105)">
    METAL
  </text>

  <line id="needle"
    x1="150" y1="150"
    x2="150" y2="40"
    stroke="white"
    stroke-width="5"
    stroke-linecap="round"/>

  <circle cx="150" cy="150"
    r="10" fill="#aab5c4"/>

</svg>

<div id="status" class="status">READY</div>

<div class="info">

  <div class="line">
    <span>Laser beam</span>
    <b id="laser">CLEAR</b>
  </div>

  <div class="line">
    <span>Metal detected</span>
    <b id="metal">NO</b>
  </div>

  <div class="line">
    <span>LDR value</span>
    <b id="ldr">0</b>
  </div>

</div>

<div id="connection" class="online">
  CONNECTING...
</div>

<div class="footer">Lifehackstogo</div>

</div>

<script>

async function updateData() {

  try {

    const response = await fetch('/data', {
      cache: 'no-store'
    });

    if (!response.ok) throw new Error();

    const data = await response.json();

    const status = document.getElementById('status');
    const needle = document.getElementById('needle');

    status.innerText = data.state;

    if (data.state === 'METAL') {

      status.style.background = '#e33e42';
      status.style.color = 'white';
      needle.style.transform = 'rotate(90deg)';

    } else if (data.state === 'NON-METAL') {

      status.style.background = '#22b96b';
      status.style.color = 'white';
      needle.style.transform = 'rotate(-90deg)';

    } else {

      status.style.background = '#eac02b';
      status.style.color = 'black';
      needle.style.transform = 'rotate(0deg)';

    }

    document.getElementById('laser').innerText =
      data.object ? 'INTERRUPTED' : 'CLEAR';

    document.getElementById('metal').innerText =
      data.metal ? 'YES' : 'NO';

    document.getElementById('ldr').innerText =
      data.ldr;

    document.getElementById('connection').innerText =
      'LIVE - CONNECTED';

    document.getElementById('connection').style.color =
      '#22b96b';

  } catch (error) {

    document.getElementById('connection').innerText =
      'CONNECTION LOST';

    document.getElementById('connection').style.color =
      '#e33e42';

  }

  setTimeout(updateData, 200);
}

updateData();

</script>

</body>
</html>
)rawliteral";

// ========================================
// STATE NAME
// ========================================

String stateName(State state) {

  if (state == METAL) return "METAL";
  if (state == NON_METAL) return "NON-METAL";

  return "READY";
}

// ========================================
// BUZZER - NON BLOCKING
// ========================================

int buzzerSteps = 0;
bool buzzerOn = false;
unsigned long buzzerTime = 0;

void startBeep(int count) {

  buzzerSteps = count * 2;
  buzzerOn = true;

  digitalWrite(BUZZER_PIN, HIGH);

  buzzerTime = millis();
}

void updateBuzzer() {

  if (buzzerSteps <= 0) return;

  if (millis() - buzzerTime >= 100) {

    buzzerTime = millis();
    buzzerSteps--;

    if (buzzerSteps == 0) {

      buzzerOn = false;
      digitalWrite(BUZZER_PIN, LOW);
      return;
    }

    buzzerOn = !buzzerOn;

    digitalWrite(
      BUZZER_PIN,
      buzzerOn ? HIGH : LOW
    );
  }
}

// ========================================
// SERVO + LED CONTROL
// ========================================

void applyState(State state) {

  digitalWrite(LED_RED, LOW);
  digitalWrite(LED_YELLOW, LOW);
  digitalWrite(LED_GREEN, LOW);

  switch (state) {

    case READY:

      digitalWrite(LED_YELLOW, HIGH);
      pointerServo.write(ANGLE_READY);

      buzzerSteps = 0;
      digitalWrite(BUZZER_PIN, LOW);

      Serial.println("SYSTEM READY");
      break;

    case METAL:

      digitalWrite(LED_RED, HIGH);
      pointerServo.write(ANGLE_METAL);

      startBeep(1);

      Serial.println("METAL DETECTED");
      break;

    case NON_METAL:

      digitalWrite(LED_GREEN, HIGH);
      pointerServo.write(ANGLE_NON_METAL);

      startBeep(2);

      Serial.println("NON-METAL DETECTED");
      break;
  }
}

// ========================================
// WEB SERVER DATA
// ========================================

void handleData() {

  String json = "{";

  json += "\"state\":\"";
  json += stateName(currentState);
  json += "\",";

  json += "\"ldr\":";
  json += String(ldrValue);
  json += ",";

  json += "\"object\":";
  json += (objectDetected ? "true" : "false");
  json += ",";

  json += "\"metal\":";
  json += (metalDetected ? "true" : "false");

  json += "}";

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

// ========================================
// SETUP
// ========================================

void setup() {

  Serial.begin(115200);

  pinMode(LDR_PIN, INPUT);
  pinMode(METAL_PIN, INPUT);

  pinMode(LED_RED, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(BUZZER_PIN, LOW);

  analogReadResolution(12);

  pointerServo.setPeriodHertz(50);
  pointerServo.attach(SERVO_PIN, 500, 2400);

  applyState(READY);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid, password);

  Serial.println();
  Serial.println("SMART MATERIAL DETECTOR 2027");
  Serial.print("WiFi: ");
  Serial.println(ssid);

  Serial.print("IP Address: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", []() {
    server.send_P(200, "text/html", webpage);
  });

  server.on("/data", handleData);

  server.begin();

  Serial.println("WEB SERVER STARTED");
}

// ========================================
// MAIN LOOP
// ========================================

void loop() {

  server.handleClient();
  updateBuzzer();

  ldrValue = analogRead(LDR_PIN);

  objectDetected = ldrValue < laserThreshold;

  // IFM PNP NC sensor
  metalDetected = digitalRead(METAL_PIN) == LOW;

  State newState;

  if (!objectDetected) {

    newState = READY;

  } else if (metalDetected) {

    newState = METAL;

  } else {

    newState = NON_METAL;
  }

  // 150 ms stabilization

  if (newState != candidateState) {

    candidateState = newState;
    candidateSince = millis();
  }

  if (candidateState != currentState &&
      millis() - candidateSince >= 150) {

    currentState = candidateState;
    applyState(currentState);
  }

  // Serial Monitor

  if (millis() - lastPrint >= 500) {

    lastPrint = millis();

    Serial.print("LDR: ");
    Serial.print(ldrValue);

    Serial.print(" | OBJECT: ");
    Serial.print(objectDetected ? "YES" : "NO");

    Serial.print(" | METAL: ");
    Serial.print(metalDetected ? "YES" : "NO");

    Serial.print(" | STATE: ");
    Serial.println(stateName(currentState));
  }

  delay(2);
}
