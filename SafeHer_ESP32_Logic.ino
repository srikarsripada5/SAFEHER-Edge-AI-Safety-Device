/*
  SafeHer v0.2 - ESP32 Fall & Panic Detector (Non-Blocking + BPM + GPS Template)
  ------------------------------------------------------------------------------
  Key upgrades over v0.1:
  1. Non-blocking millis() loop (no delay(50) stalling sensor sampling).
  2. Basic peak-detection BPM estimation + rolling baseline delta
     (replaces raw analogRead > 2500 noise check).
  3. GPS Google Maps link support in SOS SMS (graceful fallback message if
     no GPS fix is available yet).
  4. Cleaner configurable constants for easier field calibration & TinyML migration.

  Note: v0.3 roadmap replaces threshold logic with an Edge Impulse / TinyML
  model trained on labeled motion + PPG datasets.
*/

#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// --- Hardware Serial for SIM800L (UART2) ---
#define SIM800_RX_PIN 16  // Connect to SIM800L TX
#define SIM800_TX_PIN 17  // Connect to SIM800L RX
HardwareSerial sim800(2);

// --- Optional GPS Config (Set HAS_GPS to true once NEO-6M is wired) ---
// If wired, connect GPS TX to ESP32 Serial1 RX pin below and parse NMEA sentences.
const bool HAS_GPS = false;
String lastGpsLat = "";   // e.g., "12.8230"
String lastGpsLng = "";   // e.g., "80.0444"

// --- Phone Number Config ---
// Replace with emergency contact number (include country code, e.g., +91...)
const char* DEST_PHONE = "+91XXXXXXXXXX";

// --- Hardware Pins ---
#define VIB_MOTOR_PIN    12
#define PULSE_SENSOR_PIN 34

Adafruit_MPU6050 mpu;

// --- Motion & Alert Thresholds ---
const float FALL_THRESHOLD_MS2 = 25.0f;          // High-force impact threshold (m/s^2)
const unsigned long COOLDOWN_PERIOD_MS = 30000;  // 30s cooldown to prevent SMS spam
const unsigned long SAMPLE_INTERVAL_MS = 20;     // 50 Hz sampling (non-blocking)

// --- BPM Estimation Parameters (Peak Detection) ---
const int PULSE_PEAK_THRESHOLD = 2200;           // Calibrate to your sensor's resting midpoint
const unsigned long MIN_BEAT_INTERVAL_MS = 300;  // Max ~200 BPM
const unsigned long MAX_BEAT_INTERVAL_MS = 1800; // Min ~33 BPM
const float BPM_SPIKE_DELTA = 20.0f;             // BPM jump above rolling baseline
const float FALLBACK_STRESS_BPM = 110.0f;        // Absolute stress BPM threshold

// --- Runtime State ---
unsigned long lastSampleTime = 0;
unsigned long lastAlertTime = 0;
unsigned long lastBeatTime = 0;
bool pulseAboveThreshold = false;

float currentBpm = 75.0f;
float baselineBpm = 75.0f;
bool hasValidBpm = false;

// Non-blocking haptic buzz state
bool buzzActive = false;
unsigned long buzzEndTime = 0;

void setup() {
  Serial.begin(115200);
  sim800.begin(9600, SERIAL_8N1, SIM800_RX_PIN, SIM800_TX_PIN);

  pinMode(VIB_MOTOR_PIN, OUTPUT);
  digitalWrite(VIB_MOTOR_PIN, LOW);

  if (!mpu.begin()) {
    Serial.println("[ERR] MPU6050 not found. Check I2C wiring!");
    while (1) { delay(10); }
  }

  mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  Serial.println("[OK] MPU6050 ready.");

  Serial.println("[*] Allowing SIM800L time to latch onto cellular network...");
  delay(5000);

  startBuzz(800);
  Serial.println("[OK] SafeHer v0.2 armed.");
}

void loop() {
  unsigned long now = millis();

  // Keep haptic buzz non-blocking
  if (buzzActive && now >= buzzEndTime) {
    digitalWrite(VIB_MOTOR_PIN, LOW);
    buzzActive = false;
  }

  // Sample IMU & Pulse at fixed 50 Hz rate
  if (now - lastSampleTime < SAMPLE_INTERVAL_MS) {
    return;
  }
  lastSampleTime = now;

  // 1. Update BPM estimate via peak detection
  updateBpm(analogRead(PULSE_SENSOR_PIN), now);

  // 2. Read accelerometer magnitude
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);
  float totalAccel = sqrtf(
    a.acceleration.x * a.acceleration.x +
    a.acceleration.y * a.acceleration.y +
    a.acceleration.z * a.acceleration.z
  );

  // 3. Dual-gate check: physical impact + physiological stress
  if (totalAccel > FALL_THRESHOLD_MS2 && (now - lastAlertTime > COOLDOWN_PERIOD_MS)) {
    bool bpmSpike = hasValidBpm &&
                    ((currentBpm - baselineBpm >= BPM_SPIKE_DELTA) ||
                     (currentBpm >= FALLBACK_STRESS_BPM));

    Serial.println("\n[!] High impact detected!");
    Serial.printf("    Accel: %.2f m/s^2 | BPM: %.1f | Baseline: %.1f\n",
                  totalAccel, currentBpm, baselineBpm);

    if (bpmSpike) {
      Serial.println("[!] Biometric stress confirmed. Dispatching silent alert!");
      startBuzz(1500);
      sendAlertSMS(totalAccel, currentBpm);
      lastAlertTime = now;
    } else {
      Serial.println("[i] Impact ignored: BPM stayed near baseline (likely drop/bump).");
    }
  }
}

void updateBpm(int rawSignal, unsigned long now) {
  if (rawSignal > PULSE_PEAK_THRESHOLD && !pulseAboveThreshold) {
    pulseAboveThreshold = true;
    unsigned long beatInterval = now - lastBeatTime;

    if (beatInterval >= MIN_BEAT_INTERVAL_MS && beatInterval <= MAX_BEAT_INTERVAL_MS) {
      float instantBpm = 60000.0f / (float)beatInterval;
      if (!hasValidBpm) {
        currentBpm = instantBpm;
        baselineBpm = instantBpm;
        hasValidBpm = true;
      } else {
        // Exponential smoothing for current BPM and slower drift for resting baseline
        currentBpm = 0.7f * currentBpm + 0.3f * instantBpm;
        baselineBpm = 0.98f * baselineBpm + 0.02f * instantBpm;
      }
    }
    lastBeatTime = now;
  } else if (rawSignal < (PULSE_PEAK_THRESHOLD - 150)) {
    // Simple hysteresis to avoid double-counting noise around the peak
    pulseAboveThreshold = false;
  }
}

void startBuzz(unsigned long durationMs) {
  digitalWrite(VIB_MOTOR_PIN, HIGH);
  buzzActive = true;
  buzzEndTime = millis() + durationMs;
}

String buildAlertMessage(float accelMs2, float bpm) {
  String msg = "SAFEHER ALERT: Impact + stress detected (";
  msg += String(accelMs2, 1) + " m/s^2, " + String(bpm, 0) + " BPM). ";

  if (HAS_GPS && lastGpsLat.length() > 0 && lastGpsLng.length() > 0) {
    msg += "Location: https://maps.google.com/?q=" + lastGpsLat + "," + lastGpsLng;
  } else {
    msg += "GPS fix unavailable - check last known location / call immediately.";
  }
  return msg;
}

void sendAlertSMS(float accelMs2, float bpm) {
  String message = buildAlertMessage(accelMs2, bpm);
  Serial.println("[*] Sending SMS via SIM800L...");
  Serial.println("    Body: " + message);

  sim800.println("AT+CMGF=1");
  delay(500);

  sim800.print("AT+CMGS=\"");
  sim800.print(DEST_PHONE);
  sim800.println("\"");
  delay(500);

  sim800.print(message);
  delay(100);
  sim800.write(26); // CTRL+Z to transmit
  delay(3000);

  Serial.println("[+] SMS dispatch command sent.");
}
