#include <SPI.h>
#include <MFRC522.h>
#include <Servo.h>
#include <TimerOne.h>

#define RFID_SS_PIN 53
#define PIR_PIN 2
#define TRIGGER_PIN 3
#define ECHO_PIN 4
#define SERVO_PIN 9

MFRC522 mfrc522(RFID_SS_PIN, 255); // 255: no RST pin
Servo lockServo;

// Define the RFID tag's UID
byte masterUID[] = {0x83, 0x2C, 0x2E, 0x36};
byte userUID[] = {0x5A, 0xB9, 0x5B, 0xBF}; // Add more user UIDs as needed

bool doorUnlocked = false;
bool rfidEnabled = false;
bool ultrasonicEnabled = false;
bool pirEnabled = false;
unsigned long doorLockTime = 0;

void setup() {
  Serial.begin(9600);
  SPI.begin();
  mfrc522.PCD_Init();
  pinMode(PIR_PIN, INPUT);
  pinMode(TRIGGER_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  lockServo.attach(SERVO_PIN); // Attach servo to pin 9
  lockServo.write(0);          // Initially lock the door
  Timer1.initialize(1000000);  // Initialize Timer1 to 1 second intervals
  Timer1.attachInterrupt(lockDoorTimer); // Attach the lockDoorTimer function to Timer1
}

void loop() {
  if (Serial.available() > 0) {
    int command = Serial.parseInt();
    if (command == -1) {
      rfidEnabled = false;
      ultrasonicEnabled = false;
      pirEnabled = false;
      Serial.println("All sensors disabled.");
    } else if (command == 0) {
      // Do nothing, keep the current sensor configuration
      Serial.println("All sensors remain unchanged.");
    } else if (command == 1) {
      rfidEnabled = true;
      Serial.println("RFID sensor enabled.");
    } else if (command == 2) {
      ultrasonicEnabled = true;
      Serial.println("Ultrasonic sensor enabled.");
    } else if (command == 3) {
      pirEnabled = true;
      Serial.println("PIR sensor enabled.");
    } else if (command == 11) {
      rfidEnabled = true;
      ultrasonicEnabled = true;
      pirEnabled = true;
      Serial.println("All sensors enabled.");
    }
  }

  // Check for motion from any enabled sensor
  if (!doorUnlocked && (rfidEnabled || ultrasonicEnabled || pirEnabled)) {
    if (rfidEnabled && checkRFID()) {
      unlockDoor("RFID");
    } else if (ultrasonicEnabled && checkUltrasonicMotion()) {
      unlockDoor("Ultrasonic");
    } else if (pirEnabled && checkPIRMotion()) {
      unlockDoor("PIR");
    }
  }

  // Check if it's time to lock the door
  if (doorUnlocked && millis() - doorLockTime >= 5000) { // Lock the door after 5 seconds (adjust as needed)
    lockDoor();
  }
}

bool checkRFID() {
  // Look for new RFID cards
  if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
    // Read the UID of the card
    byte *uid = mfrc522.uid.uidByte;
    
    // Compare with master UID or user UIDs
    if (compareUID(uid, masterUID, 4) || compareUID(uid, userUID, 4)) {
      delay(2000); // Keep the door unlocked for 2 seconds
      return true;
    } 
    else {
      // Invalid card
      delay(2000); // Delay to indicate invalid card
      return false;
    }
  }
  return false;
}

bool compareUID(byte *uid1, byte *uid2, int size) {
  for (int i = 0; i < size; i++) {
    if (uid1[i] != uid2[i]) {
      return false;
    }
  }
  return true; // If all bytes match, return true
}

bool checkUltrasonicMotion() {
  digitalWrite(TRIGGER_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIGGER_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIGGER_PIN, LOW);
  
  long duration = pulseIn(ECHO_PIN, HIGH);
  float distance = (duration * 0.0343) / 2; // Calculate distance in cm
  
  // Adjust the threshold distance according to your setup
  if (distance < 5) { // If an object is detected within 10cm
    return true;
  } else {
    return false;
  }
}

bool checkPIRMotion() {
  if (digitalRead(PIR_PIN) == HIGH) {
    return true;
  } else {
    return false;
  }
}

void unlockDoor(String reason) {
  Serial.println("Door opened due to: " + reason);
  Serial.println("Door opened.");
  lockServo.write(90); // Unlock the door
  doorUnlocked = true;
  doorLockTime = millis(); // Record the time the door was unlocked
}

void lockDoor() {
  Serial.println("Door locked.");
  lockServo.write(0); // Lock the door
  doorUnlocked = false;
}

void lockDoorTimer() {
  // Check if the door is unlocked and if it's time to lock it
  if (doorUnlocked && millis() - doorLockTime >= 5000) { // Lock the door after 5 seconds (adjust as needed)
    lockDoor();
  }
}
