# SAFEHER — Product Strategy & Engineering Unit Economics

> Why every women's safety app fails in India, how a dedicated telecom module wins, and what it takes to go from a hostel-bench prototype to a real India-scale product.

---

## 1. The Core Problem (Why Existing Solutions Fail)

| Failure Mode of Existing Apps | Real-World Impact | SAFEHER Design Response |
|---|---|---|
| **Panic Friction** | Unlocking a phone + opening an app + holding SOS fails during real attacks. | Passive, wrist/body-worn sensor fusion trigger (no screen needed). |
| **No Data / Dead Battery** | Basements, rural roads, autos, and low phone battery kill 4G apps. | Dedicated 3.7V battery + untethered cellular dispatch (zero phone required). |
| **Alert Fatigue (False Alarms)** | Dropping a phone or jumping triggers spam alerts, causing contacts/police to ignore real ones. | Dual-gate validation: impact/motion **AND** heart-rate spike above personal baseline (moving to TinyML in `v0.3`). |
| **Siren Escalation** | Loud alarms can escalate violence in isolated settings. | Silent haptic buzz confirms alert fired without tipping off an attacker. |
| **Blind Alerts (No Location)** | "Need help" without coordinates delays response critically. | `v0.2` adds GPS Google Maps link + planned cell-tower fallback when GPS lock fails indoors. |

---

## 2. Bill of Materials (BOM) — India Estimates (INR)

| Component | v0.1 Prototype (Single Unit) | v1.0 Target (10k+ Units, 4G) | Notes |
|---|---:|---:|---|
| MCU (ESP32 DevKit → ESP32-C3/S3 bare) | ₹350 | ₹130 | Bare module cuts cost, size & power |
| IMU (MPU6050 / BMI270) | ₹90 | ₹60 | BMI270 adds low-power wake-on-motion |
| Pulse / PPG Sensor | ₹120 | ₹90 | Move to MAX30102/optical PPG with noise filtering |
| Cellular Modem (SIM800L 2G → A7670C 4G Cat-1) | ₹300 | ₹520 | **Critical upgrade**: 2G sunset risk + 2A spikes |
| GPS (NEO-6M → integrated GNSS in modem) | ₹250 | ₹0 | Integrated GNSS saves PCB space & cost |
| Vibration Motor + Driver | ₹40 | ₹25 | Coin haptic motor |
| 3.7V LiPo + Charging IC + Protection | ₹220 | ₹160 | 800–1200 mAh target |
| Custom PCB + IP65 Enclosure + Misc | ₹150 | ₹220 | Injection molded casing |
| **Estimated Total** | **~₹1,520** | **~₹1,205** | Target retail/bundle price: ₹1,999–₹2,999 + low annual SIM/connectivity fee |

---

## 3. Power & Battery Budget

| Mode | Avg Current (Target) | Notes |
|---|---:|---|
| Active IMU + PPG Polling | ~15–25 mA | Too high for multi-day wear without duty cycling |
| Duty-Cycled Deep Sleep + Wake-on-Motion (`v1.0`) | ~0.2–0.8 mA | IMU stays awake; MCU wakes only on motion anomaly |
| 4G Cellular Alert Burst (60s) | ~200–400 mA peak | Rare event; negligible impact on daily standby |

**Goal:** Move from hours of continuous benchtop runtime (`v0.1`) to **5–7 days standby** on a single charge (`v1.0`) using ESP32 deep sleep + hardware interrupt wake-on-motion.

---

## 4. Critical Engineering Risks & Mitigations

1. **Motion Artifacts on Optical Pulse Sensor:** Running or sudden wrist impact creates fake spikes on raw analog PPG readings.
   - *Mitigation:* `v0.2` introduces proper peak-detection BPM + rolling baseline delta; `v0.3` adds TinyML motion-context classification (Edge Impulse) so running/stairs don't trigger alerts.
2. **2G Coverage & Power Spikes (SIM800L):** High burst current resets weak batteries and 2G reliability is declining.
   - *Mitigation:* Migrate to 4G LTE Cat-1 (`A7670C`) with a dedicated capacitor bank / proper power rail.
3. **Indoor GPS Failure:** Satellite lock fails inside buildings or basements.
   - *Mitigation:* Send last known GPS fix + cell-tower ID (`AT+CLBS` / MCC-MNC-LAC-CID) so responders still get a rough zone.

---

## 5. Who Actually Pays? (Go-To-Market Options)

| Model | Customer / Buyer | Why It Works |
|---|---|---|
| **1. B2B2C Telecom Bundle** | Indian telecom operators (Jio / Airtel / Vi) | Sold as a low-monthly-fee eSIM/IoT safety add-on inside family plans. |
| **2. Campus & Corporate Fleets** | Universities, IT parks, hospitals, BPO night-shift teams | Mandatory women's night-shift safety compliance creates predictable bulk orders. |
| **3. Direct Consumer (D2C)** | Parents & college students (Tier 1–2 India) | Works only once size, battery (5+ days), and false-alarm rate (<1%) feel like a real wearable. |

---

## 6. Metrics That Prove It Works (Not Vanity Stats)

- **False-Positive Rate:** `< 1` accidental alert per 30 days of normal wear (walking, commuting, stairs, dropping).
- **True-Positive Recall:** `> 95%` detection on controlled impact + distress test dataset.
- **Time-to-Alert:** `< 15 seconds` from confirmed event to SMS delivery with location link.
- **Alert Delivery Success:** `> 98%` in tested urban + semi-urban network conditions.
