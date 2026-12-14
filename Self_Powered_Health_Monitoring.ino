
#include <Wire.h>
#include "MAX30105.h"
#include "heartRate.h"


MAX30105 particleSensor;


#define LM35_PIN A0
#define LED_PIN 13

const float ADC_REFERENCE = 3.3;

const byte RATE_SIZE = 4;
byte rates[RATE_SIZE];

byte rateSpot = 0;

long lastBeat = 0;

float beatsPerMinute = 0;
int averageBPM = 0;

float temperatureC = 0;
long irValue = 0;


unsigned long previousTime = 0;
const unsigned long interval = 1000;


float readTemperature() {

  int sensorValue = analogRead(LM35_PIN);

  float voltage =
    sensorValue * ADC_REFERENCE / 1023.0;

  float temperature = voltage * 100.0;

  return temperature;
}


void heartbeatLED() {

  digitalWrite(LED_PIN, HIGH);
  delay(50);
  digitalWrite(LED_PIN, LOW);
}



void setup() {

  Serial.begin(9600);

  pinMode(LED_PIN, OUTPUT);

  digitalWrite(LED_PIN, LOW);

  Wire.begin();

  Serial.println("Health Monitoring System");

  Serial.println("Initializing MAX30102...");

  
  if (!particleSensor.begin(Wire, I2C_SPEED_STANDARD)) {

    Serial.println("MAX30102 not detected!");

    while (1) {
      digitalWrite(LED_PIN, HIGH);
      delay(200);
      digitalWrite(LED_PIN, LOW);
      delay(200);
    }
  }


  byte ledBrightness = 60;
  byte sampleAverage = 4;
  byte ledMode = 2;
  int sampleRate = 100;
  int pulseWidth = 411;
  int adcRange = 4096;

  particleSensor.setup(
    ledBrightness,
    sampleAverage,
    ledMode,
    sampleRate,
    pulseWidth,
    adcRange
  );

  particleSensor.setPulseAmplitudeRed(0x1F);
  particleSensor.setPulseAmplitudeIR(0x1F);
  particleSensor.setPulseAmplitudeGreen(0);

  Serial.println("Sensor Initialized!");

  Serial.println("Place finger on MAX30102");

  delay(1000);
}


void loop() {


  irValue = particleSensor.getIR();

 
  if (irValue < 50000) {

    digitalWrite(LED_PIN, LOW);

    beatsPerMinute = 0;
    averageBPM = 0;

    Serial.println("No finger detected");

  } else {

    
    if (checkForBeat(irValue)) {

      heartbeatLED();

      long currentTime = millis();

      long delta = currentTime - lastBeat;

      lastBeat = currentTime;

      if (delta > 0) {

        beatsPerMinute = 60.0 / (delta / 1000.0);

        if (beatsPerMinute >= 40 &&
            beatsPerMinute <= 180) {

          rates[rateSpot++] =
            (byte)beatsPerMinute;

          rateSpot %= RATE_SIZE;

          int total = 0;

          for (byte i = 0; i < RATE_SIZE; i++) {
            total += rates[i];
          }

          averageBPM = total / RATE_SIZE;
        }
      }
    }
  }

  
  temperatureC = readTemperature();


  if (millis() - previousTime >= interval) {

    previousTime = millis();

    Serial.println("----------------------");

    Serial.print("Temperature: ");
    Serial.print(temperatureC);
    Serial.println(" C");

    if (irValue >= 50000 && averageBPM > 0) {

      Serial.print("Heart Rate: ");
      Serial.print(averageBPM);
      Serial.println(" BPM");

    } else {

      Serial.println("Heart Rate: Measuring...");
    }

    Serial.println("----------------------");
  }
}
