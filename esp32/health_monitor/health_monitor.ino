#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include "MAX30105.h"
#include "heartRate.h"
#include "spo2_algorithm.h"
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <time.h>

// Firebase helper headers
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

// Wi-Fi and Firebase settings: copy secrets.example.h to secrets.h and fill it in
#include "secrets.h"

// Firebase objects
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;
bool signupOK = false;

// MAX30102 Configuration
MAX30105 particleSensor;
const byte RATE_SIZE = 4;
byte rates[RATE_SIZE];
byte rateSpot = 0;
long lastBeat = 0;
float beatsPerMinute;
int beatAvg;

// OLED configuration
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Button pins
#define BUTTON_MENU 14
#define BUTTON_OK 27

// DS18B20 setup
#define ONE_WIRE_BUS 4
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature tempSensor(&oneWire);

// Menu control
int menuIndex = 0;
bool lastMenuState = HIGH;
bool lastOkState = HIGH;

// SpO2 variables
uint32_t irBuffer[100];
uint32_t redBuffer[100];
int32_t bufferLength;
int32_t spo2;
int8_t validSPO2;
int32_t heartRate;
int8_t validHeartRate;

void setup() {
  Serial.begin(115200);

  // OLED Init
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found");
    while (1);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Booting...");
  display.display();

  // Wi-Fi Init
  bool wifiConnected = false;
  display.setCursor(0, 10);
  display.println("Connecting WiFi...");
  display.display();

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long startAttemptTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < 10000) {
    delay(300);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
    Serial.println("\nWiFi Connected");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());

    display.setCursor(0, 20);
    display.println("WiFi: Connected");
    display.display();

    // NTP Time Sync (Indian Time Zone UTC+5:30)
    configTime(19800, 0, "pool.ntp.org", "time.nist.gov");
    time_t now = time(nullptr);
    while (now < 100000) {
      delay(100);
      now = time(nullptr);
    }
    Serial.print("Time synced: ");
    Serial.println(ctime(&now));

    // Firebase Init
    display.setCursor(0, 30);
    display.println("Setting Firebase...");
    display.display();

    config.api_key = API_KEY;
    config.database_url = DATABASE_URL;

    if (Firebase.signUp(&config, &auth, "", "")) {
      Serial.println("Firebase SignUp OK");
      signupOK = true;
    } else {
      Serial.printf("SignUp Failed: %s\n", config.signer.signupError.message.c_str());
    }

    config.token_status_callback = tokenStatusCallback;
    Firebase.begin(&config, &auth);
    Firebase.reconnectWiFi(true);

    display.setCursor(0, 40);
    if (Firebase.ready() && signupOK) {
      display.println("Firebase: Ready");
    } else {
      display.println("Firebase: Failed");
    }
  } else {
    Serial.println("\nWiFi NOT connected. Running offline.");
    display.setCursor(0, 20);
    display.println("WiFi: Not Connected");
    display.setCursor(0, 30);
    display.println("Offline Mode");
  }

  display.display();

  // MAX30102 Init
  display.setCursor(0, 50);
  display.println("Starting MAX30102...");
  display.display();
  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println("MAX30105 not found");
    display.println("MAX30102 Fail!");
    display.display();
    while (1);
  }
  particleSensor.setup(60, 4, 2, 100, 411, 4096);
  particleSensor.setPulseAmplitudeRed(0x0A);
  particleSensor.setPulseAmplitudeGreen(0);
  display.setCursor(0, 60);
  display.println("MAX30102: OK");
  display.display();

  pinMode(BUTTON_MENU, INPUT_PULLUP);
  pinMode(BUTTON_OK, INPUT_PULLUP);
  tempSensor.begin();

  delay(1000);
  drawMenu();
}

void loop() {
  bool currentMenuState = digitalRead(BUTTON_MENU);
  bool currentOkState = digitalRead(BUTTON_OK);

  if (currentMenuState == LOW && lastMenuState == HIGH) {
    menuIndex = (menuIndex + 1) % 3;
    drawMenu();
    delay(200);
  }
  lastMenuState = currentMenuState;

  if (currentOkState == LOW && lastOkState == HIGH) {
    runAction(menuIndex);
    delay(200);
  }
  lastOkState = currentOkState;
}

void drawMenu() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Select Function:");
  display.setCursor(10, 15);
  display.println(menuIndex == 0 ? "> Heart Rate" : "  Heart Rate");
  display.setCursor(10, 30);
  display.println(menuIndex == 1 ? "> SpO2" : "  SpO2");
  display.setCursor(10, 45);
  display.println(menuIndex == 2 ? "> Body Temp" : "  Body Temp");
  display.display();
}

void runAction(int index) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  if (index == 0) {
    // Heart Rate Mode
      if (index == 0) {
  // Heart Rate Mode
        display.clearDisplay();
        display.setTextSize(1);
        display.setCursor(20, 10);
        display.println("Heart Rate Mode");
        display.setCursor(10, 30);
        display.println("Place finger...");
        display.setCursor(10, 45);
        display.println("Measuring...");
        display.display();
        delay(1000);
  while (true) {
    long irValue = particleSensor.getIR();
    if (checkForBeat(irValue)) {
      long delta = millis() - lastBeat;
      lastBeat = millis();
      beatsPerMinute = 60 / (delta / 1000.0);

      if (beatsPerMinute < 255 && beatsPerMinute > 20) {
        rates[rateSpot++] = (byte)beatsPerMinute;
        rateSpot %= RATE_SIZE;

        beatAvg = 0;
        for (byte x = 0; x < RATE_SIZE; x++) {
          beatAvg += rates[x];
        }
        beatAvg /= RATE_SIZE;

        // Serial Debug
        Serial.print("IR=");
        Serial.print(irValue);
        Serial.print(", BPM=");
        Serial.print(beatsPerMinute);
        Serial.print(", Avg BPM=");
        Serial.println(beatAvg);

        // OLED Display
        display.clearDisplay();
        display.setTextSize(1);
        display.setCursor(30, 0);
        display.println("Heart Rate");
        display.setTextSize(2);
        display.setCursor(25, 30);
        display.print("BPM: ");
        display.print(beatAvg);
        display.display();

        // Firebase Upload
        if (Firebase.ready() && signupOK) {
          Firebase.RTDB.setInt(&fbdo, "/bpm", beatAvg);
          time_t now = time(nullptr);
          Firebase.RTDB.setInt(&fbdo, "/logs_bpm/" + String(now), beatAvg);

        }

      }
    } else {
      Serial.print("IR=");
      Serial.print(irValue);
      Serial.println(" - No beat detected");
    }

    if (digitalRead(BUTTON_MENU) == LOW || digitalRead(BUTTON_OK) == LOW) {
      delay(300);
      break;
    }
  }
}

} 
  else if (index == 1) {
    // SpO2 Mode
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("Initializing SpO2...");
    display.display();
    delay(2000);

    bufferLength = 100;
    for (byte i = 0; i < bufferLength; i++) {
      while (!particleSensor.available()) particleSensor.check();
      redBuffer[i] = particleSensor.getRed();
      irBuffer[i] = particleSensor.getIR();
      particleSensor.nextSample();
    }

    maxim_heart_rate_and_oxygen_saturation(irBuffer, bufferLength, redBuffer, &spo2, &validSPO2, &heartRate, &validHeartRate);

    while (true) {
      for (byte i = 25; i < 100; i++) {
        redBuffer[i - 25] = redBuffer[i];
        irBuffer[i - 25] = irBuffer[i];
      }
      for (byte i = 75; i < 100; i++) {
        while (!particleSensor.available()) particleSensor.check();
        redBuffer[i] = particleSensor.getRed();
        irBuffer[i] = particleSensor.getIR();
        particleSensor.nextSample();
      }

      maxim_heart_rate_and_oxygen_saturation(irBuffer, bufferLength, redBuffer, &spo2, &validSPO2, &heartRate, &validHeartRate);

      display.clearDisplay();
      display.setTextSize(1);
      display.setCursor(0, 0);
      display.println("SpO2 & Heart Rate");
      display.setTextSize(2);
      display.setCursor(0, 20);
      display.print("SpO2: ");
      if (validSPO2) display.print(spo2);
      else display.print("--");
      display.println("%");
      display.display();

      Serial.print("SpO2: ");
      Serial.print(spo2);
      Serial.println(" %");

      if (validSPO2 && Firebase.ready() && signupOK) {
        Firebase.RTDB.setInt(&fbdo, "/spo2", spo2);
        time_t now = time(nullptr);
        Firebase.RTDB.setInt(&fbdo, "/logs_spo2/" + String(now), spo2);

      }


      if (digitalRead(BUTTON_MENU) == LOW || digitalRead(BUTTON_OK) == LOW) {
        delay(300);
        break;
      }
    }
  } 
  else if (index == 2) {
    // Temperature Mode
    while (true) {
      delay(300);
      tempSensor.requestTemperatures();
      float tempC = tempSensor.getTempCByIndex(0);

      display.clearDisplay();
      display.setTextSize(1);
      display.setCursor(30, 0);
      display.println("Body Temp");
      display.setTextSize(2);
      display.setCursor(25, 30);
      display.print(tempC, 1);
      display.print((char)247);
      display.println("C");
      display.display();

      Serial.print("Body Temp: ");
      Serial.print(tempC);
      Serial.println(" C");

      if (Firebase.ready() && signupOK) {
        Firebase.RTDB.setFloat(&fbdo, "/body_temp", tempC);
        time_t now = time(nullptr);
        Firebase.RTDB.setFloat(&fbdo, "/logs_temp/" + String(now), tempC);

      }

      delay(1000);
      if (digitalRead(BUTTON_MENU) == LOW || digitalRead(BUTTON_OK) == LOW) {
        delay(300);
        break;
      }
    }
  }

  drawMenu();
}
