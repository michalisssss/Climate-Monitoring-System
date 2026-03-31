// Circuit -> https://wokwi.com/projects/416284734805234689

/** @mainpage Climate Monitoring System
 * @file CMS.ino
 * @brief Firmware for a climate monitoring system that integrates sensors, relays, WiFi connectivity, and an ILI9341 display for output visualization. 
 * @author Michail Tsakiris
 * @bug No known bugs.
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>

/** @defgroup Pin Definitions */
/*@{*/
/** @brief Pin connected to TFT display (CS). */
#define TFT_CS 15
/** @brief Pin connected to TFT display (DC). */
#define TFT_DC 2
/** @brief Pin connected to the DHT22 sensor. */
#define DHTPIN 12
/** @brief Pin connected to Relay 1. */
#define RELAY1_PIN 26
/** @brief Pin connected to Relay 2. */
#define RELAY2_PIN 27
/** @brief Pin connected to Relay 3. */
#define RELAY3_PIN 33
/** @brief Pin connected to the photoresistor. */
#define PHOTO_PIN 25
/*@}*/

/** @defgroup WiFi MQTT Configuration */
/*@{*/
/** @brief WiFi SSID. */
const char* ssid = "Wokwi-GUEST";
/** @brief WiFi password. */
const char* password = "";
/** @brief MQTT broker address. */
const char* mqtt_server = "broker.hivemq.com";
/** @brief MQTT topic for sensor data. */
const char* mqtt_topic = "iot/sensor_data";
/*@}*/

/** @defgroup Sensor Variables */
/*@{*/
/** @brief Stores the temperature read by the DHT sensor. */
float temperature = 0.0;
/** @brief Stores the humidity read by the DHT sensor. */
float humidity = 0.0;
/** @brief Stores the brightness level (HIGH or LOW) read by the photoresistor. */
int brightness = LOW;
/** @brief Stores the status of Relay 1 ("ON" or "OFF"). */
const char* relay1Status = "OFF";
/** @brief Stores the status of Relay 2 ("ON" or "OFF"). */
const char* relay2Status = "OFF";
/** @brief Stores the status of Relay 3 ("ON" or "OFF"). */
const char* relay3Status = "OFF";
/*@}*/

/** @defgroup Objects */
/*@{*/
/** @brief JSON formatted payload for MQTT. */
String payload = "";
/** @brief DHT sensor object. */
DHT dht(DHTPIN, DHT22);
/** @brief TFT display object. */
Adafruit_ILI9341 tft = Adafruit_ILI9341(TFT_CS, TFT_DC);
/** @brief WiFi client object. */
WiFiClient espClient;
/** @brief MQTT client object. */
PubSubClient client(espClient);
/*@}*/

/** 
 * @brief Connects the ESP32 to the specified WiFi network.
 * @details Displays the connection status on the TFT screen and provides feedback via the serial monitor.
 */
void setup_wifi() {
  tft.setCursor(10, 10);
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.print("Connecting to ");
  tft.println(ssid);
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
    tft.print(".");
  }
  
  // Clear "Connecting to WiFi..." text
  tft.fillRect(10, 10, 300, 30, ILI9341_BLACK);
  
  // Display WiFi connection status
  tft.setCursor(10, 10);
  tft.setTextColor(ILI9341_GREEN);
  tft.setTextSize(2);
  tft.println("WiFi Connected!");
  tft.setCursor(10, 40);
  tft.println("IP address: ");
  tft.print(WiFi.localIP());
  delay(2000);
  
  // Clear screen for the main UI
  tft.fillScreen(ILI9341_BLACK);
}

/**
 * @brief Reconnects the ESP32 to the MQTT broker if the connection is lost.
 * @details Continuously attempts reconnection until successful, providing feedback via the serial monitor.
 */
void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    if (client.connect("ESP32Client")) {
      Serial.println("connected");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

/**
 * @brief Draws the static UI layout on the TFT screen.
 * @details Creates sections for temperature, humidity, brightness, and relay statuses.
 */
void drawStaticUI() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);

  tft.setCursor(10, 10);
  tft.print("Temperature: ");
  tft.setCursor(10, 50);
  tft.print("Humidity: ");
  tft.setCursor(10, 90);
  tft.print("Brightness: ");
  tft.setCursor(10, 130);
  tft.print("Relay1: ");
  tft.setCursor(10, 170);
  tft.print("Relay2: ");
  tft.setCursor(10, 210);
  tft.print("Relay3: ");
}

/**
 * @brief Updates the TFT screen with sensor data.
 * @details Refreshes the display with the latest sensor readings and relay statuses. 
 * @param[in] temperature first float
 * @param[in] humidity second float
 * @param[in] brightness third int
 * @param[in] relay1Status fourth const char*
 * @param[in] relay2Status fifth const char*
 * @param[in] relay3Status sixth const char*
 */
void updateDisplay(float temperature, float humidity, int brightness, const char* relay1Status, const char* relay2Status, const char* relay3Status) {
  // Clear previous data
  tft.fillRect(160, 10, 150, 30, ILI9341_BLACK); // Temperature
  tft.fillRect(160, 50, 150, 30, ILI9341_BLACK); // Humidity
  tft.fillRect(160, 90, 150, 30, ILI9341_BLACK); // Brightness
  tft.fillRect(160, 130, 150, 30, ILI9341_BLACK); // Relay1
  tft.fillRect(160, 170, 150, 30, ILI9341_BLACK); // Relay2
  tft.fillRect(160, 210, 150, 30, ILI9341_BLACK); // Relay3

  // Display temperature
  tft.setCursor(160, 10);
  tft.setTextColor(ILI9341_RED);
  tft.print(temperature, 1);
  tft.print(" "); 
  tft.print("C"); 

  // Display humidity
  tft.setCursor(160, 50);
  tft.setTextColor(ILI9341_BLUE);
  tft.print(humidity, 1);
  tft.print(" "); 
  tft.print("%");

  // Display brightness
  tft.setCursor(160, 90);
  tft.setTextColor(ILI9341_YELLOW);
  tft.print(brightness == HIGH ? "Light" : "Dark");

  // Display status of relay1
  tft.setCursor(160, 130);
  tft.setTextColor(ILI9341_GREEN);
  tft.print(relay1Status);

  // Display status of relay2
  tft.setCursor(160, 170);
  tft.setTextColor(ILI9341_GREEN);
  tft.print(relay2Status);

  // Display status of relay3
  tft.setCursor(160, 210);
  tft.setTextColor(ILI9341_GREEN);
  tft.print(relay3Status);
}

/**
 * @brief Runs once at startup.
 * @details Initializes peripherals, connects to WiFi, and prepares the UI.
 */
void setup() {
  Serial.begin(115200);

  // Initialize TFT screen 
  tft.begin();
  tft.setRotation(0);

  // Initialize DHT sensor
  dht.begin();

  // Initialize WiFi connection 
  setup_wifi();
  client.setServer(mqtt_server, 1883);

  drawStaticUI();

  // Initialize relays
  pinMode(RELAY1_PIN, OUTPUT);
  digitalWrite(RELAY1_PIN, LOW);

  pinMode(RELAY2_PIN, OUTPUT);
  digitalWrite(RELAY2_PIN, LOW);

  pinMode(RELAY3_PIN, OUTPUT);
  digitalWrite(RELAY3_PIN, LOW);

  // Initialize photoresistor
  pinMode(PHOTO_PIN, INPUT);

  tft.setCursor(10, 250);
  tft.setTextColor(ILI9341_GREEN);
  tft.setTextSize(2);
  tft.println("System Ready!");
}

/**
 * @brief Main execution loop.
 * @details Reads sensors, controls relays, updates display, and sends MQTT data.
 */
void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  humidity = dht.readHumidity();
  temperature = dht.readTemperature();
  brightness = digitalRead(PHOTO_PIN);

  // Control relay1 based on temperature
  if (temperature > 30.0) {
    digitalWrite(RELAY1_PIN, HIGH);
  } else {
    digitalWrite(RELAY1_PIN, LOW);
  }

  // Control relay2 based on humidity level
  if (humidity > 60.0) {
    digitalWrite(RELAY2_PIN, HIGH);
  } else {
    digitalWrite(RELAY2_PIN, LOW);
  }

  // Control relay3 based on brightness level
  if (brightness == HIGH) {
    digitalWrite(RELAY3_PIN, HIGH);
  } else {
    digitalWrite(RELAY3_PIN, LOW);
  }

  relay1Status = digitalRead(RELAY1_PIN) == HIGH ? "ON" : "OFF";
  relay2Status = digitalRead(RELAY2_PIN) == HIGH ? "ON" : "OFF";
  relay3Status = digitalRead(RELAY3_PIN) == HIGH ? "ON" : "OFF";

  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("Failed to read from DHT sensor!");
    return;
  }

  // Create a JSON formatted string to send via MQTT
  payload = "{";
  payload += "\"temperature\": " + String(temperature) + ",";
  payload += "\"humidity\": " + String(humidity) + ",";
  payload += "\"brightness\": " + String(brightness) + ",";
  payload += "\"relay1\": \"" + String(relay1Status) + "\",";
  payload += "\"relay2\": \"" + String(relay2Status) + "\",";
  payload += "\"relay3\": \"" + String(relay3Status) + "\"";
  payload += "}";

  // Publish the JSON payload
  Serial.print("Publishing message: ");
  Serial.println(payload);
  client.publish(mqtt_topic, payload.c_str());

  // Updates display
  updateDisplay(temperature, humidity, brightness, relay1Status, relay2Status, relay3Status);

  // Waits 5 seconds
  delay(5000);
}
