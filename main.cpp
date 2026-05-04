#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <Adafruit_NeoPixel.h>

const char* ssid = "ESP32-PJU";
const char* password = "12345678";

WebServer server(80);

#define MAX_DEVICES 10

struct DataDevicePJU {
  String id;
  bool state;
  uint16_t vin;
};

DataDevicePJU devices[MAX_DEVICES];
int deviceCount = 0;

StaticJsonDocument<200> doc;

#define LED_PIN 48
#define LED_COUNT 1
Adafruit_NeoPixel led(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

int findDevice(String id) {
  for (int i = 0; i < deviceCount; i++) {
    if (devices[i].id == id) return i;
  }
  return -1;
}

void deleteDevice(String id) {
  int index = findDevice(id);
  if (index == -1) return;

  for (int i = index; i < deviceCount - 1; i++) {
    devices[i] = devices[i + 1];
  }
  deviceCount--;
}

void blinkLED(uint8_t r, uint8_t g, uint8_t b) {
  led.setPixelColor(0, led.Color(r, g, b));
  led.show();
  delay(120);
  led.clear();
  led.show();
}

String generateHTML() {
  String html = "<!DOCTYPE html><html><head>";
  html += "<meta charset='UTF-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
  html += "<meta http-equiv='refresh' content='2'>";
  html += "<style>";
  html += "body{font-family:Arial;background:#0f172a;color:white;text-align:center;}";
  html += ".card{background:#1e293b;margin:10px;padding:15px;border-radius:12px;box-shadow:0 4px 10px rgba(0,0,0,0.3);}";
  html += ".on{color:#22c55e;font-weight:bold;}";
  html += ".off{color:#ef4444;font-weight:bold;}";
  html += "button{background:#ef4444;color:white;border:none;padding:8px 12px;border-radius:6px;cursor:pointer;}";
  html += "</style></head><body>";
  html += "<h2>PJU Dashboard</h2>";

  for (int i = 0; i < deviceCount; i++) {
    html += "<div class='card'>";
    html += "<h3>" + devices[i].id + "</h3>";
    html += "<p>Status: ";
    html += devices[i].state ? "<span class='on'>ON</span>" : "<span class='off'>OFF</span>";
    html += "</p>";
    html += "<p>Vin: " + String(devices[i].vin) + " V</p>";
    html += "<form action='/delete' method='GET'>";
    html += "<input type='hidden' name='id' value='" + devices[i].id + "'>";
    html += "<button type='submit'>Delete</button>";
    html += "</form>";
    html += "</div>";
  }

  html += "</body></html>";
  return html;
}

void handleRoot() {
  server.send(200, "text/html", generateHTML());
}

void handleDelete() {
  if (server.hasArg("id")) {
    String id = server.arg("id");
    deleteDevice(id);
    Serial.print("Deleted: ");
    Serial.println(id);
    blinkLED(255, 0, 0);
  }
  server.sendHeader("Location", "/");
  server.send(303);
}

void setup() {
  Serial.begin(115200);

  led.begin();
  led.clear();
  led.show();

  WiFi.softAP(ssid, password);

  server.on("/", handleRoot);
  server.on("/delete", handleDelete);
  server.begin();

  Serial.println("READY");
  Serial.println("{\"id\":\"PJU-001\",\"state\":1,\"vin\":220}");
}

void loop() {
  server.handleClient();

  if (Serial.available()) {
    String input = Serial.readStringUntil('\n');
    input.trim();

    if (input.length() == 0) return;

    doc.clear();
    DeserializationError error = deserializeJson(doc, input);

    if (!error) {
      String id = doc["id"] | "";
      bool state = doc["state"] | 0;
      int vin = doc["vin"] | 0;

      int index = findDevice(id);

      if (index == -1 && deviceCount < MAX_DEVICES) {
        devices[deviceCount].id = id;
        devices[deviceCount].state = state;
        devices[deviceCount].vin = vin;
        deviceCount++;
      } else if (index != -1) {
        devices[index].state = state;
        devices[index].vin = vin;
      }

      Serial.print("Update: ");
      Serial.println(id);

      blinkLED(0, 255, 0);
    } else {
      Serial.println("JSON ERROR");
      blinkLED(255, 0, 0);
    }
  }
}