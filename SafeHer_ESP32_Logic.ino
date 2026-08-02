/* 
  SafeHer - ESP32 Fall & Panic Detector (True GSM Version)
  Quick summary: Uses an MPU6050 to detect a heavy impact, cross-checks it with 
  a pulse sensor spike to prevent false alarms, and uses a SIM800L module to 
  fire off a direct SMS over the 2G cellular network via AT commands.
*/

#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// --- Hardware Serial for SIM800L ---
// Using ESP32 UART2 so we don't interfere with the main USB serial monitor
#define SIM800_RX_PIN 16 // Connect to SIM800L TX
#define SIM800_TX_PIN 17 // Connect to SIM800L RX
HardwareSerial sim800(2);

// --- Phone Number Config ---
// Add your country code (e.g., +91 for India)
String destPhone = "+91XXXXXXXXXX"; 

// --- Hardware Pins ---
#define VIB_MOTOR_PIN 12
#define PULSE_SENSOR_PIN 34

Adafruit_MPU6050 mpu;

// --- Thresholds & Timers ---
const float FALL_THRESHOLD = 25.0;         // Impact threshold (m/s^2)
const int PULSE_STRESS_THRESHOLD = 2500;   // Pulse reading for stress spike
unsigned long lastAlertTime = 0;
const unsigned long COOLDOWN_PERIOD = 30000; // 30 sec cooldown so we don't spam texts

void setup() {
  Serial.begin(115200);
  
  // Fire up the SIM800L Serial connection at 9600 baud
  sim800.begin(9600, SERIAL_8N1, SIM800_RX_PIN, SIM800_TX_PIN);
  
  pinMode(VIB_MOTOR_PIN, OUTPUT);
  digitalWrite(VIB_MOTOR_PIN, LOW);

  // Initialize the MPU6050
  if (!mpu.begin()) {
    Serial.println("Couldn't find MPU6050 chip. Check wiring!");
    while (1) { delay(10); } 
  }
  Serial.println("MPU6050 ready.");
  mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  // Give the SIM800L a few seconds to find a cell tower on boot
  Serial.println("Waiting for SIM800L to latch onto the network...");
  delay(5000); 
  
  // Quick buzz on startup to confirm it's ready to go
  triggerBuzz(800); 
  Serial.println("SafeHer system is online and armed.");
}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  // Calculate total impact force across X, Y, Z
  float totalAccel = sqrt(pow(a.acceleration.x, 2) + 
                          pow(a.acceleration.y, 2) + 
                          pow(a.acceleration.z, 2));

  int currentPulse = analogRead(PULSE_SENSOR_PIN);

  // Check for big impact + ensure cooldown has passed
  if (totalAccel > FALL_THRESHOLD && (millis() - lastAlertTime > COOLDOWN_PERIOD)) {
    Serial.println("\n[!] Big impact detected!");
    Serial.print("Force: "); Serial.println(totalAccel);
    Serial.print("Pulse reading: "); Serial.println(currentPulse);
    
    // Check pulse sensor to filter out false positives
    if (currentPulse > PULSE_STRESS_THRESHOLD) {
      Serial.println("[!] Confirmed with pulse data. Triggering alert!");
      
      triggerBuzz(1500); // Silent haptic feedback for user
      sendRealSMS();
      
      lastAlertTime = millis(); // Reset cooldown timer
    } else {
      Serial.println("[i] Impact detected, but pulse looks normal. Treating as false alarm.");
    }
  }

  delay(50); // Small delay to keep things running smoothly
}

// --- Helper Functions ---

void triggerBuzz(int durationMs) {
  digitalWrite(VIB_MOTOR_PIN, HIGH);
  delay(durationMs);
  digitalWrite(VIB_MOTOR_PIN, LOW);
}

void sendRealSMS() {
  Serial.println("[*] Waking up SIM module...");
  
  // 1. Set SIM800L to Text Mode
  sim800.println("AT+CMGF=1"); 
  delay(1000);

  // 2. Pass the destination phone number
  sim800.print("AT+CMGS=\"");
  sim800.print(destPhone);
  sim800.println("\"");
  delay(1000);

  // 3. Write the actual text message body
  sim800.print("SAFEHER ALERT: Severe fall detected! Need immediate assistance.");
  delay(100);

  // 4. Send CTRL+Z (ASCII 26) to tell the module we are done typing and to send it
  sim800.write(26);
  
  // Give the module time to dispatch it to the cell tower
  delay(3000); 
  Serial.println("[+] AT Command dispatched. Check your phone!");
}