#include <Arduino.h>
#include <Wire.h>
#include "CO2_sensor.h"
#include "Motion_sensor.h"
#include "climate.h"
#include "RGB_LED.h"


void setup() {
  Serial.begin(115200);
  Wire.begin(21,22);
  setupSCD30();
  setupRGB();
  setupGyro();

  // Climate component (climate.cpp): AHT20 on the same I2C bus (address 0x38)
  if (climate_init()) {
    Serial.println("AHT20 found");
  } else {
    Serial.println("AHT20 NOT found");
  }
}

void loop() {
  int co2_ppmValue = get_CO2_level();
  if(co2_ppmValue != -1){
    Serial.println(co2_ppmValue);
  }
  gyroLoop();

  // Climate component: new temperature + humidity every 10 s (FR4, FR5)
  if (climate_update()) {
    float temp_c;
    float humidity_pct;
    if (climate_read(&temp_c, &humidity_pct)) {
      Serial.printf("Temperature: %.1f C   Humidity: %.1f %%\n", temp_c, humidity_pct);
    }
  }

  RGBLoop();
}
