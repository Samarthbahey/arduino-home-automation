#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128 // OLED display width,  in pixels
#define SCREEN_HEIGHT 64 // OLED display height, in pixels

// Declare an SSD1306 display object connected to I2C
Adafruit_SSD1306 oled(SCREEN_WIDTH, SCREEN_HEIGHT);

#define SOUND_SENSOR_PIN A0
#define PIR_SENSOR_PIN 2

int soundThreshold = 500;
int pirState = LOW;
int soundState = LOW;
bool processingEnabled = false;

void setup() {
  Serial.begin(9600);

  // Initialize OLED display with address 0x3C for 128x64
  if (!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    while (true);
  }

  delay(2000);         // Wait for initializing
  oled.clearDisplay(); // Clear display

  pinMode(LED_BUILTIN, OUTPUT); // Use the built-in LED pin
  pinMode(PIR_SENSOR_PIN, INPUT);
  pinMode(SOUND_SENSOR_PIN, INPUT);
}

void loop() {
  while (Serial.available() > 0) {
    char input = Serial.read();
    if (input == '1') {
      processingEnabled = true;
      Serial.println("Sensor processing enabled.");
    } else if (input == '0') {
      processingEnabled = false;
      Serial.println("Sensor processing disabled.");
    }
  }

  if (processingEnabled) {
    pirState = digitalRead(PIR_SENSOR_PIN);
    int soundValue = analogRead(SOUND_SENSOR_PIN);
    soundState = (soundValue > soundThreshold) ? HIGH : LOW;

    // Print sensor states to Serial Monitor
    Serial.print("PIR Sensor: ");
    Serial.println(pirState == HIGH ? "Detected" : "Not Detected");
    Serial.print("Sound Sensor: ");
    Serial.println(soundState == HIGH ? "Detected" : "Not Detected");

    // Display "TV" on OLED with increasing brightness when motion or sound is detected
    if (pirState == HIGH || soundState == HIGH) {
      displayTV();
    } else {
      oled.clearDisplay();
      oled.display();
    }
  
    // LED control
    digitalWrite(LED_BUILTIN, (pirState == HIGH || soundState == HIGH) ? HIGH : LOW);
  }
  
  delay(100);
}

// Function to display "TV" on OLED with increasing brightness
void displayTV() {
  for (int brightness = 0; brightness <= 255; brightness += 5) {
    oled.clearDisplay();
    oled.setTextSize(2);
    oled.setTextColor(WHITE);
    oled.setCursor(30, 20);
    oled.println(" TV ON ");
    oled.dim(brightness);
    oled.display();
    delay(50);
  }
}
