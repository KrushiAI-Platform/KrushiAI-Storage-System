
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// =====================================================
// WIFI CONFIGURATION
// =====================================================

const char* WIFI_SSID = "Redmi 13C 5G";
const char* WIFI_PASSWORD = "Akshu@123";

const char* SERVER_IP = "10.52.119.109";
const int SERVER_PORT = 3000;

// =====================================================
// SERVER URLS
// =====================================================

String CONFIG_URL =
  "http://" + String(SERVER_IP) +
  ":" + String(SERVER_PORT) +
  "/api/esp32/config";

String SENSOR_URL =
  "http://" + String(SERVER_IP) +
  ":" + String(SERVER_PORT) +
  "/api/sensor";

// =====================================================
// PIN CONFIGURATION
// =====================================================

#define DHT_PIN 4
#define DHT_TYPE DHT11

#define MQ_PIN 34

#define BUZZER_PIN 14
#define GREEN_LED_PIN 26
#define RED_LED_PIN 33
#define RELAY_PIN 25

// =====================================================
// RELAY LOGIC
// =====================================================

#define RELAY_ON LOW
#define RELAY_OFF HIGH

// =====================================================
// LCD CONFIGURATION
// =====================================================

// Change 0x27 to 0x3F if required.

LiquidCrystal_I2C lcd(0x27, 16, 2);

// =====================================================
// DHT SENSOR
// =====================================================

DHT dht(DHT_PIN, DHT_TYPE);

// =====================================================
// CROP CONFIGURATION
// =====================================================

bool cropSelected = false;

String selectedCrop = "";

float temperatureMin = 0;
float temperatureMax = 0;

float humidityMin = 0;
float humidityMax = 0;

float gasMax = 500;

// =====================================================
// SENSOR VALUES
// =====================================================

float temperature = 0;
float humidity = 0;

int gasValue = 0;

bool sensorValid = false;

// =====================================================
// SYSTEM STATUS
// =====================================================

String systemStatus = "NO CROP SELECTED";

// =====================================================
// DEVICE STATES
// =====================================================

bool fanState = false;
bool relayState = false;

bool greenLedState = false;
bool redLedState = false;
bool buzzerState = false;

// =====================================================
// TIMERS
// =====================================================

unsigned long lastWiFiAttempt = 0;
unsigned long lastConfigCheck = 0;
unsigned long lastSensorRead = 0;
unsigned long lastSensorSend = 0;

const unsigned long WIFI_INTERVAL = 10000;
const unsigned long CONFIG_INTERVAL = 2000;
const unsigned long SENSOR_INTERVAL = 2500;
const unsigned long SEND_INTERVAL = 3000;

// =====================================================
// FUNCTION DECLARATIONS
// =====================================================

void connectWiFi();
void getCropConfiguration();
void readSensors();
void evaluateSystem();
void sendSensorData();

void setSafe();
void setDanger();
void turnAllDevicesOff();
void updateLCD();

// =====================================================
// SETUP
// =====================================================

void setup() {

  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("================================");
  Serial.println(" KRUSHIAI STORAGE MONITORING");
  Serial.println("================================");

  // Hardware pins

  pinMode(MQ_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);

  // Initial safe hardware state

  digitalWrite(GREEN_LED_PIN, LOW);
  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(RELAY_PIN, RELAY_OFF);

  // Start sensors

  dht.begin();

  // Start LCD

  Wire.begin(21, 22);

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("KRUSHIAI SYSTEM");

  lcd.setCursor(0, 1);
  lcd.print("Starting...");

  delay(1500);

  // Wi-Fi station mode

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.persistent(false);

  connectWiFi();

  lcd.clear();

  Serial.println("[SYSTEM] Hardware initialized");
}

// =====================================================
// WIFI CONNECTION
// =====================================================

void connectWiFi() {

  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  Serial.println("[WIFI] Connecting...");

  // Do not repeatedly disconnect an active attempt.
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long startAttempt = millis();

  while (
    WiFi.status() != WL_CONNECTED &&
    millis() - startAttempt < 12000
  ) {

    delay(300);
    Serial.print(".");
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {

    Serial.println("[WIFI] CONNECTED");

    Serial.print("[WIFI] ESP32 IP: ");
    Serial.println(WiFi.localIP());

  } else {

    Serial.println("[WIFI] CONNECTION FAILED");
    Serial.println("[WIFI] Will retry automatically");
  }
}

// =====================================================
// MAIN LOOP
// =====================================================

void loop() {

  unsigned long now = millis();

  // Wi-Fi reconnection

  if (WiFi.status() != WL_CONNECTED) {

    if (now - lastWiFiAttempt >= WIFI_INTERVAL) {

      lastWiFiAttempt = now;
      connectWiFi();
    }
  }

  // Read sensors independently of Wi-Fi

  if (now - lastSensorRead >= SENSOR_INTERVAL) {

    lastSensorRead = now;
    readSensors();
  }

  // Get crop configuration

  if (
    WiFi.status() == WL_CONNECTED &&
    now - lastConfigCheck >= CONFIG_INTERVAL
  ) {

    lastConfigCheck = now;
    getCropConfiguration();
  }

  // Send sensor values

  if (
    WiFi.status() == WL_CONNECTED &&
    now - lastSensorSend >= SEND_INTERVAL
  ) {

    lastSensorSend = now;
    sendSensorData();
  }

  delay(20);
}

// =====================================================
// GET CROP CONFIGURATION
// =====================================================

void getCropConfiguration() {

  HTTPClient http;

  http.setTimeout(2500);

  if (!http.begin(CONFIG_URL)) {
    return;
  }

  int code = http.GET();

  if (code == HTTP_CODE_OK) {

    String response = http.getString();

    DynamicJsonDocument doc(2048);

    DeserializationError error =
      deserializeJson(doc, response);

    if (!error) {

      if (
        doc["crop"].isNull() ||
        doc["thresholds"].isNull()
      ) {

        cropSelected = false;
        selectedCrop = "";

        systemStatus = "NO CROP SELECTED";

        turnAllDevicesOff();

      } else {

        String newCrop =
          doc["thresholds"]["name"] |
          doc["crop"].as<String>();

        temperatureMin =
          doc["thresholds"]["temperature"]["min"] | 0.0;

        temperatureMax =
          doc["thresholds"]["temperature"]["max"] | 0.0;

        humidityMin =
          doc["thresholds"]["humidity"]["min"] | 0.0;

        humidityMax =
          doc["thresholds"]["humidity"]["max"] | 0.0;

        gasMax =
          doc["thresholds"]["gas"]["max"] | 500.0;

        selectedCrop = newCrop;
        cropSelected = true;

        Serial.print("[CONFIG] Selected crop: ");
        Serial.println(selectedCrop);

        if (sensorValid) {
          evaluateSystem();
        }
      }
    }
  }

  http.end();
}

// =====================================================
// READ SENSORS
// =====================================================

void readSensors() {

  float newTemperature = dht.readTemperature();
  float newHumidity = dht.readHumidity();

  if (
    isnan(newTemperature) ||
    isnan(newHumidity)
  ) {

    Serial.println("[ERROR] DHT11 reading failed");

    sensorValid = false;

    turnAllDevicesOff();

    systemStatus = "DHT ERROR";

    updateLCD();

    return;
  }

  temperature = newTemperature;
  humidity = newHumidity;

  gasValue = analogRead(MQ_PIN);

  sensorValid = true;

  if (cropSelected) {
    evaluateSystem();
  } else {
    systemStatus = "NO CROP SELECTED";
    turnAllDevicesOff();
  }

  // Serial Monitor

  Serial.println();
  Serial.println("================================");

  Serial.print("Crop: ");
  Serial.println(
    cropSelected ? selectedCrop : "NONE"
  );

  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.println(" C");

  Serial.print("Humidity: ");
  Serial.print(humidity);
  Serial.println(" %");

  Serial.print("MQ Gas: ");
  Serial.println(gasValue);

  Serial.print("STATUS: ");
  Serial.println(systemStatus);

  Serial.print("GREEN LED: ");
  Serial.println(greenLedState ? "ON" : "OFF");

  Serial.print("RED LED: ");
  Serial.println(redLedState ? "ON" : "OFF");

  Serial.print("BUZZER: ");
  Serial.println(buzzerState ? "ON" : "OFF");

  Serial.print("RELAY/FAN: ");
  Serial.println(relayState ? "ON" : "OFF");

  Serial.println("================================");

  updateLCD();
}

// =====================================================
// EVALUATE SAFE / DANGER
// =====================================================

void evaluateSystem() {

  bool danger = false;

  if (
    temperature < temperatureMin ||
    temperature > temperatureMax
  ) {
    danger = true;
  }

  if (
    humidity < humidityMin ||
    humidity > humidityMax
  ) {
    danger = true;
  }

  if (gasValue > gasMax) {
    danger = true;
  }

  if (danger) {

    systemStatus = "DANGER";
    setDanger();

  } else {

    systemStatus = "SAFE";
    setSafe();
  }
}

// =====================================================
// SAFE CONDITION
// =====================================================

void setSafe() {

  digitalWrite(GREEN_LED_PIN, HIGH);
  digitalWrite(RED_LED_PIN, LOW);

  noTone(BUZZER_PIN);

  digitalWrite(RELAY_PIN, RELAY_OFF);

  greenLedState = true;
  redLedState = false;
  buzzerState = false;
  relayState = false;
  fanState = false;
}

// =====================================================
// DANGER CONDITION
// =====================================================

void setDanger() {

  digitalWrite(GREEN_LED_PIN, LOW);
  digitalWrite(RED_LED_PIN, HIGH);

  tone(BUZZER_PIN, 2000);

  digitalWrite(RELAY_PIN, RELAY_ON);

  greenLedState = false;
  redLedState = true;
  buzzerState = true;
  relayState = true;
  fanState = true;
}

// =====================================================
// TURN ALL DEVICES OFF
// =====================================================

void turnAllDevicesOff() {

  digitalWrite(GREEN_LED_PIN, LOW);
  digitalWrite(RED_LED_PIN, LOW);

  noTone(BUZZER_PIN);

  digitalWrite(RELAY_PIN, RELAY_OFF);

  greenLedState = false;
  redLedState = false;
  buzzerState = false;
  relayState = false;
  fanState = false;
}

// =====================================================
// LCD DISPLAY
// =====================================================

void updateLCD() {

  lcd.clear();

  lcd.setCursor(0, 0);

  if (!cropSelected) {
    lcd.print("No Crop Selected");
  } else {
    lcd.print(selectedCrop.substring(0, 16));
  }

  lcd.setCursor(0, 1);

  if (!sensorValid) {
    lcd.print("DHT SENSOR ERROR");
  } else if (systemStatus == "SAFE") {
    lcd.print("SAFE T:");
    lcd.print(temperature, 1);
    lcd.print("C");
  } else if (systemStatus == "DANGER") {
    lcd.print("DANGER T:");
    lcd.print(temperature, 1);
    lcd.print("C");
  } else {
    lcd.print("Waiting...");
  }
}

// =====================================================
// SEND SENSOR DATA
// =====================================================

void sendSensorData() {

  if (!sensorValid) {
    return;
  }

  HTTPClient http;

  http.setTimeout(2500);

  if (!http.begin(SENSOR_URL)) {
    return;
  }

  http.addHeader(
    "Content-Type",
    "application/json"
  );

  DynamicJsonDocument doc(1024);

  doc["temperature"] = temperature;
  doc["humidity"] = humidity;
  doc["gas"] = gasValue;

  doc["status"] = systemStatus;

  doc["fan"] = fanState;
  doc["relay"] = relayState;

  doc["greenLed"] = greenLedState;
  doc["redLed"] = redLedState;
  doc["buzzer"] = buzzerState;

  String jsonData;

  serializeJson(doc, jsonData);

  Serial.println("[SEND] Sending sensor data");

  int code = http.POST(jsonData);

  Serial.print("[SEND] HTTP Code: ");
  Serial.println(code);

  if (code > 0) {

    Serial.println("[SEND] Data sent successfully");

  } else {

    Serial.print("[SEND] Error: ");
    Serial.println(http.errorToString(code));
  }

  http.end();
}
