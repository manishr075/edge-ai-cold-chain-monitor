/*
  Edge-AI Predictive Cold-Chain Monitor — Firmware v2.0 (Bidirectional GBDT v8)
  =============================================================================
  Hardware: ESP32-WROOM-32 + SHT30-DIS (I2C) + GY-NEO6MV2 GPS (UART2)
  Cloud   : Ubidots MQTT over TLS (port 8883) + LittleFS store-and-forward log

  NEW IN v2.0:
  - Bidirectional Edge-AI v8 (20-tree GBDT for Heat >=8 C AND 20-tree GBDT
    for Freeze <=2 C, trained on 215 inside-carrier Nepal files, pure C).
  - Live Mode 2 (SHT30) now runs full real-time sliding-window bucketing,
    bidirectional Edge-AI v8 inference, Arrhenius VVM7 heat integration,
    and cumulative freeze-exposure tracking (toggle 10-min field buckets
    vs 10-sec bench ice-pack test buckets with 'T').
  - Credentials isolated in config.h (copy from config.example.h; gitignored).
  - ESP32 Hardware Task Watchdog (esp_task_wdt) + local LED/buzzer alert hooks.

  SINGLE-SIDE ESP32 WIRING (USE_ONE_SIDE_LEFT_PINS = 1):
    SHT30-DIS  : VCC -> 3V3 | GND -> GND | SDA -> GPIO 26 | SCL -> GPIO 25
    NEO-6M GPS : VCC -> VIN (5V) | GND -> GND | TX -> GPIO 33 | RX -> GPIO 32

  SERIAL MONITOR (115200 baud):
    1 = Replay real Nepal HEAT excursion (1000821007HA3D, 4.2 C -> 9.7 C)
    F = Replay real Nepal FREEZE excursion (1000821008 DHADA04LS, 4.9 C -> 1.2 C)
    2 = Live SHT30 monitoring WITH real-time Edge-AI v8 + Arrhenius + Freeze monitor
    T = Toggle Mode 2 bucket duration: FIELD (600 s = 10 min) vs BENCH (10 s)
    P = Toggle Replay pace: FAST (3 s) vs NORMAL (5 s)
    B = LittleFS offline buffer status
    G = Live NEO-6M GPS diagnostics
    S = Print system & Edge-AI v8 model info
    X = Stop active mode | H = Help
*/

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <HardwareSerial.h>
#include <TinyGPSPlus.h>
#include <LittleFS.h>
#include <esp_task_wdt.h>
#include <math.h>
#include "Adafruit_SHT31.h"

#include "config.h"
#include "edge_ml_model_v8.h"
#include "nepal_replay_dataset.h"

#if USE_ONE_SIDE_LEFT_PINS
static const uint8_t SHT30_SDA_PIN = 26;
static const uint8_t SHT30_SCL_PIN = 25;
static const int GPS_RX_PIN = 33;  // Connect to NEO-6M TX
static const int GPS_TX_PIN = 32;  // Connect to NEO-6M RX
#else
static const uint8_t SHT30_SDA_PIN = 21;
static const uint8_t SHT30_SCL_PIN = 22;
static const int GPS_RX_PIN = 16;
static const int GPS_TX_PIN = 17;
#endif

static const uint8_t  SHT30_I2C_ADDR = 0x44;
static const uint32_t GPS_BAUD = 9600UL;
static const uint32_t GPS_FIX_FRESHNESS_MS = 120000UL;
static const uint16_t MQTT_BUFFER_SIZE = 3072U;
static const uint32_t WDT_TIMEOUT_SEC = 30UL;

static const char* OFFLINE_LOG_PATH = "/ubidots_offline.log";
static const char* OFFLINE_TMP_PATH = "/ubidots_offline.tmp";
static const size_t OFFLINE_LOG_MAX_BYTES = 200000UL;

static const uint32_t LIVE_SAMPLE_INTERVAL_MS = 2000UL;
static const uint32_t MQTT_RETRY_INTERVAL_MS = 8000UL;
static const uint32_t OFFLINE_DRAIN_INTERVAL_MS = 2000UL;

static const double VVM7_REF_T1_K = 310.15;
static const double VVM7_REF_T2_K = 298.15;
static const double VVM7_RATE_T1 = 100.0 / (7.0 * 86400.0);
static const double VVM7_RATE_T2 = 100.0 / (45.0 * 86400.0);

static const uint8_t ML_WINDOW_BUCKETS = 5U;
static const float   SAFE_MIN_TEMP_C = 2.0f;
static const float   SAFE_MAX_TEMP_C = 8.0f;
static const uint8_t ML_PERSISTENCE_WINDOWS = 2U;

WiFiClientSecure secureClient;
PubSubClient mqttClient(secureClient);
Adafruit_SHT31 sht30 = Adafruit_SHT31();
HardwareSerial gpsSerial(2);
TinyGPSPlus gps;

enum RunMode : uint8_t {
  MODE_IDLE = 0,
  MODE_REPLAY_HEAT = 1,
  MODE_LIVE_SHT30 = 2,
  MODE_REPLAY_FREEZE = 3
};

RunMode activeMode = MODE_IDLE;
bool sht30Ready = false;
bool littleFsReady = false;
bool benchFastBucket = true;
uint32_t replayIntervalMs = 3000UL;

uint32_t lastStepMs = 0;
uint32_t lastMqttAttemptMs = 0;
uint32_t lastDrainMs = 0;
uint32_t offlineBufferedCount = 0;

bool gpsFixValid = false;
double gpsLat = NAN, gpsLng = NAN;
uint32_t gpsLastFixMs = 0;
int gpsSats = 0;

struct ColdChainEngine {
  float buckets[ML_WINDOW_BUCKETS];
  uint8_t bucketCount;
  float heatScore;
  float freezeScore;
  bool mlReady;
  uint8_t heatStreak;
  uint8_t freezeStreak;
  double vvmConsumedPct;
  float freezeExposureMin;
  float predMinToBreach;
  float riskScore;
  int anomalyCode;  // 0=NORMAL, 1=HEAT_BREACH, 2=FREEZE_BREACH, 3=PRED_HEAT, 4=PRED_FREEZE
  uint32_t seq;
  double accTempSum;
  double accHumSum;
  uint16_t accSamples;
  uint32_t bucketStartMs;
} eng;

void updateLocalAlerts(int anomalyCode) {
  const bool alert = (anomalyCode != 0);
  if (ALERT_LED_PIN >= 0) digitalWrite(ALERT_LED_PIN, alert ? HIGH : LOW);
  if (ALERT_BUZZER_PIN >= 0) digitalWrite(ALERT_BUZZER_PIN, (anomalyCode == 1 || anomalyCode == 2) ? HIGH : LOW);
}

uint32_t countOfflineRecords() {
  if (!littleFsReady || !LittleFS.exists(OFFLINE_LOG_PATH)) return 0;
  File f = LittleFS.open(OFFLINE_LOG_PATH, "r");
  if (!f) return 0;
  uint32_t n = 0;
  while (f.available()) { if (f.read() == '\n') ++n; }
  f.close();
  return n;
}

void trimOfflineLogIfNeeded() {
  if (!littleFsReady || !LittleFS.exists(OFFLINE_LOG_PATH)) return;
  File f = LittleFS.open(OFFLINE_LOG_PATH, "r");
  if (!f) return;
  const size_t sz = f.size();
  if (sz < OFFLINE_LOG_MAX_BYTES) { f.close(); return; }
  f.seek((size_t)(sz * 0.30));
  f.readStringUntil('\n');
  File tmp = LittleFS.open(OFFLINE_TMP_PATH, "w");
  if (tmp) {
    while (f.available()) {
      String ln = f.readStringUntil('\n');
      ln.trim();
      if (ln.length() > 0) tmp.println(ln);
    }
    tmp.close();
  }
  f.close();
  LittleFS.remove(OFFLINE_LOG_PATH);
  LittleFS.rename(OFFLINE_TMP_PATH, OFFLINE_LOG_PATH);
  offlineBufferedCount = countOfflineRecords();
}

bool appendOfflinePayload(const String& payload) {
  if (!littleFsReady) return false;
  trimOfflineLogIfNeeded();
  File f = LittleFS.open(OFFLINE_LOG_PATH, "a");
  if (!f) return false;
  const size_t w = f.println(payload);
  f.close();
  if (w > 0) { ++offlineBufferedCount; return true; }
  return false;
}

bool cloudReady();
bool publishRawPayload(const String& payload);

void drainOfflineLog(uint8_t maxPerCall = 2U) {
  if (!littleFsReady || offlineBufferedCount == 0 || !cloudReady()) return;
  if (!LittleFS.exists(OFFLINE_LOG_PATH)) { offlineBufferedCount = 0; return; }
  File in = LittleFS.open(OFFLINE_LOG_PATH, "r");
  if (!in) return;
  File out = LittleFS.open(OFFLINE_TMP_PATH, "w");
  if (!out) { in.close(); return; }

  uint8_t sent = 0;
  uint32_t rem = 0;
  bool keepRest = false;
  while (in.available()) {
    String ln = in.readStringUntil('\n');
    ln.trim();
    if (ln.length() == 0) continue;
    if (!keepRest && sent < maxPerCall) {
      if (publishRawPayload(ln)) { ++sent; mqttClient.loop(); }
      else { out.println(ln); ++rem; keepRest = true; }
    } else {
      out.println(ln); ++rem;
    }
  }
  in.close(); out.close();
  LittleFS.remove(OFFLINE_LOG_PATH);
  if (rem > 0) LittleFS.rename(OFFLINE_TMP_PATH, OFFLINE_LOG_PATH);
  else LittleFS.remove(OFFLINE_TMP_PATH);
  offlineBufferedCount = rem;
  if (sent > 0) Serial.printf("[LITTLEFS] Replayed %u record(s) | remaining=%lu\n", sent, (unsigned long)rem);
}

void pollGps() {
  while (gpsSerial.available() > 0) {
    if (gps.encode((char)gpsSerial.read()) && gps.location.isValid()) {
      const double lat = gps.location.lat(), lng = gps.location.lng();
      if (isfinite(lat) && isfinite(lng) && (fabs(lat) > 0.001 || fabs(lng) > 0.001)) {
        gpsFixValid = true; gpsLat = lat; gpsLng = lng; gpsLastFixMs = millis();
        gpsSats = gps.satellites.isValid() ? (int)gps.satellites.value() : 0;
      }
    }
  }
}

bool hasFreshGpsFix() {
  return gpsFixValid && isfinite(gpsLat) && isfinite(gpsLng) && (millis() - gpsLastFixMs <= GPS_FIX_FRESHNESS_MS);
}

bool credentialsConfigured() {
  return String(WIFI_SSID) != "YOUR_WIFI_SSID" && String(UBIDOTS_TOKEN) != "YOUR_UBIDOTS_TOKEN";
}

bool connectWiFi(uint32_t timeoutMs = 8000UL) {
  if (!credentialsConfigured()) return false;
  if (WiFi.status() == WL_CONNECTED) return true;
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < timeoutMs) {
    esp_task_wdt_reset(); pollGps(); delay(200);
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("[WIFI] Connected IP=%s\n", WiFi.localIP().toString().c_str());
    return true;
  }
  return false;
}

bool connectUbidots() {
  if (WiFi.status() != WL_CONNECTED) return false;
  if (mqttClient.connected()) return true;
  if (millis() - lastMqttAttemptMs < MQTT_RETRY_INTERVAL_MS) return false;
  lastMqttAttemptMs = millis();
  secureClient.setInsecure();
  mqttClient.setServer(UBIDOTS_HOST, UBIDOTS_PORT);
  mqttClient.setBufferSize(MQTT_BUFFER_SIZE);
  String clientId = String("cold-chain-v2-") + String((uint32_t)ESP.getEfuseMac(), HEX);
  if (mqttClient.connect(clientId.c_str(), UBIDOTS_TOKEN, "")) {
    Serial.println("[MQTT] Connected TLS to Ubidots");
    return true;
  }
  return false;
}

bool cloudReady() { return WiFi.status() == WL_CONNECTED && mqttClient.connected(); }

bool publishRawPayload(const String& payload) {
  if (!cloudReady()) return false;
  String topic = String("/v1.6/devices/") + UBIDOTS_DEVICE_LABEL;
  bool ok = mqttClient.publish(topic.c_str(), payload.c_str());
  mqttClient.loop();
  return ok;
}

const char* publishOrBuffer(const String& payload) {
  if (!cloudReady()) {
    if (WiFi.status() != WL_CONNECTED) connectWiFi(2500UL);
    connectUbidots();
  }
  if (publishRawPayload(payload)) return "MQTT_QUEUED";
  if (appendOfflinePayload(payload)) return "BUFFERED_LITTLEFS";
  return "DROPPED";
}

void resetEngine() {
  memset(&eng, 0, sizeof(eng));
  eng.heatScore = NAN; eng.freezeScore = NAN;
  eng.predMinToBreach = 120.0f; eng.bucketStartMs = millis();
  updateLocalAlerts(0);
}

void runBidirectionalV8() {
  if (eng.bucketCount < ML_WINDOW_BUCKETS) {
    eng.mlReady = false; eng.heatScore = NAN; eng.freezeScore = NAN; return;
  }
  float mean = 0.0f;
  for (uint8_t i = 0; i < ML_WINDOW_BUCKETS; ++i) mean += eng.buckets[i];
  mean /= (float)ML_WINDOW_BUCKETS;

  float var = 0.0f;
  for (uint8_t i = 0; i < ML_WINDOW_BUCKETS; ++i) { float d = eng.buckets[i] - mean; var += d * d; }
  const float stddev = sqrtf(var / (float)ML_WINDOW_BUCKETS);
  const float latest = eng.buckets[4];
  const float slope = (eng.buckets[4] - eng.buckets[0]) / 40.0f;
  const float d10 = eng.buckets[4] - eng.buckets[3];
  const float d20 = eng.buckets[4] - eng.buckets[2];
  const float accel = slope - (d20 / 20.0f);

  float rising = 0.0f, falling = 0.0f, cntGt6 = 0.0f, cntLt4 = 0.0f;
  for (uint8_t i = 1; i < ML_WINDOW_BUCKETS; ++i) {
    if (eng.buckets[i] > eng.buckets[i - 1]) rising += 1.0f;
    if (eng.buckets[i] < eng.buckets[i - 1]) falling += 1.0f;
  }
  rising /= 4.0f; falling /= 4.0f;
  for (uint8_t i = 0; i < ML_WINDOW_BUCKETS; ++i) {
    if (eng.buckets[i] > 6.0f) cntGt6 += 1.0f;
    if (eng.buckets[i] < 4.0f) cntLt4 += 1.0f;
  }

  const float heatFeat[10]   = {latest, mean, stddev, slope, d10, d20, rising,  8.0f - latest, cntGt6, accel};
  const float freezeFeat[10] = {latest, mean, stddev, slope, d10, d20, falling, latest - 2.0f, cntLt4, accel};

  eng.heatScore = edge_ml_v8_heat_probability(heatFeat);
  eng.freezeScore = edge_ml_v8_freeze_probability(freezeFeat);
  eng.mlReady = true;

  if (eng.heatScore >= EDGE_ML_V8_HEAT_THRESHOLD) ++eng.heatStreak; else eng.heatStreak = 0;
  if (eng.freezeScore >= EDGE_ML_V8_FREEZE_THRESHOLD) ++eng.freezeStreak; else eng.freezeStreak = 0;
}

void ingestBucket(float tempC, float bucketSeconds) {
  ++eng.seq;
  const double tempK = (double)tempC + 273.15;
  const double eaOverR = log(VVM7_RATE_T1 / VVM7_RATE_T2) / ((1.0 / VVM7_REF_T2_K) - (1.0 / VVM7_REF_T1_K));
  const double ratePerSec = VVM7_RATE_T2 * exp(eaOverR * ((1.0 / VVM7_REF_T2_K) - (1.0 / tempK)));
  eng.vvmConsumedPct = fmin(100.0, eng.vvmConsumedPct + ratePerSec * (double)bucketSeconds);

  if (tempC <= SAFE_MIN_TEMP_C) eng.freezeExposureMin += (bucketSeconds / 60.0f);

  if (tempC >= SAFE_MAX_TEMP_C || tempC <= SAFE_MIN_TEMP_C) {
    eng.bucketCount = 0; eng.mlReady = false; eng.heatScore = NAN; eng.freezeScore = NAN;
    eng.heatStreak = 0; eng.freezeStreak = 0; eng.predMinToBreach = 0.0f;
  } else {
    if (eng.bucketCount < ML_WINDOW_BUCKETS) eng.buckets[eng.bucketCount++] = tempC;
    else {
      for (uint8_t i = 0; i < ML_WINDOW_BUCKETS - 1; ++i) eng.buckets[i] = eng.buckets[i + 1];
      eng.buckets[ML_WINDOW_BUCKETS - 1] = tempC;
    }
    eng.predMinToBreach = 120.0f;
    if (eng.bucketCount >= 3) {
      float rate = (eng.buckets[eng.bucketCount - 1] - eng.buckets[eng.bucketCount - 3]) / 20.0f;
      if (rate > 0.002f) eng.predMinToBreach = fminf(120.0f, fmaxf(0.0f, (SAFE_MAX_TEMP_C - tempC) / rate));
      else if (rate < -0.002f) eng.predMinToBreach = fminf(120.0f, fmaxf(0.0f, (tempC - SAFE_MIN_TEMP_C) / (-rate)));
    }
    if (eng.bucketCount >= ML_WINDOW_BUCKETS) runBidirectionalV8();
  }

  if (tempC >= SAFE_MAX_TEMP_C) {
    eng.anomalyCode = 1; eng.riskScore = fminf(100.0f, 80.0f + (tempC - SAFE_MAX_TEMP_C) * 10.0f);
  } else if (tempC <= SAFE_MIN_TEMP_C) {
    eng.anomalyCode = 2; eng.riskScore = fminf(100.0f, 80.0f + (SAFE_MIN_TEMP_C - tempC) * 10.0f);
  } else if (eng.heatStreak >= ML_PERSISTENCE_WINDOWS) {
    eng.anomalyCode = 3; eng.riskScore = fminf(79.0f, 55.0f + eng.heatScore * 24.0f);
  } else if (eng.freezeStreak >= ML_PERSISTENCE_WINDOWS) {
    eng.anomalyCode = 4; eng.riskScore = fminf(79.0f, 55.0f + eng.freezeScore * 24.0f);
  } else {
    eng.anomalyCode = 0;
    float distEdge = fminf(SAFE_MAX_TEMP_C - tempC, tempC - SAFE_MIN_TEMP_C);
    eng.riskScore = fmaxf(0.0f, 1.0f - distEdge / 3.0f) * 40.0f;
  }
  updateLocalAlerts(eng.anomalyCode);
}

const char* anomalyName(int code) {
  switch (code) {
    case 1: return "HEAT_BREACH";
    case 2: return "FREEZE_BREACH";
    case 3: return "PRED_HEAT_WARN";
    case 4: return "PRED_FREEZE_WARN";
    default: return "NORMAL";
  }
}

String buildTelemetryJson(float tempC, float humPct, const char* modeLabel) {
  String j = "{";
  j += "\"temperature\":" + String(tempC, 2U);
  if (isfinite(humPct)) j += ",\"humidity\":" + String(humPct, 2U);
  j += ",\"risk_score\":" + String(eng.riskScore, 1U);
  j += ",\"predicted_min_to_breach\":" + String(eng.predMinToBreach, 1U);
  j += ",\"vaccine_life_consumed_pct\":" + String((float)eng.vvmConsumedPct, 4U);
  j += ",\"freeze_exposure_min\":" + String(eng.freezeExposureMin, 1U);
  j += ",\"anomaly_type\":{\"value\":" + String(eng.anomalyCode) +
       ",\"context\":{\"status\":\"" + anomalyName(eng.anomalyCode) + "\",\"mode\":\"" + modeLabel + "\"}}";
  j += ",\"sequence\":" + String(eng.seq);
  j += ",\"ml_ready\":" + String(eng.mlReady ? 1 : 0);
  if (eng.mlReady && isfinite(eng.heatScore)) {
    j += ",\"decision_tree_score\":" + String(eng.heatScore, 4U);
    j += ",\"freeze_ml_score\":" + String(eng.freezeScore, 4U);
  }
  const bool fresh = hasFreshGpsFix();
  j += ",\"gps_valid\":" + String(fresh ? 1 : 0);
  j += ",\"gps_satellites\":" + String(fresh ? gpsSats : 0);
  if (fresh) {
    j += ",\"position\":{\"value\":1,\"context\":{\"lat\":" + String(gpsLat, 6U) +
         ",\"lng\":" + String(gpsLng, 6U) + ",\"source\":\"LIVE_GPS\"}}";
  } else if (ENABLE_DEMO_GPS_FALLBACK) {
    j += ",\"position\":{\"value\":0,\"context\":{\"lat\":" + String(DEMO_FALLBACK_LAT, 6U) +
         ",\"lng\":" + String(DEMO_FALLBACK_LNG, 6U) + ",\"source\":\"DEMO_FALLBACK_INDOOR_NO_LOCK\"}}";
  }
  j += "}";
  return j;
}

void printHelp() {
  Serial.println("\n=== Edge-AI Cold-Chain Monitor v2.0 (Bidirectional GBDT v8) ===");
  Serial.println("  1 = Replay Nepal HEAT excursion (1000821007HA3D, 4.2 -> 9.7 C)");
  Serial.println("  F = Replay Nepal FREEZE excursion (1000821008 DHADA04LS, 4.9 -> 1.2 C)");
  Serial.println("  2 = Live SHT30 + Real-time Bidirectional Edge-AI v8");
  Serial.println("  T = Toggle Mode 2 bucket duration (10s BENCH vs 600s FIELD)");
  Serial.println("  P = Toggle Replay pace (3s FAST vs 5s NORMAL)");
  Serial.println("  B = LittleFS offline buffer status | G = GPS | S = System info");
  Serial.println("  X = Stop active mode | H = Help\n");
}

void handleSerial() {
  while (Serial.available() > 0) {
    char c = toupper((char)Serial.read());
    if (c == '\r' || c == '\n' || c == ' ') continue;
    if (c == '1') { resetEngine(); activeMode = MODE_REPLAY_HEAT; lastStepMs = 0; Serial.println("MODE=REPLAY_HEAT"); }
    else if (c == 'F') { resetEngine(); activeMode = MODE_REPLAY_FREEZE; lastStepMs = 0; Serial.println("MODE=REPLAY_FREEZE"); }
    else if (c == '2') { resetEngine(); activeMode = MODE_LIVE_SHT30; lastStepMs = 0; Serial.printf("MODE=LIVE_SHT30 (%s)\n", benchFastBucket ? "10s BENCH" : "600s FIELD"); }
    else if (c == 'T') { benchFastBucket = !benchFastBucket; Serial.printf("Mode 2 bucket -> %s\n", benchFastBucket ? "10s BENCH" : "600s FIELD"); }
    else if (c == 'P') { replayIntervalMs = (replayIntervalMs == 3000UL) ? 5000UL : 3000UL; Serial.printf("Replay pace -> %lu ms\n", (unsigned long)replayIntervalMs); }
    else if (c == 'B') {
      size_t sz = 0;
      if (littleFsReady && LittleFS.exists(OFFLINE_LOG_PATH)) { File f = LittleFS.open(OFFLINE_LOG_PATH, "r"); if (f) { sz = f.size(); f.close(); } }
      Serial.printf("[LITTLEFS] mounted=%s | records=%lu | bytes=%lu / %lu\n", littleFsReady ? "YES" : "NO", (unsigned long)offlineBufferedCount, (unsigned long)sz, (unsigned long)OFFLINE_LOG_MAX_BYTES);
    } else if (c == 'G') { Serial.printf("[GPS] fresh=%s | chars=%lu | sats=%d\n", hasFreshGpsFix() ? "YES" : "NO", (unsigned long)gps.charsProcessed(), gpsSats); }
    else if (c == 'S') { Serial.printf("[SYS] GBDT_v8 (Heat thr=%.3f, Freeze thr=%.3f) | SHT30=%s | FreeHeap=%lu B\n", EDGE_ML_V8_HEAT_THRESHOLD, EDGE_ML_V8_FREEZE_THRESHOLD, sht30Ready ? "OK" : "MISSING", (unsigned long)ESP.getFreeHeap()); }
    else if (c == 'X') { activeMode = MODE_IDLE; updateLocalAlerts(0); Serial.println("MODE=STOPPED"); }
    else if (c == 'H') { printHelp(); }
  }
}

void setup() {
  Serial.begin(115200);
  delay(400);
  if (ALERT_LED_PIN >= 0) { pinMode(ALERT_LED_PIN, OUTPUT); digitalWrite(ALERT_LED_PIN, LOW); }
  if (ALERT_BUZZER_PIN >= 0) { pinMode(ALERT_BUZZER_PIN, OUTPUT); digitalWrite(ALERT_BUZZER_PIN, LOW); }

  esp_task_wdt_config_t wdtCfg = { .timeout_ms = WDT_TIMEOUT_SEC * 1000UL, .idle_core_mask = 0, .trigger_panic = true };
  esp_task_wdt_reconfigure(&wdtCfg);
  esp_task_wdt_add(NULL);

  littleFsReady = LittleFS.begin(true);
  offlineBufferedCount = countOfflineRecords();
  Wire.begin(SHT30_SDA_PIN, SHT30_SCL_PIN);
  sht30Ready = sht30.begin(SHT30_I2C_ADDR);
  gpsSerial.begin(GPS_BAUD, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);

  resetEngine();
  connectWiFi(6000UL);
  connectUbidots();
  printHelp();
}

void loop() {
  esp_task_wdt_reset();
  pollGps();
  handleSerial();
  if (mqttClient.connected()) mqttClient.loop();
  if (millis() - lastDrainMs >= OFFLINE_DRAIN_INTERVAL_MS) { lastDrainMs = millis(); drainOfflineLog(2U); }

  const uint32_t now = millis();
  if (activeMode == MODE_REPLAY_HEAT || activeMode == MODE_REPLAY_FREEZE) {
    if (lastStepMs != 0 && now - lastStepMs < replayIntervalMs) return;
    lastStepMs = now;
    const NepalLogTagSample* arr = (activeMode == MODE_REPLAY_HEAT) ? NEPAL_HEAT_REPLAY_DATA : NEPAL_FREEZE_REPLAY_DATA;
    const uint16_t count = (activeMode == MODE_REPLAY_HEAT) ? NEPAL_HEAT_SAMPLE_COUNT : NEPAL_FREEZE_SAMPLE_COUNT;
    if (eng.seq >= count) { Serial.println("REPLAY_COMPLETE"); activeMode = MODE_IDLE; return; }
    const NepalLogTagSample& smp = arr[eng.seq];
    ingestBucket(smp.tempC, 600.0f);
    String payload = buildTelemetryJson(smp.tempC, NAN, (activeMode == MODE_REPLAY_HEAT) ? "NEPAL_HEAT_REPLAY" : "NEPAL_FREEZE_REPLAY");
    const char* st = publishOrBuffer(payload);
    Serial.printf("[%2lu/%u] %s | T=%.1fC | H=%.3f(s%u) F=%.3f(s%u) | %s | VVM=%.4f%% | %s | BUF=%lu\n",
                  (unsigned long)eng.seq, count, smp.timestamp, smp.tempC,
                  isnan(eng.heatScore) ? -1.0f : eng.heatScore, eng.heatStreak,
                  isnan(eng.freezeScore) ? -1.0f : eng.freezeScore, eng.freezeStreak,
                  anomalyName(eng.anomalyCode), eng.vvmConsumedPct, st, (unsigned long)offlineBufferedCount);
  } else if (activeMode == MODE_LIVE_SHT30) {
    if (lastStepMs != 0 && now - lastStepMs < LIVE_SAMPLE_INTERVAL_MS) return;
    lastStepMs = now;
    if (!sht30Ready) { Serial.println("[SHT30] Not detected on I2C 0x44"); return; }
    float t = sht30.readTemperature();
    float h = sht30.readHumidity();
    if (!isfinite(t) || !isfinite(h)) return;
    eng.accTempSum += t; eng.accHumSum += h; ++eng.accSamples;
    const uint32_t bucketMs = benchFastBucket ? 10000UL : 600000UL;
    if (now - eng.bucketStartMs >= bucketMs && eng.accSamples > 0) {
      float meanT = (float)(eng.accTempSum / eng.accSamples);
      float meanH = (float)(eng.accHumSum / eng.accSamples);
      eng.accTempSum = 0.0; eng.accHumSum = 0.0; eng.accSamples = 0; eng.bucketStartMs = now;
      ingestBucket(meanT, (float)(bucketMs / 1000UL));
      String payload = buildTelemetryJson(meanT, meanH, benchFastBucket ? "LIVE_SHT30_BENCH" : "LIVE_SHT30_FIELD");
      const char* st = publishOrBuffer(payload);
      Serial.printf("[LIVE B#%lu] T=%.2fC RH=%.1f%% | H=%.3f F=%.3f | %s | %s | BUF=%lu\n",
                    (unsigned long)eng.seq, meanT, meanH,
                    isnan(eng.heatScore) ? -1.0f : eng.heatScore,
                    isnan(eng.freezeScore) ? -1.0f : eng.freezeScore,
                    anomalyName(eng.anomalyCode), st, (unsigned long)offlineBufferedCount);
    }
  }
}
