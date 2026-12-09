#include <Arduino.h>
#include "RGB_LED.h"

// #define RED_PIN_one 38
// #define GREEN_PIN_one 37
// #define BLUE_PIN_one 36
#define RED_PIN_two 25
#define GREEN_PIN_two 26
#define BLUE_PIN_two 27

volatile int brightness = 0;

void setupRGB() {
  // pinMode(RED_PIN_one, OUTPUT);
  // pinMode(GREEN_PIN_one, OUTPUT);
  // pinMode(BLUE_PIN_one, OUTPUT);
  pinMode(RED_PIN_two, OUTPUT);
  pinMode(GREEN_PIN_two, OUTPUT);
  pinMode(BLUE_PIN_two, OUTPUT);
  // analogWrite(RED_PIN_one, 255);
  // analogWrite(BLUE_PIN_one, 255);
  // analogWrite(GREEN_PIN_one, 255);
  analogWrite(RED_PIN_two, 255);
  analogWrite(BLUE_PIN_two, 255);
  analogWrite(GREEN_PIN_two, 255);
}

void RGBLoop() {
  while (brightness != 255) {
    // analogWrite(RED_PIN_one, brightness);
    analogWrite(RED_PIN_two, brightness);
    delay(100);
    brightness += 17;
  }

  while (brightness != 0) {
    // analogWrite(RED_PIN_one, brightness);
    analogWrite(RED_PIN_two, brightness);
    delay(100);
    brightness -= 17;
  }



  while (brightness != 255) {
    // analogWrite(GREEN_PIN_one, brightness);
    analogWrite(GREEN_PIN_two, brightness);
    delay(100);
    brightness += 17;
  }

  while (brightness != 0) {
    // analogWrite(GREEN_PIN_one, brightness);
    analogWrite(GREEN_PIN_two, brightness);
    delay(100);
    brightness -= 17;
  }



  while (brightness != 255) {
    // analogWrite(BLUE_PIN_one, brightness);
    analogWrite(BLUE_PIN_two, brightness);
    delay(100);
    brightness += 17;
  }

  while (brightness != 0) {
    // analogWrite(BLUE_PIN_one, brightness);
    analogWrite(BLUE_PIN_two, brightness);
    delay(100);
    brightness -= 17;
  }
}