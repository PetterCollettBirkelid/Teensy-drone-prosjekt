#pragma once

#include "IMU.h"
#include "barometer.h"

void OLEDPrint(
    Orientation orientation,
    bool IMUConnected,
    float voltage,
    BarometerData barometerData,
    bool BarometerConnected
);