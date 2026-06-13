#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

#define WATER_LEVEL_SENSOR A0
#define WATER_FLOW_SENSOR 2  // Assuming the water flow sensor is connected to digital pin 2

volatile int pulseCount = 0;
float waterLevel = 0.0;

void setup() {
  Serial.begin(9600);
  pinMode(WATER_LEVEL_SENSOR, INPUT);
  pinMode(WATER_FLOW_SENSOR, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(WATER_FLOW_SENSOR), pulseCounter, FALLING);

  if (!display.begin(SSD1306_BLACK, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }

  display.display();
  delay(2000);
  display.clearDisplay();
}

void loop() {
  updateWaterLevel();
  updateDisplay();
  checkWaterLevel();  // Add the checkWaterLevel function
  delay(1000);  // Update every 1 second
}

void pulseCounter() {
  pulseCount++;
}

void updateWaterLevel() {
  int sensorValue = analogRead(WATER_LEVEL_SENSOR);
  waterLevel = map(sensorValue, 0, 1023, 0, 100);  // Map analog reading to a percentage
}

void updateDisplay() {
  display.clearDisplay();

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  
  display.setCursor(0,0);
  display.print("Water Level: ");
  display.print(waterLevel);
  display.println("%");

  display.setTextSize(1);
  display.print("Flow Count: ");
  display.println(pulseCount);

  display.display();
}

void checkWaterLevel() {
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 40);

  if (waterLevel < 50.0) {
    display.setTextColor(SSD1306_WHITE);
    display.println("Warning: Water level is LOW");
  } else {
    display.println("Water level is normal");
  }

  display.display();
  delay(3000);  // Display the warning for 3 seconds
  display.clearDisplay();
}
