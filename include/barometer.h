#pragma once

struct BarometerData {
    float pressure;
    float temperature;
    float rawAltitude;
    float altitude;
};

void initBarometer();
bool readBarometer();
bool barometerConnected();
void recoverBarometer();
void getBarometerData(BarometerData& data);
void calibrateAltitude();