#include <Arduino.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include "Motion_sensor.h"
#include <Wire.h>

// ★ NOWE: definicje pinów
#define SDA_PIN  21   // D21 -> GY-87 SDA
#define SCL_PIN  22   // D22 -> GY-87 SCL
#define INT_PIN  12   // D4  <- GY-87 INTA (change the pin, seems this pin is not good to be using!!!)


Adafruit_MPU6050 mpu;

void setupGyro(void) {
  // ── 1. Serial (komunikacja z komputerem) ──
  
  delay(500);                                   // ★ NOWE (zamiast while(!Serial))
  Serial.println("Adafruit MPU6050 test!");

  

  // ── 3. Czujnik ──
  if (!mpu.begin()) {
    Serial.println("Failed to find MPU6050 chip");
  }
  Serial.println("MPU6050 Found!");

  // ── 4. Ustawienia detektora ruchu ──
  mpu.setHighPassFilter(MPU6050_HIGHPASS_0_63_HZ);
  mpu.setMotionDetectionThreshold(1);
  mpu.setMotionDetectionDuration(20);
  mpu.setInterruptPinLatch(true);
  mpu.setInterruptPinPolarity(true);            // spokój = 1, ruch = 0
  mpu.setMotionInterrupt(true);

  // ── 5. Piny ESP32 ──
                  // ★ NOWE: LED = wyjście
                 // ★ NOWE: na start zgaszona
  pinMode(INT_PIN, INPUT);                      // ★ NOWE: INTA = wejście

  mpu.getMotionInterruptStatus();               // ★ NOWE: wyczyść starą flagę
}

void gyroLoop() {
  int stan = digitalRead(INT_PIN);              // ★ NOWE: czytaj przewód INTA
  Serial.println(stan);                         //   1 = spokój, 0 = był ruch

  if (stan == LOW) {                            // ★ NOWE: przewód pokazuje ruch
    Serial.println("I like to move it move it");
    delay(1000);
    mpu.getMotionInterruptStatus();             //   skasuj flagę w czujniku
  }

  delay(100);
}