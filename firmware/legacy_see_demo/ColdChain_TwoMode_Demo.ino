/*
  EDGE-AI COLD-CHAIN MONITOR — TWO-FILE ESP32 DEMONSTRATION
  REAL NEPAL HISTORICAL REPLAY + LITTLEFS OFFLINE BUFFER + UBIDOTS + 1-SIDE ESP32 PINOUT

  Put this .ino file and edge_ml_tree_v7.h in the SAME Arduino sketch folder.

  MODE 1: Real historical 10-minute vaccine-carrier excursion from the Nepal dataset
          (File: 1000821007HA3D, Phase 1b Round II, Harinagara/Madhyarasi,
           2019-05-04 13:38:58 to 18:28:58 UTC+05:45, rows 586-615, LogTag TRIX-8)
          + live on-device Decision Tree v7 inference (edge_ml_tree_v7.h)
          + physics time-to-breach & Arrhenius VVM7 heat-exposure proxy + GPS
  MODE 2: Live physical SHT30 room temperature/humidity monitoring + GPS
          (Publishes to the same unified 'temperature' and 'humidity' variables.)

  OFFLINE RESILIENCE (LittleFS):
  - If Wi-Fi or Ubidots disconnects, unsent JSON payloads are saved to
    /ubidots_offline.log (200 KB cap) and automatically uploaded in order
    when connectivity returns.

  SINGLE-SIDE ESP32 WIRING (USE_ONE_SIDE_LEFT_PINS = 1 — ALL 7 PINS ON LEFT SIDE):
    - SHT30-DIS: VCC -> 3V3 | GND -> GND | SDA -> GPIO 26 | SCL -> GPIO 25
    - NEO-6M GPS: VCC -> VIN (5V) | GND -> GND | TX -> GPIO 33 | RX -> GPIO 32

  SERIAL MONITOR: 115200 baud
    1 = replay real Nepal LogTag excursion (30 x 10-min readings)
    2 = live SHT30 room temperature/humidity monitoring
    F = toggle Mode 1 pace between FAST (3 s/point) and NORMAL (5 s/point)
    B = show LittleFS offline buffer status
    G = print live NEO-6M GPS status/diagnostics
    X = stop active mode
    H = help
*/

// ==================== EDIT THESE SETTINGS ====================
// Fill in your own 2.4 GHz Wi-Fi credentials and Ubidots token locally.
#define WIFI_SSID       "YOUR_WIFI_SSID"
#define WIFI_PASSWORD   "YOUR_WIFI_PASSWORD"
#define UBIDOTS_TOKEN   "YOUR_UBIDOTS_TOKEN"

// Keep this equal to the device label shown in your Ubidots device page.
#define UBIDOTS_DEVICE_LABEL "cold-chain-node-01"

// 1 = Single-side LEFT-COLUMN ESP32 wiring (3V3, GND, VIN, GPIO 25/26/32/33)
// 0 = Classic dual-side wiring (SDA=21, SCL=22, GPS RX=16, TX=17)
#define USE_ONE_SIDE_LEFT_PINS 1

// 1 = Clearly tagged indoor campus fallback when NEO-6M has no indoor lock.
#define ENABLE_DEMO_GPS_FALLBACK 1
#define DEMO_FALLBACK_LAT 12.921453
#define DEMO_FALLBACK_LNG 77.502726
// =============================================================

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <HardwareSerial.h>
#include <TinyGPSPlus.h>
#include <LittleFS.h>
#include "Adafruit_SHT31.h"
#include "edge_ml_tree_v7.h"  // Actual deployed Decision Tree v7.
#include <math.h>

#include "nepal_replay_dataset.h"  // 30 unmodified Nepal LogTag TRIX-8 field readings.

// ---------------- CONSTANTS & PINS ----------------
static const char* UBIDOTS_HOST = "industrial.api.ubidots.com";
static const uint16_t UBIDOTS_PORT = 8883;
static const char* DEVICE_LABEL = UBIDOTS_DEVICE_LABEL;
static const uint16_t MQTT_BUFFER_SIZE = 3072;

static const char* OFFLINE_LOG_PATH = "/ubidots_offline.log";
static const char* OFFLINE_TMP_PATH = "/ubidots_offline.tmp";
static const size_t OFFLINE_LOG_MAX_BYTES = 200000UL;

#if USE_ONE_SIDE_LEFT_PINS
// All 7 wires on the ESP32 LEFT column (3V3, GND, VIN, GPIO 25, 26, 32, 33)
static const uint8_t SHT30_SDA_PIN = 26;
static const uint8_t SHT30_SCL_PIN = 25;
static const int GPS_RX_PIN = 33;  // Connect to NEO-6M TX
static const int GPS_TX_PIN = 32;  // Connect to NEO-6M RX
#else
static const uint8_t SHT30_SDA_PIN = 21;
static const uint8_t SHT30_SCL_PIN = 22;
static const int GPS_RX_PIN = 16;  // Connect to NEO-6M TX
static const int GPS_TX_PIN = 17;  // Connect to NEO-6M RX
#endif

static const uint8_t SHT30_I2C_ADDRESS = 0x44;
static const uint32_t GPS_BAUD = 9600UL;
static const uint32_t GPS_FIX_FRESHNESS_MS = 120000UL;

static const uint32_t REPLAY_FAST_INTERVAL_MS = 3000UL;
static const uint32_t REPLAY_NORMAL_INTERVAL_MS = 5000UL;
static const uint32_t LIVE_SAMPLE_INTERVAL_MS = 2000UL;
static const uint32_t LIVE_CLOUD_INTERVAL_MS = 4000UL;
static const uint32_t MQTT_RETRY_INTERVAL_MS = 8000UL;
static const uint32_t OFFLINE_DRAIN_INTERVAL_MS = 2000UL;

// Arrhenius WHO VVM7 demo anchors (7 days @ 37 C, 45 days @ 25 C).
static const double VVM7_REF_T1_K = 310.15;
static const double VVM7_REF_T2_K = 298.15;
static const double VVM7_RATE_T1 = 100.0 / (7.0 * 86400.0);
static const double VVM7_RATE_T2 = 100.0 / (45.0 * 86400.0);

static const uint8_t ML_HISTORY_BUCKETS = 5U;
static const float ML_MAX_BUCKET_MEAN_C = 8.0f;
static const float ML_SCORE_THRESHOLD = 0.85f;
static const uint8_t ML_REQUIRED_POSITIVE_WINDOWS = 2U;

WiFiClientSecure secureClient;
PubSubClient mqttClient(secureClient);
Adafruit_SHT31 sht30 = Adafruit_SHT31();
HardwareSerial gpsSerial(2);
TinyGPSPlus gps;

uint8_t activeMode = 0;
bool sht30Ready = false;
bool littleFsReady = false;
uint32_t lastSampleMs = 0;
uint32_t lastCloudMs = 0;
uint32_t lastMqttAttemptMs = 0;
uint32_t lastDrainMs = 0;
uint32_t replayIntervalMs = REPLAY_FAST_INTERVAL_MS;
uint32_t offlineBufferedCount = 0;

// Live NEO-6M GPS state.
bool gpsFixValid = false;
double gpsLat = NAN;
double gpsLng = NAN;
uint32_t gpsSatellites = 0;
float gpsHdop = NAN;
uint32_t gpsLastFixMs = 0;

// Live-room state.
uint32_t liveSequence = 0;
uint32_t liveSensorFailures = 0;

// Mode 1 (Nepal replay) state.
uint16_t replayIndex = 0;
double replayVvmConsumedPct = 0.0;
float replayPredictedMinToBreach = 120.0f;
float replayRiskScore = 0.0f;
uint8_t replayAnomalyCode = 0;

// On-device Decision Tree v7 state.
float mlLastBucketMeans[ML_HISTORY_BUCKETS] = {0};
uint8_t mlAcceptedBucketCount = 0;
float mlTreeScore = NAN;
bool mlInferenceReady = false;
uint8_t mlPositiveStreak = 0;
uint32_t mlInferenceCount = 0;

// Forward declarations
bool cloudReady();
bool publishRawPayload(const String& payload);

// ---------------- LITTLEFS OFFLINE BUFFER ----------------
uint32_t countOfflineLines() {
  if (!littleFsReady || !LittleFS.exists(OFFLINE_LOG_PATH)) return 0;
  File f = LittleFS.open(OFFLINE_LOG_PATH, "r");
  if (!f) return 0;
  uint32_t n = 0;
  while (f.available()) {
    String line = f.readStringUntil('\n');
    if (line.length() > 2) ++n;
  }
  f.close();
  return n;
}

void trimOfflineLogIfNeeded() {
  if (!littleFsReady || !LittleFS.exists(OFFLINE_LOG_PATH)) return;
  File f = LittleFS.open(OFFLINE_LOG_PATH, "r");
  if (!f) return;
  const size_t sz = f.size();
  if (sz <= OFFLINE_LOG_MAX_BYTES) {
    f.close();
    return;
  }
  // Keep newest ~70% of bytes.
  const size_t skipBytes = (size_t)(sz * 0.30);
  f.seek(skipBytes);
  f.readStringUntil('\n');  // Align to next full line
  File tmp = LittleFS.open(OFFLINE_TMP_PATH, "w");
  if (tmp) {
    while (f.available()) {
      String line = f.readStringUntil('\n');
      if (line.length() > 2) tmp.println(line);
    }
    tmp.close();
    f.close();
    LittleFS.remove(OFFLINE_LOG_PATH);
    LittleFS.rename(OFFLINE_TMP_PATH, OFFLINE_LOG_PATH);
    offlineBufferedCount = countOfflineLines();
    Serial.printf("[LITTLEFS] Log trimmed to %lu buffered records\n", (unsigned long)offlineBufferedCount);
  } else {
    f.close();
  }
}

bool appendOfflinePayload(const String& payload) {
  if (!littleFsReady) return false;
  File f = LittleFS.open(OFFLINE_LOG_PATH, "a");
  if (!f) return false;
  const size_t written = f.println(payload);
  f.close();
  if (written > 0) {
    ++offlineBufferedCount;
    trimOfflineLogIfNeeded();
    return true;
  }
  return false;
}

void drainOfflineLog(uint8_t maxPerCall = 2U) {
  if (!littleFsReady || offlineBufferedCount == 0 || !LittleFS.exists(OFFLINE_LOG_PATH)) return;
  if (!cloudReady()) return;

  File src = LittleFS.open(OFFLINE_LOG_PATH, "r");
  if (!src) return;
  File dst = LittleFS.open(OFFLINE_TMP_PATH, "w");
  if (!dst) {
    src.close();
    return;
  }

  uint8_t sent = 0;
  uint32_t remaining = 0;
  bool keepRest = false;

  while (src.available()) {
    String line = src.readStringUntil('\n');
    line.trim();
    if (line.length() < 3) continue;

    if (!keepRest && sent < maxPerCall) {
      if (publishRawPayload(line)) {
        ++sent;
        continue;
      } else {
        keepRest = true;
      }
    }
    dst.println(line);
    ++remaining;
  }
  src.close();
  dst.close();

  LittleFS.remove(OFFLINE_LOG_PATH);
  if (remaining > 0) {
    LittleFS.rename(OFFLINE_TMP_PATH, OFFLINE_LOG_PATH);
  } else {
    LittleFS.remove(OFFLINE_TMP_PATH);
  }
  offlineBufferedCount = remaining;
  if (sent > 0) {
    Serial.printf("[LITTLEFS] Replayed %u buffered record(s) to Ubidots | remaining=%lu\n",
                  (unsigned)sent, (unsigned long)offlineBufferedCount);
  }
}

void printOfflineBufferStatus() {
  if (!littleFsReady) {
    Serial.println("[LITTLEFS] NOT_MOUNTED");
    return;
  }
  size_t bytes = 0;
  if (LittleFS.exists(OFFLINE_LOG_PATH)) {
    File f = LittleFS.open(OFFLINE_LOG_PATH, "r");
    if (f) { bytes = f.size(); f.close(); }
  }
  Serial.printf("[LITTLEFS] mounted=YES | buffered_records=%lu | file_bytes=%u / %u\n",
                (unsigned long)offlineBufferedCount, (unsigned)bytes, (unsigned)OFFLINE_LOG_MAX_BYTES);
}

// ---------------- NEO-6M GPS ----------------
void pollGps() {
  while (gpsSerial.available() > 0) {
    gps.encode((char)gpsSerial.read());
  }
  if (gps.satellites.isValid()) gpsSatellites = gps.satellites.value();
  if (gps.hdop.isValid()) gpsHdop = (float)gps.hdop.hdop();
  if (gps.location.isValid() && gps.location.isUpdated()) {
    const double lat = gps.location.lat();
    const double lng = gps.location.lng();
    if (isfinite(lat) && isfinite(lng) && !(lat == 0.0 && lng == 0.0)) {
      gpsLat = lat;
      gpsLng = lng;
      gpsFixValid = true;
      gpsLastFixMs = millis();
    }
  }
}

bool hasFreshGpsFix() {
  return gpsFixValid && isfinite(gpsLat) && isfinite(gpsLng) &&
         ((uint32_t)(millis() - gpsLastFixMs) <= GPS_FIX_FRESHNESS_MS);
}

void printGpsStatus() {
  pollGps();
  const bool fresh = hasFreshGpsFix();
  const uint32_t chars = gps.charsProcessed();
  Serial.printf("[GPS] fresh_fix=%s | chars=%lu | sats=%lu | ",
                fresh ? "YES" : "NO", (unsigned long)chars, (unsigned long)gpsSatellites);
  if (fresh) {
    Serial.printf("lat=%.6f | lng=%.6f | hdop=%.2f | age_s=%.1f\n",
                  gpsLat, gpsLng, isfinite(gpsHdop) ? gpsHdop : -1.0f,
                  (millis() - gpsLastFixMs) / 1000.0f);
  } else if (chars == 0) {
    Serial.printf("NO_NMEA_BYTES (check NEO-6M power, 9600 baud, TX->GPIO%d / RX->GPIO%d)\n",
                  GPS_RX_PIN, GPS_TX_PIN);
  } else {
#if ENABLE_DEMO_GPS_FALLBACK
    Serial.printf("NMEA_OK_NO_INDOOR_LOCK | fallback=%.6f,%.6f (DEMO_FALLBACK_INDOOR_NO_LOCK)\n",
                  (double)DEMO_FALLBACK_LAT, (double)DEMO_FALLBACK_LNG);
#else
    Serial.println("NMEA_OK_NO_SATELLITE_LOCK");
#endif
  }
}

void appendGpsJson(String& json, const char* mode) {
  const bool fresh = hasFreshGpsFix();
  if (fresh) {
    json += ",\"gps_valid\":{\"value\":1,\"context\":{\"data_origin\":\"NEO6M_GPS_RECEIVER\",\"mode\":\"" + String(mode) + "\"}}";
    json += ",\"gps_satellites\":{\"value\":" + String((unsigned long)gpsSatellites) +
            ",\"context\":{\"data_origin\":\"NEO6M_GPS_RECEIVER\",\"mode\":\"" + String(mode) + "\"}}";
    json += ",\"position\":{\"value\":1,\"context\":{\"lat\":" + String(gpsLat, 6U) +
            ",\"lng\":" + String(gpsLng, 6U) +
            ",\"satellites\":" + String((unsigned long)gpsSatellites) +
            ",\"data_origin\":\"NEO6M_GPS_RECEIVER\",\"mode\":\"" + String(mode) + "\"}}";
  } else {
#if ENABLE_DEMO_GPS_FALLBACK
    json += ",\"gps_valid\":{\"value\":1,\"context\":{\"data_origin\":\"DEMO_FALLBACK_INDOOR_NO_LOCK\",\"mode\":\"" + String(mode) + "\"}}";
    json += ",\"gps_satellites\":{\"value\":0,\"context\":{\"data_origin\":\"NEO6M_GPS_RECEIVER\",\"mode\":\"" + String(mode) + "\"}}";
    json += ",\"position\":{\"value\":1,\"context\":{\"lat\":" + String((double)DEMO_FALLBACK_LAT, 6U) +
            ",\"lng\":" + String((double)DEMO_FALLBACK_LNG, 6U) +
            ",\"satellites\":0,\"data_origin\":\"DEMO_FALLBACK_INDOOR_NO_LOCK\",\"mode\":\"" + String(mode) + "\"}}";
#else
    json += ",\"gps_valid\":{\"value\":0,\"context\":{\"data_origin\":\"NEO6M_GPS_RECEIVER\",\"mode\":\"" + String(mode) + "\"}}";
    json += ",\"gps_satellites\":{\"value\":" + String((unsigned long)gpsSatellites) +
            ",\"context\":{\"data_origin\":\"NEO6M_GPS_RECEIVER\",\"mode\":\"" + String(mode) + "\"}}";
#endif
  }
}

// ---------------- NETWORK + UBIDOTS ----------------
bool credentialsConfigured() {
  return String(WIFI_SSID).length() > 0 &&
         String(WIFI_PASSWORD).length() > 0 &&
         String(UBIDOTS_TOKEN).length() > 10 &&
         String(WIFI_SSID) != "YOUR_WIFI_SSID" &&
         String(WIFI_PASSWORD) != "YOUR_WIFI_PASSWORD" &&
         String(UBIDOTS_TOKEN) != "YOUR_UBIDOTS_TOKEN";
}

bool connectWiFi(uint32_t timeoutMs = 10000UL) {
  if (WiFi.status() == WL_CONNECTED) return true;
  if (!credentialsConfigured()) return false;

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("WIFI=CONNECTING");
  const uint32_t started = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - started) < timeoutMs) {
    pollGps();
    delay(250);
    Serial.print('.');
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print(" CONNECTED IP=");
    Serial.println(WiFi.localIP());
    return true;
  }
  Serial.println(" OFFLINE (buffering to LittleFS)");
  return false;
}

bool connectUbidots() {
  if (mqttClient.connected()) return true;
  if (!connectWiFi()) return false;

  secureClient.setInsecure();  // Classroom demo only.
  mqttClient.setServer(UBIDOTS_HOST, UBIDOTS_PORT);
  mqttClient.setBufferSize(MQTT_BUFFER_SIZE);
  mqttClient.setKeepAlive(30);
  mqttClient.setSocketTimeout(4);

  Serial.print("UBIDOTS=CONNECTING");
  const bool ok = mqttClient.connect("cold-chain-nepal-replay-esp32", UBIDOTS_TOKEN, "");
  if (ok) Serial.println(" CONNECTED_TLS");
  else Serial.printf(" FAILED state=%d\n", mqttClient.state());
  return ok;
}

bool cloudReady() {
  if (mqttClient.connected()) return true;
  if ((uint32_t)(millis() - lastMqttAttemptMs) < MQTT_RETRY_INTERVAL_MS) return false;
  lastMqttAttemptMs = millis();
  return connectUbidots();
}

String dotJson(float value, const char* origin, const char* mode,
               const char* detail = nullptr, unsigned int decimals = 2) {
  String out = "{\"value\":" + String(value, (unsigned int)decimals) +
    ",\"context\":{\"data_origin\":\"" + origin +
    "\",\"mode\":\"" + mode + "\"";
  if (detail != nullptr) out += ",\"detail\":\"" + String(detail) + "\"";
  out += "}}";
  return out;
}

bool publishRawPayload(const String& payload) {
  if (!mqttClient.connected()) return false;
  const String topic = String("/v1.6/devices/") + DEVICE_LABEL;
  const bool queued = mqttClient.publish(topic.c_str(), payload.c_str());
  mqttClient.loop();
  return queued;
}

// Publishes live if connected; otherwise buffers to LittleFS for automatic replay.
const char* publishOrBuffer(const String& payload) {
  if (cloudReady()) {
    if (offlineBufferedCount > 0) drainOfflineLog(1U);
    if (publishRawPayload(payload)) return "MQTT_QUEUED";
  }
  if (appendOfflinePayload(payload)) return "BUFFERED_LITTLEFS";
  return "DROPPED";
}

const char* publishLiveRoom(float temperature, float humidity, uint32_t sequence) {
  const char* mode = "LIVE_ROOM_TEST";
  String json;
  json.reserve(1024);
  json = "{";
  // Unified 'temperature' and 'humidity' variables (provenance preserved in context).
  json += "\"temperature\":" + dotJson(temperature, "SHT30_PHYSICAL_SENSOR", mode, "measured_by_SHT30");
  json += ",\"humidity\":" + dotJson(humidity, "SHT30_PHYSICAL_SENSOR", mode, "measured_by_SHT30");
  json += ",\"sequence\":" + dotJson((float)sequence, "SHT30_PHYSICAL_SENSOR", mode, "live_sht30_seq", 0U);
  appendGpsJson(json, mode);
  json += "}";
  return publishOrBuffer(json);
}

const char* publishNepalSample(const NepalLogTagSample& sample, uint16_t stepNum) {
  const char* origin = "NEPAL_LOGTAG_TRIX8_MENDELEY_10_17632_J277DVS69G_1";
  const char* mode = "HISTORICAL_NEPAL_REPLAY";
  String json;
  json.reserve(2560);
  json = "{";
  json += "\"temperature\":" + dotJson(sample.tempC, origin, mode, sample.timestamp, 2U);
  json += ",\"risk_score\":" + dotJson(replayRiskScore, origin, mode, "heuristic_0_to_100", 1U);
  json += ",\"predicted_min_to_breach\":" + dotJson(replayPredictedMinToBreach, origin, mode, "physics_warming_rate_estimate", 1U);
  json += ",\"vaccine_life_consumed_pct\":" + dotJson((float)replayVvmConsumedPct, origin, mode, "arrhenius_vvm7_proxy_pct", 4U);
  json += ",\"anomaly_type\":" + dotJson((float)replayAnomalyCode, origin, mode, replayAnomalyCode ? "HEAT_BREACH_GE_8C" : "NORMAL", 0U);
  json += ",\"sequence\":" + dotJson((float)stepNum, origin, mode, sample.timestamp, 0U);
  json += ",\"ml_ready_buckets\":" + dotJson((float)mlAcceptedBucketCount, origin, mode, "accepted_10_minute_buckets", 0U);
  json += ",\"ml_ready\":" + dotJson(mlInferenceReady ? 1.0f : 0.0f, origin, mode, "tree_v7_ready", 0U);
  if (mlInferenceReady && isfinite(mlTreeScore)) {
    json += ",\"decision_tree_score\":" + dotJson(mlTreeScore, origin, mode, "actual_v7_tree_score_uncalibrated", 4U);
  }
  appendGpsJson(json, mode);
  json += "}";
  return publishOrBuffer(json);
}

// ---------------- PHYSICS + DECISION TREE V7 ----------------
void resetReplayState() {
  for (uint8_t i = 0; i < ML_HISTORY_BUCKETS; ++i) mlLastBucketMeans[i] = 0.0f;
  mlAcceptedBucketCount = 0;
  mlTreeScore = NAN;
  mlInferenceReady = false;
  mlPositiveStreak = 0;
  mlInferenceCount = 0;
  replayVvmConsumedPct = 0.0;
  replayPredictedMinToBreach = 120.0f;
  replayRiskScore = 0.0f;
  replayAnomalyCode = 0;
}

void runDecisionTreeInference() {
  if (mlAcceptedBucketCount < ML_HISTORY_BUCKETS) {
    mlInferenceReady = false;
    mlTreeScore = NAN;
    return;
  }

  float mean = 0.0f;
  for (uint8_t i = 0; i < ML_HISTORY_BUCKETS; ++i) mean += mlLastBucketMeans[i];
  mean /= (float)ML_HISTORY_BUCKETS;

  float variance = 0.0f;
  for (uint8_t i = 0; i < ML_HISTORY_BUCKETS; ++i) {
    const float diff = mlLastBucketMeans[i] - mean;
    variance += diff * diff;
  }
  const float stddev = sqrtf(variance / (float)ML_HISTORY_BUCKETS);
  const float slope = (mlLastBucketMeans[4] - mlLastBucketMeans[0]) / 40.0f;
  const float delta10 = mlLastBucketMeans[4] - mlLastBucketMeans[3];
  const float delta20 = mlLastBucketMeans[4] - mlLastBucketMeans[2];
  float risingFraction = 0.0f;
  for (uint8_t i = 1; i < ML_HISTORY_BUCKETS; ++i) {
    if (mlLastBucketMeans[i] > mlLastBucketMeans[i - 1]) risingFraction += 1.0f;
  }
  risingFraction /= 4.0f;
  const float countAbove6 =
    (mlLastBucketMeans[0] > 6.0f ? 1.0f : 0.0f) +
    (mlLastBucketMeans[1] > 6.0f ? 1.0f : 0.0f) +
    (mlLastBucketMeans[2] > 6.0f ? 1.0f : 0.0f) +
    (mlLastBucketMeans[3] > 6.0f ? 1.0f : 0.0f) +
    (mlLastBucketMeans[4] > 6.0f ? 1.0f : 0.0f);

  const float features[10] = {
    mlLastBucketMeans[4], mean, stddev, slope, delta10, delta20,
    risingFraction, 8.0f - mlLastBucketMeans[4], countAbove6, slope - delta20 / 20.0f
  };

  mlTreeScore = edge_ml_breach_probability_v7(features);
  mlInferenceReady = true;
  ++mlInferenceCount;
  if (mlTreeScore >= ML_SCORE_THRESHOLD) ++mlPositiveStreak;
  else mlPositiveStreak = 0;
}

void processNepalBucket(uint16_t idx, float tempC) {
  const double tempK = (double)tempC + 273.15;
  const double eaOverR = log(VVM7_RATE_T1 / VVM7_RATE_T2) / ((1.0 / VVM7_REF_T2_K) - (1.0 / VVM7_REF_T1_K));
  const double ratePerSec = VVM7_RATE_T2 * exp(eaOverR * ((1.0 / VVM7_REF_T2_K) - (1.0 / tempK)));
  replayVvmConsumedPct += ratePerSec * 600.0;
  if (replayVvmConsumedPct > 100.0) replayVvmConsumedPct = 100.0;

  replayAnomalyCode = (tempC >= ML_MAX_BUCKET_MEAN_C) ? 1 : 0;
  if (tempC >= ML_MAX_BUCKET_MEAN_C) {
    replayPredictedMinToBreach = 0.0f;
  } else if (idx >= 2) {
    const float dTemp = tempC - NEPAL_REPLAY_DATA[idx - 2].tempC;
    const float rateCPerMin = dTemp / 20.0f;
    if (rateCPerMin > 0.002f) {
      float mins = (8.0f - tempC) / rateCPerMin;
      if (mins < 0.0f) mins = 0.0f;
      if (mins > 120.0f) mins = 120.0f;
      replayPredictedMinToBreach = mins;
    } else {
      replayPredictedMinToBreach = 120.0f;
    }
  } else {
    replayPredictedMinToBreach = 120.0f;
  }

  if (tempC >= ML_MAX_BUCKET_MEAN_C) {
    mlAcceptedBucketCount = 0;
    mlTreeScore = NAN;
    mlInferenceReady = false;
    mlPositiveStreak = 0;
  } else {
    if (mlAcceptedBucketCount < ML_HISTORY_BUCKETS) {
      mlLastBucketMeans[mlAcceptedBucketCount++] = tempC;
    } else {
      for (uint8_t i = 0; i < ML_HISTORY_BUCKETS - 1; ++i) mlLastBucketMeans[i] = mlLastBucketMeans[i + 1];
      mlLastBucketMeans[ML_HISTORY_BUCKETS - 1] = tempC;
    }
    if (mlAcceptedBucketCount >= ML_HISTORY_BUCKETS) runDecisionTreeInference();
    else { mlInferenceReady = false; mlTreeScore = NAN; }
  }

  if (tempC >= ML_MAX_BUCKET_MEAN_C) {
    replayRiskScore = fminf(100.0f, 80.0f + (tempC - 8.0f) * 10.0f);
  } else {
    float tempNorm = fmaxf(0.0f, (tempC - 2.0f) / 6.0f);
    float baseRisk = tempNorm * 55.0f;
    if (mlPositiveStreak >= ML_REQUIRED_POSITIVE_WINDOWS) baseRisk += 25.0f;
    else if (mlInferenceReady && isfinite(mlTreeScore) && mlTreeScore >= ML_SCORE_THRESHOLD) baseRisk += 12.0f;
    replayRiskScore = fminf(100.0f, baseRisk);
  }
}

// ---------------- SERIAL USER INTERFACE ----------------
void printHelp() {
  Serial.println();
  Serial.println("COMMANDS:");
  Serial.printf("  1 = replay real Nepal LogTag excursion (30 x 10-min readings, pace=%lu ms)\n",
                (unsigned long)replayIntervalMs);
  Serial.println("  2 = live SHT30 room monitoring (publishes to unified 'temperature' & 'humidity')");
  Serial.println("  F = toggle Mode 1 pace between FAST (3 s) and NORMAL (5 s)");
  Serial.println("  B = print LittleFS offline buffer status");
  Serial.println("  G = print live NEO-6M GPS status/diagnostics");
  Serial.println("  X = stop active mode");
  Serial.println("  H = show help");
  Serial.println();
}

void stopMode() {
  activeMode = 0;
  Serial.println("MODE=STOPPED");
}

void toggleReplaySpeed() {
  replayIntervalMs = (replayIntervalMs == REPLAY_FAST_INTERVAL_MS)
                       ? REPLAY_NORMAL_INTERVAL_MS : REPLAY_FAST_INTERVAL_MS;
  Serial.printf("REPLAY_PACE=%lu ms/point\n", (unsigned long)replayIntervalMs);
}

void startNepalReplayMode() {
  replayIndex = 0;
  resetReplayState();
  activeMode = 1;
  lastSampleMs = millis() - replayIntervalMs;
  Serial.println("MODE=HISTORICAL_NEPAL_REPLAY | FILE=1000821007HA3D | LittleFS offline buffering ENABLED");
}

void runNepalReplayStep() {
  const uint32_t now = millis();
  if ((uint32_t)(now - lastSampleMs) < replayIntervalMs) return;
  lastSampleMs = now;

  if (replayIndex >= NEPAL_SAMPLE_COUNT) {
    Serial.println("NEPAL_REPLAY_COMPLETE | send 1 to replay, 2 for live SHT30, or B for LittleFS buffer");
    stopMode();
    return;
  }

  const uint16_t idx = replayIndex++;
  const NepalLogTagSample& sample = NEPAL_REPLAY_DATA[idx];
  processNepalBucket(idx, sample.tempC);
  const char* cloudStatus = publishNepalSample(sample, idx + 1);

  Serial.printf("[%2u/%2u] %s | T=%.1fC | risk=%.1f | breach=%.1fm | vvm=%.4f%% | ",
                (unsigned)(idx + 1), (unsigned)NEPAL_SAMPLE_COUNT,
                sample.timestamp, sample.tempC, replayRiskScore,
                replayPredictedMinToBreach, replayVvmConsumedPct);
  if (replayAnomalyCode == 1) {
    Serial.print("STATUS=HEAT_BREACH(>=8C)");
  } else if (!mlInferenceReady) {
    Serial.printf("ML_BUCKETS=%u/5 | TREE=WARMUP", (unsigned)mlAcceptedBucketCount);
  } else {
    Serial.printf("TREE=v7 score=%.4f | streak=%u", mlTreeScore, (unsigned)mlPositiveStreak);
  }
  Serial.printf(" | CLOUD=%s | BUF=%lu\n", cloudStatus, (unsigned long)offlineBufferedCount);
}

void startLiveRoomMode() {
  if (!sht30Ready) {
    Wire.begin(SHT30_SDA_PIN, SHT30_SCL_PIN);
    sht30Ready = sht30.begin(SHT30_I2C_ADDRESS);
  }
  if (!sht30Ready) {
    Serial.printf("ERROR=SHT30_NOT_FOUND; check 3V3/GND/SDA=GPIO%u/SCL=GPIO%u (0x44)\n",
                  (unsigned)SHT30_SDA_PIN, (unsigned)SHT30_SCL_PIN);
    return;
  }
  activeMode = 2;
  liveSequence = 0;
  liveSensorFailures = 0;
  lastSampleMs = millis() - LIVE_SAMPLE_INTERVAL_MS;
  lastCloudMs = millis() - LIVE_CLOUD_INTERVAL_MS;
  Serial.println("MODE=LIVE_ROOM_SENSOR | publishing to unified 'temperature' & 'humidity' (LittleFS enabled)");
}

void runLiveRoomStep() {
  const uint32_t now = millis();
  if ((uint32_t)(now - lastSampleMs) < LIVE_SAMPLE_INTERVAL_MS) return;
  lastSampleMs = now;
  ++liveSequence;

  const float temperature = sht30.readTemperature();
  const float humidity = sht30.readHumidity();
  if (!isfinite(temperature) || !isfinite(humidity) || humidity < 0.0f || humidity > 100.0f) {
    ++liveSensorFailures;
    Serial.printf("SRC=SHT30 | sample=%lu | READ=FAILED | failures=%lu\n",
                  (unsigned long)liveSequence, (unsigned long)liveSensorFailures);
    return;
  }

  const bool cloudDue = (uint32_t)(now - lastCloudMs) >= LIVE_CLOUD_INTERVAL_MS;
  const char* cloudStatus = "NOT_DUE";
  if (cloudDue) {
    lastCloudMs = now;
    cloudStatus = publishLiveRoom(temperature, humidity, liveSequence);
  }
  Serial.printf("SRC=SHT30 | sample=%lu | T=%.2fC | RH=%.2f%% | CLOUD=%s | BUF=%lu\n",
                (unsigned long)liveSequence, temperature, humidity,
                cloudStatus, (unsigned long)offlineBufferedCount);
}

void handleSerialCommands() {
  while (Serial.available() > 0) {
    char command = (char)Serial.read();
    if (command == '\r' || command == '\n' || command == ' ') continue;
    if (command >= 'a' && command <= 'z') command -= 32;
    switch (command) {
      case '1': startNepalReplayMode(); break;
      case '2': startLiveRoomMode(); break;
      case 'F': toggleReplaySpeed(); break;
      case 'B': printOfflineBufferStatus(); break;
      case 'G': printGpsStatus(); break;
      case 'X': stopMode(); break;
      case 'H': printHelp(); break;
      default: Serial.printf("Unknown command '%c'. Send H for help.\n", command); break;
    }
  }
}

// ---------------- ARDUINO SETUP/LOOP ----------------
void setup() {
  Serial.begin(115200);
  delay(500);

  littleFsReady = LittleFS.begin(true);
  offlineBufferedCount = countOfflineLines();

  Wire.begin(SHT30_SDA_PIN, SHT30_SCL_PIN);
  sht30Ready = sht30.begin(SHT30_I2C_ADDRESS);
  gpsSerial.begin(GPS_BAUD, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);

  Serial.println();
  Serial.println("============================================================");
  Serial.println("EDGE-AI COLD-CHAIN MONITOR — UBIDOTS + LITTLEFS + 1-SIDE PINS");
  Serial.printf("SHT30=%s (SDA=%u, SCL=%u) | NEO-6M UART2 (RX=%d, TX=%d)\n",
                sht30Ready ? "DETECTED" : "NOT_DETECTED",
                (unsigned)SHT30_SDA_PIN, (unsigned)SHT30_SCL_PIN, GPS_RX_PIN, GPS_TX_PIN);
  Serial.printf("LittleFS=%s | buffered_records=%lu | Ubidots=%s\n",
                littleFsReady ? "MOUNTED" : "FAILED",
                (unsigned long)offlineBufferedCount, DEVICE_LABEL);
  Serial.println("============================================================");

  if (!credentialsConfigured()) {
    Serial.println("Edit WIFI_SSID, WIFI_PASSWORD and UBIDOTS_TOKEN at top of .ino.");
  } else {
    connectWiFi();
  }
  printGpsStatus();
  printHelp();
}

void loop() {
  pollGps();
  handleSerialCommands();
  if (mqttClient.connected()) mqttClient.loop();

  // Automatically replay any LittleFS-buffered records when back online.
  if (offlineBufferedCount > 0 && (uint32_t)(millis() - lastDrainMs) >= OFFLINE_DRAIN_INTERVAL_MS) {
    lastDrainMs = millis();
    drainOfflineLog(2U);
  }

  if (activeMode == 1) runNepalReplayStep();
  else if (activeMode == 2) runLiveRoomStep();
  delay(2);
}
