#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define PIR_PIN 2
#define SOUND_PIN A0
#define LED_PIN 13

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

// Initialize the OLED display
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Variables for debounce
unsigned long lastPIRTime = 0;
unsigned long debounceDelay = 200;

bool sensorsEnabled = false; // Flag to track if sensors are enabled
bool lightState = false; // Flag to track the state of the light

void setup() {
  pinMode(PIR_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);

  Serial.begin(9600);
  
  // Initialize the OLED display
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }

  display.display();
  delay(2000);
  display.clearDisplay();
}

void loop() {
  // Check for input from the serial monitor
  if (Serial.available() > 0) {
    char input = Serial.read();
    if (input == '1') {
      sensorsEnabled = true;
    } else if (input == '0') {
      sensorsEnabled = false;
      lightState = false; // Turn off the light when sensors are disabled
      digitalWrite(LED_PIN, LOW); // Turn off the LED
      display.clearDisplay();
      display.display();
      Serial.println("Sensors Disabled");
      return; // Stop further execution of loop
    }
  }
  
  if (sensorsEnabled) {
    // Read the state of the PIR sensor with debounce
    if (millis() - lastPIRTime > debounceDelay) {
      int pirValue = digitalRead(PIR_PIN);
      if (pirValue == HIGH) {
        lastPIRTime = millis();
        display.clearDisplay();
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setCursor(0, 0);
        display.print("Sound Intensity: ");
        int soundValue = analogRead(SOUND_PIN);
        display.println(soundValue);
        display.println("Motion Detected!");
        display.display();
        Serial.println("Motion Detected!");
      }
    }

    // Read the intensity of the sound sensor
    int soundValue = analogRead(SOUND_PIN);

    // Display sound sensor reading on the OLED screen
    display.clearDisplay(); // Clear the OLED display
    display.setTextSize(1); // Set text size
    display.setTextColor(SSD1306_WHITE); // Set text color
    display.setCursor(0,0);
    display.print("Sound Intensity: ");
    display.println(soundValue);

    // Toggle the light based on sound sensor reading
    if (soundValue > 510) {
      if (!lightState) {
        lightState = true;
        digitalWrite(LED_PIN, HIGH); // Turn on the LED
        display.println("Light On");
        Serial.println("Light On");
      } else {
        lightState = false;
        digitalWrite(LED_PIN, LOW); // Turn off the LED
        display.println("Light Off");
        Serial.println("Light Off");
      }
    }

    display.display(); // Update the OLED display
  }
}

