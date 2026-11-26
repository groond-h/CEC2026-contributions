#include <WiFi.h>
#include <HTTPClient.h>

// network info
const char* ssid = "ssid";
const char* wifi_password = "password";

// server info
// assume windows: run ipconfig in the terminal of the server to get the IPv4 address 
// the port of the server should be 5000 
// (e.g. http://192.168.1.100:5000/api/data)
const char* serverUrl = "http://192.168.200.116:5000/api/data";

// timing info
unsigned long previousMillis = 0;
const long interval = 500; // 0.5 seconds (500 milliseconds)

int simulatedSensorData;
// simulate data
float readSensorData() {
  if (simulatedSensorData == 255){
    simulatedSensorData = 0;
  }
  else {
    simulatedSensorData += 1;
  }
  return simulatedSensorData; 
}

void sendSensorData() {
  HTTPClient http;

  // Read current sensor value
  float sensorValue = readSensorData();

  // Create a JSON payload
  String jsonPayload = "{\"sensor_val\":" + String(sensorValue, 2) + "}";

  // Initialize HTTP POST request
  http.begin(serverUrl);
  http.addHeader("Content-Type", "application/json");

  // Send the HTTP POST request
  int httpResponseCode = http.POST(jsonPayload);

  // Check the response code from the server
  if (httpResponseCode > 0) {
    Serial.print("Data sent: ");
    Serial.print(jsonPayload);
    Serial.print(" | HTTP Response code: ");
    Serial.println(httpResponseCode);
  } else {
    Serial.print("Error sending POST: ");
    Serial.println(httpResponseCode);
  }

  // Free resources
  http.end();
}

void setup() {
  Serial.begin(115200);
  delay(1000); // Small pause for Serial Monitor initialization

  simulatedSensorData = 0;
  
  // connect to wifi
  Serial.print("Connecting to Wi-Fi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, wifi_password);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWi-Fi Connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}

void loop() {
  unsigned long currentMillis = millis();

  // Non-blocking timer: triggers every 500 ms
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;

    // Send data only if Wi-Fi remains connected
    if (WiFi.status() == WL_CONNECTED) {
      sendSensorData();
    } else {
      Serial.println("Wi-Fi disconnected. Reconnecting...");
      WiFi.reconnect();
    }
  }
}
