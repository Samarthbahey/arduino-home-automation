#include "LoRaWan_APP.h"
#include "Arduino.h"

#define RF_FREQUENCY                                915000000 // Hz
#define TX_OUTPUT_POWER                             5         // dBm
#define LORA_BANDWIDTH                              0         // [0: 125 kHz, 1: 250 kHz, 2: 500 kHz, 3: Reserved]
#define LORA_SPREADING_FACTOR                       7         // [SF7..SF12]
#define LORA_CODINGRATE                             1         // [1: 4/5, 2: 4/6, 3: 4/7, 4: 4/8]
#define LORA_PREAMBLE_LENGTH                        8         // Same for Tx and Rx
#define LORA_SYMBOL_TIMEOUT                         0         // Symbols
#define LORA_FIX_LENGTH_PAYLOAD_ON                  false
#define LORA_IQ_INVERSION_ON                        false

#define RX_TIMEOUT_VALUE                            1000
#define BUFFER_SIZE                                 100 // Increase buffer size to accommodate sensor data

#define LED_PIN                                     25   // Onboard LED pin
#define BLINK_INTERVAL                              500  // Blink interval in milliseconds

char txpacket[BUFFER_SIZE];
bool lora_idle = true;
unsigned long previousMillis = 0;

static RadioEvents_t RadioEvents;
void OnTxDone(void);
void OnTxTimeout(void);

void setup() {
    Serial.begin(9600);  // Communication with Arduino Mega

    Mcu.begin(HELTEC_BOARD, SLOW_CLK_TPYE);

    // Initialize the onboard LED pin
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);  // Start with the LED off

    RadioEvents.TxDone = OnTxDone;
    RadioEvents.TxTimeout = OnTxTimeout;

    Radio.Init(&RadioEvents);
    Radio.SetChannel(RF_FREQUENCY);
    Radio.SetTxConfig(MODEM_LORA, TX_OUTPUT_POWER, 0, LORA_BANDWIDTH,
                      LORA_SPREADING_FACTOR, LORA_CODINGRATE,
                      LORA_PREAMBLE_LENGTH, LORA_FIX_LENGTH_PAYLOAD_ON,
                      true, 0, 0, LORA_IQ_INVERSION_ON, 3000);
}

void loop() {
    // LED blinking logic
    unsigned long currentMillis = millis();
    if (currentMillis - previousMillis >= BLINK_INTERVAL) {
        previousMillis = currentMillis;
        digitalWrite(LED_PIN, !digitalRead(LED_PIN));  // Toggle LED state
    }

    if (lora_idle) {
        if (Serial.available()) {
            // Read the incoming sensor data from Mega
            String sensorData = Serial.readStringUntil('\n');
            
            // Prepare the LoRa packet
            snprintf(txpacket, BUFFER_SIZE, "Sensor Data: %s", sensorData.c_str());

            Serial.printf("\r\nSending packet: \"%s\" , length: %d\r\n", txpacket, strlen(txpacket));

            // Send the packet via LoRa
            Radio.Send((uint8_t *)txpacket, strlen(txpacket));
            lora_idle = false;
        }
    }

    Radio.IrqProcess();
}

void OnTxDone(void) {
    Serial.println("TX done...");
    lora_idle = true;
}

void OnTxTimeout(void) {
    Radio.Sleep();
    Serial.println("TX Timeout...");
    lora_idle = true;
}
