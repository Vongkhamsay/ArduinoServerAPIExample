#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <WebServer.h>

// WiFi credentials
const char* ssid = "IoTProgram";
const char* password = "InternetOfThingsProgram";

// Create web server on port 80
WebServer server(80);

// Store latest sensor data
JsonDocument sensorData;

void handleData() {
  String response;
  serializeJson(sensorData, response);
  
  Serial.println("\n=== /data endpoint called ===");
  Serial.print("Client IP: ");
  Serial.println(server.client().remoteIP());
  Serial.print("Sending response: ");
  Serial.println(response);
  Serial.println("============================\n");
  
  server.send(200, "application/json", response);
}

void connectWiFi() {
  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid, password);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\nWiFi connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

// ========== DHT22 SENSOR CODE ==========
#ifdef USE_DHT22
#include <DHT.h>

#define DHTPIN 4
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(9600);
  dht.begin();
  
  connectWiFi();
  
  server.on("/data", handleData);
  server.begin();
  Serial.println("Web server started");
}

void loop() {
  server.handleClient();
  
  delay(2000);
  
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();
  float temperatureF = dht.readTemperature(true);
  
  sensorData.clear();
  
  if (isnan(humidity) || isnan(temperature)) {
    sensorData["sensor"] = "DHT22";
    sensorData["status"] = "error";
    sensorData["message"] = "Failed to read from DHT sensor";
  } else {
    sensorData["sensor"] = "DHT22";
    sensorData["status"] = "success";
    sensorData["humidity"] = humidity;
    sensorData["temperature_c"] = temperature;
    sensorData["temperature_f"] = temperatureF;
    sensorData["timestamp"] = millis();
  }
  
  serializeJson(sensorData, Serial);
  Serial.println();
}

// ========== SOIL MOISTURE SENSOR CODE ==========
#elif defined(USE_SOIL_MOISTURE)

#define MOISTURE_AO 34
#define MOISTURE_DO 4

void setup() {
  Serial.begin(9600);
  pinMode(MOISTURE_DO, INPUT);
  
  connectWiFi();
  
  server.on("/data", handleData);
  server.begin();
  Serial.println("Web server started");
}

void loop() {
  server.handleClient();
  
  int moistureValue = analogRead(MOISTURE_AO);
  int digitalValue = digitalRead(MOISTURE_DO);
  int moisturePercent = map(moistureValue, 4095, 0, 0, 100);
  
  String status;
  if (moisturePercent < 25) {
    status = "dry";
  } else if (moisturePercent < 40) {
    status = "slightly_dry";
  } else if (moisturePercent < 60) {
    status = "adequate";
  } else if (moisturePercent < 80) {
    status = "moist";
  } else {
    status = "very_wet";
  }
  
  sensorData.clear();
  sensorData["sensor"] = "soil_moisture";
  sensorData["status"] = "success";
  sensorData["analog_value"] = moistureValue;
  sensorData["moisture_percent"] = moisturePercent;
  sensorData["moisture_status"] = status;
  sensorData["digital_value"] = digitalValue == HIGH ? "dry" : "wet";
  sensorData["timestamp"] = millis();
  
  serializeJson(sensorData, Serial);
  Serial.println();
  
  delay(1000);
}

// ========== WATER LEVEL SENSOR CODE ==========
#elif defined(USE_WATER_LEVEL)

#define WATER_LEVEL_PIN 34  // Analog pin

// Calibration values - adjust these based on your sensor readings
#define DRY_VALUE 0        // Reading when sensor is in air (dry)
#define WET_VALUE 2048     // Reading when sensor is fully submerged to the line

void setup() {
  Serial.begin(9600);
  
  connectWiFi();
  
  server.on("/data", handleData);
  server.begin();
  Serial.println("Web server started");
}

void loop() {
  server.handleClient();
  
  int waterLevelValue = analogRead(WATER_LEVEL_PIN);
  
  // Map using calibrated values
  int waterLevelPercent = map(waterLevelValue, DRY_VALUE, WET_VALUE, 0, 100);
  waterLevelPercent = constrain(waterLevelPercent, 0, 100);  // Keep within 0-100%
  
  String status;
  if (waterLevelPercent < 10) {
    status = "empty";
  } else if (waterLevelPercent < 30) {
    status = "low";
  } else if (waterLevelPercent < 60) {
    status = "medium";
  } else if (waterLevelPercent < 85) {
    status = "high";
  } else {
    status = "full";
  }
  
  sensorData.clear();
  sensorData["sensor"] = "water_level";
  sensorData["status"] = "success";
  sensorData["raw_value"] = waterLevelValue;
  sensorData["level_percent"] = waterLevelPercent;
  sensorData["level_status"] = status;
  sensorData["timestamp"] = millis();
  
  serializeJson(sensorData, Serial);
  Serial.println();
  
  delay(1000);
}

#else
#error "No sensor type defined! Select an environment: dht22_sensor, soil_moisture, or water_level"
#endif