// climate.h - Climate component (AHT20 sensor): temperature and humidity
// Requirements: FR4 (temperature every 10 s, error at most 1 degree C)
//               FR5 (humidity, error at most 5 %RH)
// Wiring (Table 3.2): I2C bus 0, SDA = GPIO21, SCL = GPIO22, address 0x38
#ifndef CLIMATE_H
#define CLIMATE_H

// Starts the I2C bus and the sensor.
// Returns true if the AHT20 answered, false if it was not found (check wiring).
bool climate_init(void);

// Call this in every loop(). It does nothing until 10 s have passed,
// then takes one new measurement.
// Returns true only when a new measurement was just taken.
bool climate_update(void);

// Gives the last measured values.
// Returns false if there is no valid measurement yet.
bool climate_read(float *temp_c, float *humidity_pct);

#endif
