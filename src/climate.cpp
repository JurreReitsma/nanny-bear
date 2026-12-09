#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_AHTX0.h>
#include "climate.h"

static const unsigned long CLIMATE_INTERVAL_MS = 10000; // FR4: every 10 s
static const int CLIMATE_SDA_PIN = 21;                  // I2C data wire
static const int CLIMATE_SCL_PIN = 22;                  // I2C clock wire

// "static" = only this file can see these variables
static Adafruit_AHTX0 aht;               // the sensor object from the library
static bool sensor_found = false;        // did climate_init() find the sensor?
static bool first_read_done = false;     // has the first measurement started?
static bool have_reading = false;        // do we have a valid measurement?
static unsigned long last_read_ms = 0;   // time of the last measurement
static float last_temp_c = 0.0f;         // last temperature in degrees C
static float last_humidity_pct = 0.0f;   // last humidity in %RH

bool climate_init(void)
{
    Wire.begin(CLIMATE_SDA_PIN, CLIMATE_SCL_PIN); // start the I2C bus
    sensor_found = aht.begin();                   // look for the AHT20 at 0x38
    return sensor_found;
}

bool climate_update(void)
{
    if (!sensor_found) {
        return false;
    }

    // millis() = milliseconds since the ESP32 started.
    // No delay(): if it is not time yet, we simply leave the function.
    unsigned long now_ms = millis();
    if (first_read_done && (now_ms - last_read_ms < CLIMATE_INTERVAL_MS)) {
        return false;
    }
    first_read_done = true;
    last_read_ms = now_ms;

    // The library asks the sensor to measure and waits about 80 ms
    // for the result. Once every 10 s this is fine.
    sensors_event_t humidity_event;
    sensors_event_t temp_event;
    if (!aht.getEvent(&humidity_event, &temp_event)) {
        return false; // measurement failed, keep the old values
    }

    last_temp_c = temp_event.temperature;
    last_humidity_pct = humidity_event.relative_humidity;
    have_reading = true;
    return true;
}

bool climate_read(float *temp_c, float *humidity_pct)
{
    if (!have_reading) {
        return false;
    }
    *temp_c = last_temp_c;           // write the value to the caller's variable
    *humidity_pct = last_humidity_pct;
    return true;
}