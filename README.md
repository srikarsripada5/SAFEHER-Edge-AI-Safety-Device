**1. Motion Detection: The initial physical trigger.**
The device constantly reads real-time data from an MPU6050 accelerometer. It is actively searching for a sudden, high-force impact—like a hard fall to the ground or a violent, rapid panic gesture. If the device detects a massive physical shock, it flags a potential emergency and instantly moves to the next phase.

**2. Biometric Validation: Sensor fusion to stop false alarms.**
This is where the system outsmarts standard wearables. If you simply drop a normal device on the floor, it triggers a false alarm. To prevent this, the system instantly reads data from the wearer's skin using a Pulse Sensor. It checks if the physical impact is accompanied by a massive spike in human heart rate or physiological stress. If the pulse is calm, the system ignores the drop. If the pulse is racing, it confirms a genuine human emergency.

**3. Tactile Confirmation: Silent user feedback.**
The exact moment the system confirms a real emergency, it triggers a small vibration motor. This gives the user a silent, physical buzz against their skin. It provides instant reassurance that the alert was successful and help is on the way, without making loud siren noises that could escalate a dangerous situation.

**4. Cellular Dispatch: Untethered SOS transmission.**
The main ESP32 microcontroller wakes up the SIM800L GSM module. Because the system runs on its own dedicated 3.7V battery, it does not require a paired smartphone or a Wi-Fi connection to work. It connects directly to the nearest local cell tower and fires off an automated SMS containing the emergency alert directly to designated contacts.



https://github.com/user-attachments/assets/455abb8a-51c2-4f62-b517-cbc9caa78c2d



https://github.com/user-attachments/assets/8f99d038-af2e-4857-8a5d-2ad0319e5f1e



https://github.com/user-attachments/assets/72ac9479-aa1a-4ab3-9067-be832cf4e685











