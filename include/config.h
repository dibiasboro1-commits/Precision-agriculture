#ifndef CONFIG_H
#define CONFIG_H

// WiFi configuration
#define WIFI_SSID "MyHomeWiFi"
#define WIFI_PASSWORD "MySecurePassword"

// Blynk configuration
#define BLYNK_AUTH_TOKEN "YourBlynkAuthToken123"

// Soil moisture threshold (percentage)
#define SOIL_MOISTURE_THRESHOLD 30

// Pump irrigation timing (ms)
#define PUMP_RUN_DURATION 10000  // 10 seconds
#define SENSOR_READ_INTERVAL 2000 // 2 seconds between reads

// LCD configuration
#define LCD_I2C_ADDR 0x27
#define LCD_COLUMNS 16
#define LCD_ROWS 2

// Pin assignments
#define DHT_PIN D4
#define SOIL_MOISTURE_PIN A0
#define MOTOR_ENABLE_PIN D5
#define MOTOR_DIRECTION_PIN D6

#endif // CONFIG_H