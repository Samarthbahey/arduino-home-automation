#include <WiFi.h>
#include <EEPROM.h>

const char* ssid = "Redmi Note 9 Pro Max";
const char* password = "patanahin";

const int numLeds = 5;
const int analogPin = 34;
const int ledPins[numLeds] = {2, 4, 5, 18, 19};
const int telecommandPort = 80;

WiFiServer server(telecommandPort);

int thresholds[numLeds - 1] = {100, 300, 500, 700};
int brightness[numLeds] = {0};

void setup() {
  Serial.begin(115200);
  delay(100);

  for (int i = 0; i < numLeds; i++) {
    pinMode(ledPins[i], OUTPUT);
  }

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Connecting to WiFi...");
  }
  Serial.println("Connected to WiFi");

  server.begin();

  // Read thresholds from EEPROM
  for (int i = 0; i < numLeds - 1; i++) {
    EEPROM.begin(sizeof(int));
    EEPROM.get(i * sizeof(int), thresholds[i]);
    EEPROM.end();
  }
}

void loop() {
  WiFiClient client = server.available();

  if (client) {
    while (client.connected()) {
      if (client.available()) {
        String command = client.readStringUntil('\r');
        client.flush();

        if (command.startsWith("SET_THRESHOLD")) {
          int index = command.substring(14, 15).toInt();
          int value = command.substring(16).toInt();

          if (index >= 0 && index < numLeds - 1) {
            thresholds[index] = value;
            // Write thresholds to EEPROM
            EEPROM.begin(sizeof(int));
            EEPROM.put(index * sizeof(int), thresholds[index]);
            EEPROM.commit();
            EEPROM.end();
            Serial.println("Threshold updated.");
          }
        }
      }
    }
    client.stop();
  }

  int lightIntensity = analogRead(analogPin);

  for (int i = 0; i < numLeds; i++) {
    if (lightIntensity >= thresholds[i]) {
      brightness[i] = 255;
    } else {
      brightness[i] = 0;
    }
  }

  for (int i = 0; i < numLeds; i++) {
    analogWrite(ledPins[i], brightness[i]);
  }

  delay(100);
}
