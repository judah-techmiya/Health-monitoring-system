#include <Wire.h>
#include "MAX30105.h"
#include "heartRate.h"
#include "spo2_algorithm.h"
#include <OneWire.h>
#include <DallasTemperature.h>

// MAX30102
MAX30105 particleSensor;

// DS18B20 Temperature
#define ONE_WIRE_BUS 14 // D5
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature tempSensor(&oneWire);

// HRM-2511-E Finger Sensor
#define FINGER_PIN A0

// Buzzer Pin
#define BUZZER_PIN 12 // D6

// Thresholds
int fingerThreshold = 200;
uint32_t maxIRThreshold = 1000;   

// IR Buffer
const byte bufferLength = 100;
uint32_t irBuffer[bufferLength];
uint32_t redBuffer[bufferLength];

// Output Variables
int32_t spo2;
int8_t validSPO2;
int32_t heartRate;
int8_t validHeartRate;

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);

  Wire.begin(4, 5); // SDA = D2, SCL = D1

  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println("MAX30102 not found");
    while (1);
  }

  // ✅ FIXED – Best Configuration for SpO2 Accuracy
  particleSensor.setup(
    60,    // LED brightness (0-255)
    4,     // Sample averaging
    2,     // Mode (RED + IR)
    100,   // Sample rate
    411,   // Pulse width
    16384  // ADC range
  );

  tempSensor.begin();
  Serial.println("System Ready - Place Finger on Sensor");
}

void loop() {

  int fingerValue = analogRead(FINGER_PIN);
  uint32_t irValue = particleSensor.getIR();

  if (fingerValue > fingerThreshold && irValue > maxIRThreshold) {

    beepPattern();

    // ✅ Collect Data
    for (byte i = 0; i < bufferLength; i++) {
      redBuffer[i] = particleSensor.getRed();
      irBuffer[i] = particleSensor.getIR();

      if (irBuffer[i] < maxIRThreshold) {
        Serial.println("Keep finger steady...");
        return;
      }
      delay(20);
    }

    maxim_heart_rate_and_oxygen_saturation(
      irBuffer, bufferLength,
      redBuffer,
      &spo2, &validSPO2,
      &heartRate, &validHeartRate
    );

    // ✅ Read Temperature
    tempSensor.requestTemperatures();
    float tempC = tempSensor.getTempCByIndex(0);
    float tempF = tempC * 1.8 + 32;

    int showSpO2 = (validSPO2 && spo2 > 70 && spo2 < 100) ? spo2 : 0;
    int showHR = (validHeartRate && heartRate > 40 && heartRate < 180) ? heartRate : 0;

    Serial.print("BPM: ");
    Serial.print(showHR);
    Serial.print(" | SpO2: ");
    Serial.print(showSpO2); 
    Serial.print(" | Temp: ");
    Serial.print(tempF);
    Serial.println(" °F");
  }
  else {
    Serial.println("Place Finger Properly!");
    digitalWrite(BUZZER_PIN, LOW);
    delay(300);
  }
}

void beepPattern() {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(600);
  digitalWrite(BUZZER_PIN, LOW);
  delay(500);
}
