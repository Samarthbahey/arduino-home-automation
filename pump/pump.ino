#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define FLOW_SENSOR_PIN 2  // Replace with the actual pin you have connected the flow sensor to
#define WATER_LEVEL_SENSOR1_PIN 3  // Replace with the actual pin you have connected the first water level sensor to
#define WATER_LEVEL_SENSOR2_PIN 4  // Replace with the actual pin you have connected the second water level sensor to

Adafruit_SSD1306 display(128, 64, &Wire, -1);

volatile int pulseCount = 0;
volatile int waterLevel1 = 0;
volatile int waterLevel2 = 0;

void setup() {
  Serial.begin(9600);
  attachInterrupt(digitalPinToInterrupt(FLOW_SENSOR_PIN), pulseCounter, FALLING);

  pinMode(WATER_LEVEL_SENSOR1_PIN, INPUT);
  pinMode(WATER_LEVEL_SENSOR2_PIN, INPUT);

  if (!display.begin(SSD1306_BLACK, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;)
      ;
  }

  delay(2000);  // Pause for 2 seconds
  display.clearDisplay();
  display.display();
}

void loop() {
  display.clearDisplay();

  int flowRate = pulseCount;  // Assuming the flow sensor measures pulses per second
  int waterLevelValue1 = digitalRead(WATER_LEVEL_SENSOR1_PIN);
  int waterLevelValue2 = digitalRead(WATER_LEVEL_SENSOR2_PIN);

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("Flow Rate: ");
  display.println(flowRate);

  display.setCursor(0, 16);
  display.print("Water Level 1: ");
  display.println(waterLevelValue1 == HIGH ? "HIGH" : "LOW");

  display.setCursor(0, 32);
  display.print("Water Level 2: ");
  display.println(waterLevelValue2 == HIGH ? "HIGH" : "LOW");

  display.display();

  delay(1000);  // Update every 1 second
}

void pulseCounter() {
  pulseCount++;
}
