/*
 * Telemetry-only rocket transmitter. No actuation or control outputs.
 * Board: NodeMCU ESP8266. See ../../docs/WIRING.md before wiring.
 * Libraries: LoRa, TinyGPSPlus, Adafruit BMP280, Adafruit MPU6050.
 */
#include <SPI.h>
#include <Wire.h>
#include <SoftwareSerial.h>
#include <LoRa.h>
#include <TinyGPSPlus.h>
#include <Adafruit_BMP280.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

static const long RF_FREQUENCY_HZ = 433920000L; // Ra-02 band; verify WPC/type approval before RF use.
static const int RF_TX_POWER_DBM = 2;           // Conducted setting, not ERP.
static const long REPORT_INTERVAL_MS = 1000;
static const float SEA_LEVEL_HPA = 1013.25f;
static const uint32_t DUTY_WINDOW_MS = 60000;
static const uint32_t DUTY_BUDGET_MS = 6000; // 10% software guardrail only; see RF_COMPLIANCE.md.

// NodeMCU aliases: SPI D5/D6/D7, I2C D1/D2, GPS RX D4, LoRa NSS D8, RESET D0.
static const uint8_t PIN_LORA_CS = D8;
static const uint8_t PIN_LORA_RST = D0;
static const int PIN_LORA_DIO0 = -1; // Polling mode avoids consuming a boot-strap pin.
static const uint8_t PIN_GPS_RX = D4;

SoftwareSerial gpsSerial(PIN_GPS_RX, -1); // Receive only; GPS RX wire is intentionally unused.
TinyGPSPlus gps;
Adafruit_BMP280 bmp;
Adafruit_MPU6050 mpu;
bool bmpReady = false;
bool mpuReady = false;
uint32_t seqNo = 0;
uint32_t lastReport = 0;
uint32_t dutyWindowStart = 0;
uint32_t dutyUsedMs = 0;
float rollDeg = 0, pitchDeg = 0, yawDeg = 0;
float gyroZBias = 0;
uint32_t lastImuMs = 0;

static void printFloatOrNull(char *dst, size_t size, double value, bool valid, uint8_t decimals) {
  if (!valid || !isfinite(value)) snprintf(dst, size, "null");
  else snprintf(dst, size, "%.*f", decimals, value);
}

// Approximate LoRa airtime (ms), used to avoid exceeding a conservative rolling budget.
static uint32_t estimateAirtimeMs(size_t bytes) {
  const int sf = 7, cr = 1; // coding rate 4/5; sync/header/CRC settings match below
  const double bw = 125000.0;
  const double ts = (double)(1UL << sf) / bw;
  const double de = 0, ih = 0, crc = 1;
  const double numerator = 8.0 * bytes - 4.0 * sf + 28.0 + 16.0 * crc - 20.0 * ih;
  const double denominator = 4.0 * (sf - 2.0 * de);
  const double payloadSymbols = 8.0 + max(0.0, ceil(numerator / denominator) * (cr + 4));
  const double seconds = (8.0 + 4.25 + payloadSymbols) * ts;
  return (uint32_t)ceil(seconds * 1000.0);
}

static bool mayTransmit(uint32_t airtimeMs, uint32_t now) {
  if (now - dutyWindowStart >= DUTY_WINDOW_MS) {
    dutyWindowStart = now;
    dutyUsedMs = 0;
  }
  if (dutyUsedMs + airtimeMs > DUTY_BUDGET_MS) return false;
  dutyUsedMs += airtimeMs;
  return true;
}

static void updateImu(uint32_t now) {
  if (!mpuReady) return;
  sensors_event_t a, g, t;
  mpu.getEvent(&a, &g, &t);
  float ax = a.acceleration.x, ay = a.acceleration.y, az = a.acceleration.z;
  float accelRoll = atan2f(ay, az) * 57.2957795f;
  float accelPitch = atan2f(-ax, sqrtf(ay * ay + az * az)) * 57.2957795f;
  if (lastImuMs == 0) { rollDeg = accelRoll; pitchDeg = accelPitch; lastImuMs = now; }
  float dt = (now - lastImuMs) / 1000.0f;
  if (dt < 0 || dt > 0.5f) dt = 0;
  rollDeg = 0.98f * (rollDeg + g.gyro.x * 57.2957795f * dt) + 0.02f * accelRoll;
  pitchDeg = 0.98f * (pitchDeg + g.gyro.y * 57.2957795f * dt) + 0.02f * accelPitch;
  yawDeg += (g.gyro.z - gyroZBias) * 57.2957795f * dt;
  if (yawDeg > 180) yawDeg -= 360;
  if (yawDeg < -180) yawDeg += 360;
  lastImuMs = now;
}

void setup() {
  Serial.begin(115200);
  gpsSerial.begin(9600);
  Wire.begin(D1, D2);
  pinMode(PIN_LORA_CS, OUTPUT);
  digitalWrite(PIN_LORA_CS, HIGH);
  LoRa.setPins(PIN_LORA_CS, PIN_LORA_RST, PIN_LORA_DIO0);

  bmpReady = bmp.begin(0x76) || bmp.begin(0x77);
  mpuReady = mpu.begin(0x68, &Wire) || mpu.begin(0x69, &Wire);
  if (mpuReady) {
    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setGyroRange(MPU6050_RANGE_500_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  }
  if (!LoRa.begin(RF_FREQUENCY_HZ)) {
    Serial.println(F("{\"type\":\"status\",\"ok\":false,\"error\":\"lora_init\"}"));
    while (true) delay(1000);
  }
  LoRa.setTxPower(RF_TX_POWER_DBM);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setSpreadingFactor(7);
  LoRa.setCodingRate4(5);
  LoRa.enableCrc();
  Serial.println(F("{\"type\":\"status\",\"ok\":true,\"role\":\"transmitter\"}"));
}

void loop() {
  while (gpsSerial.available()) gps.encode(gpsSerial.read());
  uint32_t now = millis();
  updateImu(now);
  if (now - lastReport < REPORT_INTERVAL_MS) { yield(); return; }
  lastReport = now;

  char lat[24], lon[24], altGps[24], speed[24], course[24];
  char altBaro[24], pressure[24], temp[24], roll[24], pitch[24], yaw[24];
  bool fix = gps.location.isValid() && gps.location.age() < 5000;
  printFloatOrNull(lat, sizeof(lat), gps.location.lat(), fix, 6);
  printFloatOrNull(lon, sizeof(lon), gps.location.lng(), fix, 6);
  printFloatOrNull(altGps, sizeof(altGps), gps.altitude.meters(), fix && gps.altitude.isValid(), 2);
  printFloatOrNull(speed, sizeof(speed), gps.speed.kmph(), fix && gps.speed.isValid(), 2);
  printFloatOrNull(course, sizeof(course), gps.course.deg(), fix && gps.course.isValid(), 2);
  printFloatOrNull(altBaro, sizeof(altBaro), bmp.readAltitude(SEA_LEVEL_HPA), bmpReady, 2);
  printFloatOrNull(pressure, sizeof(pressure), bmp.readPressure() / 100.0, bmpReady, 2);
  printFloatOrNull(temp, sizeof(temp), bmp.readTemperature(), bmpReady, 2);
  printFloatOrNull(roll, sizeof(roll), rollDeg, mpuReady, 2);
  printFloatOrNull(pitch, sizeof(pitch), pitchDeg, mpuReady, 2);
  printFloatOrNull(yaw, sizeof(yaw), yawDeg, mpuReady, 2);

  char packet[320];
  int n = snprintf(packet, sizeof(packet),
    "{\"type\":\"telemetry\",\"seq\":%lu,\"ms\":%lu,\"gpsFix\":%s,\"lat\":%s,\"lon\":%s,\"gpsAltM\":%s,\"speedKmph\":%s,\"courseDeg\":%s,\"altitudeM\":%s,\"pressureHpa\":%s,\"temperatureC\":%s,\"rollDeg\":%s,\"pitchDeg\":%s,\"yawDeg\":%s}",
    (unsigned long)seqNo++, (unsigned long)now, fix ? "true" : "false", lat, lon, altGps, speed, course, altBaro, pressure, temp, roll, pitch, yaw);
  if (n <= 0 || n >= (int)sizeof(packet)) return;

  uint32_t airtime = estimateAirtimeMs((size_t)n);
  if (!mayTransmit(airtime, now)) {
    Serial.println(F("{\"type\":\"status\",\"ok\":true,\"event\":\"duty_budget_skip\"}"));
    return;
  }
  LoRa.beginPacket();
  LoRa.write((const uint8_t *)packet, (size_t)n);
  LoRa.endPacket();
  Serial.println(packet); // USB diagnostics only; ground dashboard connects to receiver.
}
