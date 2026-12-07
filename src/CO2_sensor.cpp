#include <Arduino.h>
#include <Wire.h>
#include <SparkFun_SCD30_Arduino_Library.h>
#include "CO2_sensor.h"

SCD30 airSensor;

void setupSCD30(){
    if(!airSensor.begin()){
        Serial.println("No SCD30 detected");
    }
}

int get_CO2_level(){
    int CO2_Value;
    if(airSensor.dataAvailable()){
        CO2_Value = airSensor.getCO2();
        return CO2_Value;
    }
    return -1;
}
