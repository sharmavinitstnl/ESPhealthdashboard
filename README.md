# ESP32 Health Monitor with Live Dashboard

A portable monitor that measures heart rate, SpO₂ and temperature, shows them on an OLED screen, and sends them to a live web dashboard through Firebase.

**[Open the live dashboard](https://sharmavinitstnl.github.io/ESPhealthdashboard/)** (shows the last saved readings when the device is off)

![ESP32 health monitor on a breadboard with OLED menu, MAX30102 and temperature probe](images/hardware.jpg)

## What it does

- Two-button menu on the OLED: Heart Rate, SpO₂ or Body Temp
- Shows readings on the device and uploads them to Firebase
- Saves every reading with a timestamp, so the dashboard can draw graphs
- Exports the data as a CSV file from the dashboard
- Keeps working without Wi-Fi, on the OLED only

![Web dashboard with heart rate and SpO2 graphs](images/dashboard.png)

## How it works

![Block diagram](images/block-diagram.png)

1. At power-on, the ESP32 starts the OLED and tries Wi-Fi for 10 seconds.
2. If it connects, it syncs the time and signs in to Firebase. If not, it runs offline.
3. The user picks a mode with the MENU button and starts it with OK.
4. The ESP32 reads the sensor, updates the OLED, and writes the latest value and a timestamped log to Firebase.
5. The dashboard shows the new values.

## Hardware and wiring

| Part | Connection | ESP32 pin |
|---|---|---|
| SSD1306 OLED, 128 x 64 (I2C, 0x3C) | SDA / SCL | 21 / 22 |
| MAX30102 heart rate and SpO₂ sensor (I2C) | SDA / SCL | 21 / 22 |
| DS18B20 temperature probe (1-Wire) | Data | 4 |
| MENU button | to GND | 14 |
| OK button | to GND | 27 |

![Circuit diagram](images/circuit-diagram.png)

## Files

```
index.html                        Web dashboard
esp32/health_monitor/
  health_monitor.ino              ESP32 code
  secrets.example.h               Template for Wi-Fi and Firebase settings
images/                           Photo, dashboard and diagrams
```

## Set it up

1. Create a Firebase project with a Realtime Database and turn on Anonymous sign-in.
2. Install these Arduino libraries: Adafruit GFX, Adafruit SSD1306, OneWire, DallasTemperature, SparkFun MAX3010x, and Firebase Arduino Client Library for ESP8266 and ESP32.
3. Copy `secrets.example.h` to `secrets.h` and add your Wi-Fi and Firebase details.
4. Open `health_monitor.ino`, choose your ESP32 board and upload.
5. Put your own Firebase web settings in `index.html`.

## Known limits

- This is a learning prototype, not a medical device. Do not use it for diagnosis.
- Heart rate is an average of the last four beats, so the first few readings are low.
- Readings change with finger pressure and movement.
- The device signs in anonymously. A real product would need a login for each device and stricter database rules.

## Paper

This project led to a paper at the 4th IEEE TEMSMET conference (NIT Delhi, October 2025):
[IoT-Based Portable Health Monitoring System Using ESP32 with Firebase Integration](https://ieeexplore.ieee.org/abstract/document/11467318), DOI 10.1109/TEMSMET65536.2025.11467318

The title above is the one printed in the paper. The IEEE Xplore web page lists it as "without Firebase Integration".

## Author

**Vinit Sharma**, Electronics & Communication Engineer
[LinkedIn](https://www.linkedin.com/in/sharmavinitstnl)

Built during a project internship at NIT Delhi, June to July 2025.
