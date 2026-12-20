// FogSonar
// connect phone to wifi "FogSonar" (pw fog12345), then open 192.168.4.1
// boosted version -> set useAmp true (gate on D32, amp out on D34)

#include <WiFi.h>
#include <WebServer.h>

bool useAmp = true;

// hc-sr04
int trig = 13;
int echo = 33;

// our own tx/rx + amp
int tx = 32;
int ampIn = 34;
int ampThresh = 600;     // still need to tune these two
int hardThresh = 1500;

// lights + buzzer
int green = 25;
int blue = 26;
int red = 27;
int buzz = 14;

float temp = 20;         // air temp, lower it at night
float reaction = 1.5;    // rider reaction time (s)
float sysDelay = 0.4;    // our own delay (s)
float brake = 5.0;       // m/s2, wet road
float redMin = 80;       // cm
float blueMin = 150;     // cm

WebServer server(80);

float dist = -1, prevDist = -1;
float spd = 0;           // cm/s, + means getting closer
float hitIn = -1;
float stopDist = 0;
int hits = 0;
int level = 0;           // 0 green, 1 blue, 2 red
int strength = -1;
String echoType = "";
unsigned long lastRead = 0;

const char page[] = R"rawliteral(
<!DOCTYPE html><html><head>
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>FogSonar</title>
<style>
body{font-family:sans-serif;margin:0;padding-top:40px;text-align:center}
.big{font-size:64px;margin:16px 0}
.row{font-size:22px;margin:8px}
</style></head><body>
<div class="row" id="status">connecting...</div>
<div class="big" id="dist">--</div>
<div class="row" id="speed"></div>
<div class="row" id="stop"></div>
<div class="row" id="hit"></div>
<div class="row" id="type"></div>
<script>
const bg = ["#c8f7c5", "#c9ddff", "#ffc9c9"];
async function update() {
  try {
    const d = await (await fetch('/data')).json();
    document.body.style.background = bg[d.level];
    document.getElementById('status').textContent = d.status;
    document.getElementById('dist').textContent = d.dist < 0 ? 'clear' : (d.dist / 100).toFixed(2) + ' m';
    document.getElementById('speed').textContent = d.dist < 0 ? '' : d.kmh + ' km/h';
    document.getElementById('stop').textContent = d.dist < 0 ? '' : 'needs ' + (d.stop / 100).toFixed(2) + ' m to stop';
    document.getElementById('hit').textContent = d.hit > 0 ? 'hit in ' + d.hit + ' s' : '';
    document.getElementById('type').textContent = d.type;
  } catch (e) {}
  setTimeout(update, 300);
}
update();
</script></body></html>
)rawliteral";

// speed of sound in cm per microsecond
float sound() {
  return (331.3 + 0.606 * temp) / 10000.0;
}

float hcPing() {
  digitalWrite(trig, LOW);
  delayMicroseconds(2);
  digitalWrite(trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(trig, LOW);

  long t = pulseIn(echo, HIGH, 25000);
  if (t == 0) return -1;
  return t * sound() / 2;
}

// tick, 2ms gap, tick. only accept an echo that comes back in the same rhythm
float ampPing() {
  unsigned long start = micros();

  ledcWrite(tx, 128); delayMicroseconds(200); ledcWrite(tx, 0);
  delayMicroseconds(2000);
  ledcWrite(tx, 128); delayMicroseconds(200); ledcWrite(tx, 0);

  unsigned long first = 0;
  int peak = 0;
  bool high = false;

  while (micros() < start + 90000) {
    unsigned long now = micros();
    if (now < start + 3500) continue;   // rx is still ringing from our own ping

    int v = analogRead(ampIn);

    if (first == 0) {
      if (v > ampThresh) {
        first = now;
        peak = v;
        high = true;
      }
    } else {
      unsigned long gap = now - first;
      if (high) {
        if (v > peak) peak = v;
        if (v < ampThresh) high = false;
      } else if (gap > 1800 && gap < 2600 && v > ampThresh) {
        strength = peak;
        return (first - start) * sound() / 2;
      } else if (gap >= 2600) {
        first = 0;   // wrong rhythm, probably someone else's ping
      }
    }
  }
  return -1;
}

// take 3 readings and use the middle one
float hcDist() {
  float r[3];
  int n = 0;
  for (int i = 0; i < 3; i++) {
    float d = hcPing();
    if (d > 0) r[n++] = d;
    delay(10);
  }
  if (n < 2) return -1;

  for (int i = 0; i < n - 1; i++)
    for (int j = i + 1; j < n; j++)
      if (r[j] < r[i]) { float t = r[i]; r[i] = r[j]; r[j] = t; }

  if (n == 3) return r[1];
  return (r[0] + r[1]) / 2;
}

float getDist() {
  strength = -1;
  if (!useAmp) return hcDist();

  float d = ampPing();
  if (d > 0) return d;

  // amp is blind under ~60cm so fall back to the hc-sr04 there
  float close = hcPing();
  if (close > 0 && close < 60) return close;
  return -1;
}

void readSensor() {
  float d = getDist();
  unsigned long now = millis();

  if (d < 0) {
    hits = 0;
    spd = 0;
    prevDist = -1;
    dist = -1;
  } else {
    hits++;
    if (prevDist > 0) {
      float dt = (now - lastRead) / 1000.0;
      float moved = prevDist - d;
      if (abs(moved) > 150) spd = 0;           // jumped too much, new object
      else spd = 0.7 * spd + 0.3 * (moved / dt);
    }
    prevDist = d;
    dist = d;
  }
  lastRead = now;

  bool real = hits >= 3;   // 3 in a row, so random blips don't count

  // stopping distance = reaction part + braking part
  float v = (spd > 5) ? spd / 100.0 : 0;
  stopDist = (v * (reaction + sysDelay) + v * v / (2 * brake)) * 100;

  hitIn = (real && spd > 5) ? dist / spd : -1;

  float redLine = max(redMin, stopDist);
  float blueLine = max(blueMin, stopDist * 1.5f);

  if (!real) level = 0;
  else if (dist <= redLine) level = 2;
  else if (dist <= blueLine) level = 1;
  else level = 0;

  // echo strength is only extra info, it never changes the colour
  echoType = "";
  if (real && strength > 0) {
    float adj = strength * (dist / 100.0);
    if (adj > hardThresh) echoType = "strong echo (hard or big)";
    else echoType = "weak echo (soft or small)";
  }
}

void lightsAndBuzzer() {
  digitalWrite(green, level == 0);
  digitalWrite(blue, level == 1);
  digitalWrite(red, level == 2);

  bool on = false;
  if (level == 1) on = millis() % 1000 < 150;   // short beep every second
  if (level == 2) on = true;                     // nonstop
  digitalWrite(buzz, on);
}

String status() {
  if (hits < 3) return "clear";
  if (spd > 5) return "approaching";
  if (spd < -5) return "moving away";
  return "not moving";
}

void sendData() {
  String j = "{";
  j += "\"dist\":" + String(hits >= 3 ? dist : -1, 1);
  j += ",\"kmh\":" + String(spd * 0.036, 1);
  j += ",\"stop\":" + String(stopDist, 1);
  j += ",\"hit\":" + String(hitIn, 1);
  j += ",\"level\":" + String(level);
  j += ",\"status\":\"" + status() + "\"";
  j += ",\"type\":\"" + echoType + "\"}";
  server.send(200, "application/json", j);
}

void printIt() {
  if (hits < 3) {
    Serial.println("clear");
    return;
  }
  Serial.print(dist);
  Serial.print(" cm | ");
  Serial.print(spd * 0.036);
  Serial.print(" km/h | stop in ");
  Serial.print(stopDist);
  Serial.print(" cm | ");
  Serial.print(status());
  if (hitIn > 0) {
    Serial.print(" | hit in ");
    Serial.print(hitIn);
    Serial.print(" s");
  }
  if (strength > 0) {
    Serial.print(" | strength ");
    Serial.print(strength);
    Serial.print(" ");
    Serial.print(echoType);
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);

  pinMode(trig, OUTPUT);
  pinMode(echo, INPUT);
  pinMode(green, OUTPUT);
  pinMode(blue, OUTPUT);
  pinMode(red, OUTPUT);
  pinMode(buzz, OUTPUT);

  pinMode(ampIn, INPUT);
  analogReadResolution(12);
  ledcAttach(tx, 40000, 8);
  ledcWrite(tx, 0);

  WiFi.softAP("FogSonar", "fog12345");
  server.on("/", []() { server.send(200, "text/html", page); });
  server.on("/data", sendData);
  server.begin();

  Serial.print("open http://");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  server.handleClient();

  if (millis() - lastRead >= 100) {
    readSensor();
    printIt();
  }

  lightsAndBuzzer();
}