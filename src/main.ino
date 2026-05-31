// Arduino/ESP8266 Precision Agriculture IoT Firmware
// ---------------------------------------------------
// Reads temperature, humidity, and soil moisture,
// displays values on an I2C 16x2 LCD,
// sends data to Blynk, and controls a water pump
// when soil moisture falls below a threshold.
// ---------------------------------------------------

#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Project-specific configuration
#include "../include/config.h"

// Blynk virtual pins (customize in the Blynk app if needed)
#define VIRTUAL_PIN_TEMP      1
#define VIRTUAL_PIN_HUMIDITY  2
#define VIRTUAL_PIN_MOISTURE  3

// -------------------------------------------------------------------
// Global objects & state
// -------------------------------------------------------------------
LiquidCrystal_I2C lcd(LCD_I2C_ADDR, LCD_COLUMNS, LCD_ROWS);
DHT dht(DHT_PIN, DHT11);

float temperature = 0.0; // °C
float humidity    = 0.0; // %
int   soilMoisture = 0;   // 0‑100 % (mapped)

enum PumpState { PUMP_OFF = 0, PUMP_ON };
PumpState pumpState   = PUMP_OFF;
unsigned long pumpOnTime = 0; // millis() when pump was turned on

// -------------------------------------------------------------------
// Forward declarations
// -------------------------------------------------------------------
void connectWiFi();
void connectBlynk();
void readSensors();
void updateLCD();
void controlPump();
void pumpOn();
void pumpOff();

// -------------------------------------------------------------------
// Setup – runs once at power‑up / reset
// -------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  Serial.println("\n--- Precision Agriculture IoT Start ---");

  // Initialise LCD
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Booting...");

  // Initialise sensors
  dht.begin();

  // Initialise motor driver pins
  pinMode(MOTOR_ENABLE_PIN, OUTPUT);
  pinMode(MOTOR_DIRECTION_PIN, OUTPUT);
  digitalWrite(MOTOR_DIRECTION_PIN, HIGH); // Set a default direction
  pumpOff(); // Ensure pump is OFF

  // Connect to Wi‑Fi and Blynk
  connectWiFi();
  connectBlynk();

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("System Ready");
}

// -------------------------------------------------------------------
// Loop – runs continuously after setup
// -------------------------------------------------------------------
void loop() {
  // Keep Blynk connection alive
  Blynk.run();

  // Execute sensor/read/display/pump cycle at a fixed interval
  static unsigned long lastCycle = 0;
  if (millis() - lastCycle >= SENSOR_READ_INTERVAL) {
    lastCycle = millis();
    readSensors();
    updateLCD();
    controlPump();
  }
}

// -------------------------------------------------------------------
// Connect to Wi‑Fi (blocks until connected)
// -------------------------------------------------------------------
void connectWiFi() {
  Serial.print("Connecting to Wi‑Fi ");
  Serial.println(WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  uint8_t attempts = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print('.');
    if (++attempts > 60) { // ~30 s timeout
      Serial.println("\nWi‑Fi failed – restarting.");
      ESP.restart();
    }
  }
  Serial.println("\nWi‑Fi connected!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
}

// -------------------------------------------------------------------
// Connect (or reconnect) to Blynk server
// -------------------------------------------------------------------
void connectBlynk() {
  Blynk.config(BLYNK_AUTH_TOKEN);
  while (!Blynk.connect()) {
    Serial.println("Attempting Blynk connection …");
    delay(1000);
  }
  Serial.println("Blynk connected.");
}

// -------------------------------------------------------------------
// Read temperature, humidity, and soil moisture
// -------------------------------------------------------------------
void readSensors() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (isnan(h) || isnan(t)) {
    Serial.println("[WARN] DHT read failed – keeping previous values.");
  } else {
    humidity    = h;
    temperature = t;
  }

  int raw = analogRead(SOIL_MOISTURE_PIN);
  soilMoisture = map(raw, 0, 1023, 0, 100);

  // Debug output
  Serial.print("Temp: "); Serial.print(temperature);
  Serial.print(" C  Hum: "); Serial.print(humidity);
  Serial.print(" %  Soil: "); Serial.print(soilMoisture);
  Serial.println(" %");

  // Send to Blynk
  Blynk.virtualWrite(VIRTUAL_PIN_TEMP, temperature);
  Blynk.virtualWrite(VIRTUAL_PIN_HUMIDITY, humidity);
  Blynk.virtualWrite(VIRTUAL_PIN_MOISTURE, soilMoisture);
}

// -------------------------------------------------------------------
// Update the LCD display
// -------------------------------------------------------------------
void updateLCD() {
  lcd.clear();
  // Row 0 – temperature and humidity
  lcd.setCursor(0, 0);
  lcd.print("T:"); lcd.print(temperature, 1); lcd.print((char)223); // degree symbol
  lcd.print("C H:"); lcd.print(humidity, 0); lcd.print('%');
  // Row 1 – soil moisture and pump status
  lcd.setCursor(0, 1);
  lcd.print("M:"); lcd.print(soilMoisture); lcd.print("% ");
  lcd.print(pumpState == PUMP_ON ? "Pump ON" : "Pump OFF");
}

// -------------------------------------------------------------------
// Simple irrigation logic
// -------------------------------------------------------------------
void controlPump() {
  if (soilMoisture < SOIL_MOISTURE_THRESHOLD && pumpState == PUMP_OFF) {
    pumpOn();
  }
  if (pumpState == PUMP_ON && (millis() - pumpOnTime >= PUMP_RUN_DURATION)) {
    pumpOff();
  }
}

void pumpOn() {
  digitalWrite(MOTOR_ENABLE_PIN, HIGH);
  pumpState = PUMP_ON;
  pumpOnTime = millis();
  Serial.println("[INFO] Pump turned ON");
}

void pumpOff() {
  digitalWrite(MOTOR_ENABLE_PIN, LOW);
  pumpState = PUMP_OFF;
  Serial.println("[INFO] Pump turned OFF");
}