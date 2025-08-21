#include <Wire.h>
#include <Adafruit_LIS3DH.h>
#include <Adafruit_Sensor.h>
#include <WiFi.h>
#include <SPIFFS.h>
#include <ctime>

// WiFi Credentials
#define WIFI_SSID "Jan's iPhone"
#define WIFI_PASSWORD "BigMacs171863"

#define SDA_PIN 13  // LIS3DH SDA to GPIO13
#define SCL_PIN 14  // LIS3DH SCL to GPIO14

Adafruit_LIS3DH lis = Adafruit_LIS3DH();
unsigned long lastNTPUpdate = 0;
const unsigned long ntpUpdateInterval = 300000; // Update every 1 hour

/*void syncTimeWithNTP() {
    configTime(-5 * 3600, 3600, "pool.ntp.org");
    Serial.println("Waiting for NTP time sync...");
    time_t now = time(nullptr);
    while (now < 1000000000) {
        delay(500);
        now = time(nullptr);
    }
    Serial.println("Time synchronized!");
    lastNTPUpdate = millis();
}*/

void setup() {
    Serial.begin(115200);
    
    // Initialize I2C with custom pins
    Wire.begin(SDA_PIN, SCL_PIN);
    
    // Connect to WiFi
    /*WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.print("Connecting to WiFi");
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }*/
    Serial.println("Connected!");
    
    // Initialize LIS3DH
    if (!lis.begin(0x19)) {  // Updated I2C address
        Serial.println("Could not find LIS3DH sensor!");
        while (1);
    }
    Serial.println("LIS3DH found!");
    
    lis.setRange(LIS3DH_RANGE_16_G);  // Set accelerometer range to ±16G
    lis.setPerformanceMode(LIS3DH_MODE_HIGH_RESOLUTION); // Set mode to high resolution
    lis.setDataRate(LIS3DH_DATARATE_LOWPOWER_5KHZ); // Set to max data rate (5 kHz at low power, 1.3 kHZ at other modes)

    // Initialize SPIFFS
    if (!SPIFFS.begin(true)) {
        Serial.println("SPIFFS initialization failed!");
        while (1);
    }
    Serial.println("SPIFFS initialized!");
    
    // Synchronize ESP32 internal clock with NTP time
    //syncTimeWithNTP();
}

void logDataToFlash(int x, int y, int z) {
    /*
    time_t now = time(nullptr);
    struct tm timeinfo;
    localtime_r(&now, &timeinfo);
    */
    unsigned long cur_time_us = micros();
    
    File file = SPIFFS.open("/data_log.txt", FILE_APPEND);
    if (!file) {
        Serial.println("Failed to open file for appending");
        return;
    }
    /*
    file.printf("%04d-%02d-%02d %02d:%02d:%02d - X: %d Y: %d Z: %d\n", 
                timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday,
                timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec,
                x, y, z);
    */
     file.printf("%lu - X: %d Y: %d Z: %d\n", 
                cur_time_us, x, y, z);
    file.close();
}

void readLoggedData() {
    File file = SPIFFS.open("/data_log.txt", FILE_READ);
    if (!file) {
        Serial.println("Failed to open file for reading");
        return;
    }
    Serial.println("Reading logged data:");
    while (file.available()) {
        Serial.write(file.read());
    }
    file.close();
}

void loop() {
    // Update NTP time periodically
    /*if (millis() - lastNTPUpdate > ntpUpdateInterval) {
        syncTimeWithNTP();
    }*/
    
    lis.read();  // Get new data
    logDataToFlash(lis.x, lis.y, lis.z);
    
    // Check for user input to read data
    if (Serial.available()) {
        char command = Serial.read();
        if (command == 'r') {
            readLoggedData();
        }
    }
    
    // delay(1000);  // Log every second
}