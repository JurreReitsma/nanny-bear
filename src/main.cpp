#include <Arduino.h>
#include <Wire.h>
#include "CO2_sensor.h"
#include "Motion_sensor.h"


void setup() {
  Serial.begin(115200);
  Wire.begin(21,22);
  setupSCD30();
  setupGyro();
}

void loop() {
  int co2_ppmValue = get_CO2_level();
  if(co2_ppmValue != -1){
    Serial.println(co2_ppmValue);
  }
  gyroLoop();
}
