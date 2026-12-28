# SAFEHER — Untethered Women's Safety Hardware Node

> **Status:** `v0.1` working hardware prototype (ESP32 + MPU6050 + Pulse Sensor + SIM800L GSM) · `v0.2` in progress (real BPM peak detection, GPS Google Maps link, TinyML Edge AI, product strategy).

Most women's safety apps fail in the first 30 seconds of a real emergency: nobody unlocks a phone, opens an app, and holds a button under panic—and basements, highways, and rural stretches kill data connections.

**SAFEHER** is a standalone, low-cost, battery-powered hardware safety node built to detect genuine distress **without needing a paired smartphone or Wi-Fi**.

---

## How It Works (Sensor Fusion Pipeline)

1. **Motion Detection (MPU6050 IMU):** Continuously samples 3-axis acceleration to catch sudden high-force impacts, falls, or rapid panic gestures.
2. **Biometric Validation (Pulse Sensor):** Cross-checks physical shock against **real-time heart rate (BPM)** spike over the wearer's rolling baseline—preventing false alarms when the device is simply dropped on the floor.
3. **Tactile Confirmation (Vibration Motor):** Triggers a silent haptic buzz against the skin so the wearer knows the alert fired—without loud sirens that could escalate danger.
4. **Untethered Dispatch (Cellular SMS + Location):** Sends an automated emergency SMS directly over the cellular network (no phone/Wi-Fi required). `v0.2` adds a Google Maps GPS link placeholder ready for a NEO-6M module (and cell-tower fallback roadmap).

---

## Honest Engineering Roadmap (`v0.1` → `v0.2` → `v1.0`)

| Version | Status | What's Inside |
|---|---|---|
| **v0.1** | Done (Hardware Verified) | ESP32 + MPU6050 + Pulse Sensor + Vibration Motor + SIM800L 2G SMS alert (`main` branch). |
| **v0.2** | **This Branch / PR** | Non-blocking `millis()` loop, real BPM peak detection + baseline delta (replaces raw ADC threshold), GPS Google Maps SMS link support, and [`PRODUCT_STRATEGY.md`](./PRODUCT_STRATEGY.md) with INR BOM & battery math. |
| **v0.3** | Next | Labeled motion dataset + **Edge Impulse / TinyML** model running directly on ESP32 to separate real assaults/falls from running, stairs, or accidental drops. |
| **v1.0** | Target Product | Migrate from SIM800L (2G) → **A7670C / SIM7600 (4G LTE Cat-1)**, deep-sleep power optimization, compact IP65 wearable enclosure, and verified <1% false-positive rate. |

---

## Hardware Stack (v0.1 / v0.2)

- **Microcontroller:** ESP32 DevKit
- **IMU:** MPU6050 (I2C, ±4g, 21 Hz low-pass filter)
- **Biometric Sensor:** Analog Pulse Sensor (GPIO 34)
- **Haptic Feedback:** Vibration Motor (GPIO 12)
- **Cellular:** SIM800L GSM Module (UART2: RX 16 / TX 17, 9600 baud)
- **GPS (v0.2 optional):** NEO-6M GPS Module (ready for SMS Maps link)
- **Power:** 3.7V LiPo battery *(note: SIM800L draws ~2A TX bursts—use a decoupling cap or dedicated power rail)*

---

## Prototype Demos

https://github.com/user-attachments/assets/455abb8a-51c2-4f62-b517-cbc9caa78c2d

https://github.com/user-attachments/assets/8f99d038-af2e-4857-8a5d-2ad0319e5f1e

https://github.com/user-attachments/assets/72ac9479-aa1a-4ab3-9067-be832cf4e685

*(Note: additional raw clips are available directly in the repo root.)*

---

## Product Strategy & Unit Economics

See **[`PRODUCT_STRATEGY.md`](./PRODUCT_STRATEGY.md)** for the full breakdown of:
- Prototype vs. mass-production BOM cost (INR)
- Battery life budget (always-on vs. deep-sleep target)
- Why SIM800L (2G) must move to 4G LTE Cat-1 in India
- Target buyer models (B2B2C telecom bundles, campus/corporate fleets, direct wearable)
- Core success metrics (false-alarm rate, time-to-alert, alert delivery reliability)

---

## Testing Without Hardware

You can test and inspect the `v0.2` firmware logic inside **Wokwi** (free browser-based ESP32 simulator) before wiring the physical modules.

---

## Disclaimer

`SAFEHER` is an active engineering prototype under development—**not** a certified medical or emergency life-safety device. Replace placeholder phone numbers and verify cellular/GPS reliability before any field test.
