#include <TinyGPS++.h>
#include <DFRobot_BMX160.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>

// Define the serial ports
#define GPSBaud 9600

TinyGPSPlus gps;
DFRobot_BMX160 bmx160;
Adafruit_BME280 bme;

// Gas sensor settings
const int gasSensorPin = A0;
float sensorValue = 0;
float sensorVoltage = 0;
float sensorResistance = 0;
const float RLOAD = 10.0; // Load resistor value in kOhms

// Calibration parameters
const float VOC_Calibration = 0.1;
const float CO_Calibration = 0.2;
const float Ethanol_Calibration = 0.15;
const float H2_Calibration = 0.3;
const float NH3_Calibration = 0.25;
const float CH4_Calibration = 0.35;

// Sea level pressure for altitude calculation
#define SEALEVELPRESSURE_HPA (1013.25)

// Timing variables
unsigned long lastSendTime = 0;
const unsigned long sendInterval = 5000; // 5 seconds

void setup() {
  Serial.begin(115200);
  Serial1.begin(GPSBaud);
  Serial2.begin(9600);

  // Send initial hello message
  Serial2.println("Hello from Cansat");

  Serial.println(F("Initializing sensors..."));

  // Initialize BMX160
  if (!bmx160.begin()) {
    Serial.println("BMX160 Initialization Failed");
    while (1);
  }

  // Initialize BME280
  if (!bme.begin(0x76)) {
    Serial.println("Could not find a valid BME280 sensor, check wiring!");
    while (1);
  }
  
  Serial.println(F("Sensors initialized."));
}

void loop() {
  // Process GPS data
  while (Serial1.available() > 0) {
    gps.encode(Serial1.read());
  }

  // Check if it's time to send data
  unsigned long currentMillis = millis();
  if (currentMillis - lastSendTime >= sendInterval) {
    lastSendTime = currentMillis;
    sendData();
  }
}

// Declare variables globally
sBmx160SensorData_t magnetometer, gyroscope, accelerometer;
float VOC_Concentration, CO_Concentration, Ethanol_Concentration, H2_Concentration;
float NH3_Concentration, CH4_Concentration;
float temperature, pressure, humidity, bmeAltitude;

void sendData() {
  // Create an empty data string
  String data = "";

  // GPS Data
  data += "== GPS Data ==\n";
  data += "Status: " + String(gps.location.isValid() ? "OK" : "Not Detected") + "\n";
  data += "Latitude: " + (gps.location.isValid() ? String(gps.location.lat(), 6) : "INVALID") + "\n";
  data += "Longitude: " + (gps.location.isValid() ? String(gps.location.lng(), 6) : "INVALID") + "\n";
  data += "Altitude: " + (gps.altitude.isValid() ? String(gps.altitude.meters()) : "INVALID") + " m\n";
  data += "HDOP: " + (gps.hdop.isValid() ? String(gps.hdop.value()) : "INVALID") + "\n";
  data += "Satellites: " + (gps.satellites.isValid() ? String(gps.satellites.value()) : "INVALID") + "\n";
  data += "Speed: " + (gps.speed.isValid() ? String(gps.speed.kmph()) : "INVALID") + " km/h\n";
  data += "\n";

  // BMX160 Data
  data += "== BMX160 Data ==\n";
  bmx160.getAllData(&magnetometer, &gyroscope, &accelerometer);

  bool bmx160Status = (magnetometer.x != 0 || gyroscope.x != 0 || accelerometer.x != 0);

  if (bmx160Status) {
    float pitch = atan2(accelerometer.y, sqrt(accelerometer.x * accelerometer.x + accelerometer.z * accelerometer.z)) * 180.0 / PI;
    float roll = atan2(-accelerometer.x, accelerometer.z) * 180.0 / PI;
    float yaw = atan2(magnetometer.y, magnetometer.x) * 180.0 / PI;
    if (yaw < 0) yaw += 360.0; // Normalize yaw to 0-360 degrees

    data += "Pitch: " + String(pitch) + " deg\n";
    data += "Roll: " + String(roll) + " deg\n";
    data += "Yaw: " + String(yaw) + " deg\n";
    data += "Accelerometer X: " + String(accelerometer.x) + " m/s^2\n";
    data += "Accelerometer Y: " + String(accelerometer.y) + " m/s^2\n";
    data += "Accelerometer Z: " + String(accelerometer.z) + " m/s^2\n";
    data += "Gyroscope X: " + String(gyroscope.x) + " deg/s\n";
    data += "Gyroscope Y: " + String(gyroscope.y) + " deg/s\n";
    data += "Gyroscope Z: " + String(gyroscope.z) + " deg/s\n";
    data += "Magnetometer X: " + String(magnetometer.x) + " μT\n";
    data += "Magnetometer Y: " + String(magnetometer.y) + " μT\n";
    data += "Magnetometer Z: " + String(magnetometer.z) + " μT\n";
  } else {
    data += "BMX160 Status: Not Detected\n";
  }
  data += "\n";

  // Gas Sensor Data
  data += "== Gas Sensor Data ==\n";
  sensorValue = analogRead(gasSensorPin);
  sensorVoltage = sensorValue * (5.0 / 1023.0);
  sensorResistance = ((5.0 * RLOAD) / sensorVoltage) - RLOAD;

  VOC_Concentration = sensorResistance * VOC_Calibration;
  CO_Concentration = sensorResistance * CO_Calibration;
  Ethanol_Concentration = sensorResistance * Ethanol_Calibration;
  H2_Concentration = sensorResistance * H2_Calibration;
  NH3_Concentration = sensorResistance * NH3_Calibration;
  CH4_Concentration = sensorResistance * CH4_Calibration;

  data += "VOC: " + String(VOC_Concentration) + " ppm\n";
  data += "CO: " + String(CO_Concentration) + " ppm\n";
  data += "Ethanol: " + String(Ethanol_Concentration) + " ppm\n";
  data += "H2: " + String(H2_Concentration) + " ppm\n";
  data += "NH3: " + String(NH3_Concentration) + " ppm\n";
  data += "CH4: " + String(CH4_Concentration) + " ppm\n";

  float indicativeAQI = (CO_Concentration * 1.1) + (NH3_Concentration * 0.5) + 
                        (VOC_Concentration * 0.3) + (CH4_Concentration * 0.2);

  data += "Indicative AQI: " + String(indicativeAQI) + "\n";
  data += "\n";

  // BME280 Data
  data += "== BME280 Data ==\n";
  temperature = bme.readTemperature();
  pressure = bme.readPressure() / 100.0F;
  humidity = bme.readHumidity();
  bmeAltitude = bme.readAltitude(SEALEVELPRESSURE_HPA);

  data += "Temperature: " + String(temperature) + " *C\n";
  data += "Pressure: " + String(pressure) + " hPa\n";
  data += "Humidity: " + String(humidity) + " %\n";  
  data += "Altitude: " + String(bmeAltitude) + " m\n";
  data += "\n";

  // Comma-separated array of data
  String csvData = "";

  // GPS Data
  csvData += String(gps.location.isValid() ? gps.location.lat() : 0.0) + ",";
  csvData += String(gps.location.isValid() ? gps.location.lng() : 0.0) + ",";
  csvData += String(gps.altitude.isValid() ? gps.altitude.meters() : 0.0) + ",";
  csvData += String(gps.hdop.isValid() ? gps.hdop.value() : 0.0) + ",";
  csvData += String(gps.satellites.isValid() ? gps.satellites.value() : 0.0) + ",";
  csvData += String(gps.speed.isValid() ? gps.speed.kmph() : 0.0) + ",";
  
  // BMX160 Data
  float pitch = atan2(accelerometer.y, sqrt(accelerometer.x * accelerometer.x + accelerometer.z * accelerometer.z)) * 180.0 / PI;
  float roll = atan2(-accelerometer.x, accelerometer.z) * 180.0 / PI;
  float yaw = atan2(magnetometer.y, magnetometer.x) * 180.0 / PI;
  if (yaw < 0) yaw += 360.0; // Normalize yaw to 0-360 degrees
  
  csvData += String(pitch) + ",";
  csvData += String(roll) + ",";
  csvData += String(yaw) + ",";
  csvData += String(accelerometer.x) + ",";
  csvData += String(accelerometer.y) + ",";
  csvData += String(accelerometer.z) + ",";
  csvData += String(gyroscope.x) + ",";
  csvData += String(gyroscope.y) + ",";
  csvData += String(gyroscope.z) + ",";
  csvData += String(magnetometer.x) + ",";
  csvData += String(magnetometer.y) + ",";
  csvData += String(magnetometer.z) + ",";
  
  // Gas Sensor Data
  csvData += String(VOC_Concentration) + ",";
  csvData += String(CO_Concentration) + ",";
  csvData += String(Ethanol_Concentration) + ",";
  csvData += String(H2_Concentration) + ",";
  csvData += String(NH3_Concentration) + ",";
  csvData += String(CH4_Concentration) + ",";
  csvData += String(indicativeAQI) + ",";
  
  // BME280 Data
  csvData += String(temperature) + ",";
  csvData += String(pressure) + ",";
  csvData += String(humidity) + ",";
  csvData += String(bmeAltitude);

  // Send data
  Serial2.println(data);
  Serial.println(data); // Print data to the Serial Monitor as well
  
  // Send CSV data
  Serial2.println(csvData);
  Serial.println(csvData); // Print CSV data to the Serial Monitor as well
}
