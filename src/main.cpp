
#include <Arduino.h>
#include <math.h>

#include "sensorFusion.h"
#include "IMU.h"
#include "barometer.h"
#include "GPS.h"
#include "battery.h"
#include "OLED.h"

Orientation orientation;
BarometerData barometerData;
float voltage;

void setup() {
    delay(1000);
    Serial.begin(115200);
    analogReadResolution(12);
    analogReadAveraging(32);
    initIMU();
    initBarometer();
}

void loop() {
    if (IMUconnected()) {
        if (readIMU()){
            getOrientation(orientation);
        }
    } else {
        recoverIMU();
    }

    if (barometerConnected()) {
        if (readBarometer()) {
            getBarometerData(barometerData);
        }
    } else {
        recoverBarometer();
    }

    OLEDPrint(
        orientation,
        IMUconnected(),
        voltage,
        barometerData,
        barometerConnected()
    );
}