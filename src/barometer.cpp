#include "barometer.h"
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_BMP085.h>
#include <math.h>

static Adafruit_BMP085 bmp;
static BarometerData barometerData;
static const float altitudeTau = 5.0f;
static bool filterInitialized = false;

static bool barometerInitialized = false;

static unsigned long lastBarometerRead = 0;
static unsigned long lastBarometerRecover = 0;

static float referencePressure = 0.0f;

void initBarometer() {

    barometerInitialized = bmp.begin(BMP085_STANDARD, &Wire);

    if (barometerInitialized) {
        if (referencePressure <= 0.0f) {
            referencePressure = bmp.readPressure();
        }

        lastBarometerRead = millis();
    }
}


bool readBarometer() {

    if (!barometerInitialized) {
        return false;
    }

    // Limit update frequency
    if (millis() - lastBarometerRead < 100) {
        return false;
    }

    // Check I2C connection
    Wire.beginTransmission(0x77);

    if (Wire.endTransmission() != 0) {
        barometerInitialized = false;
        filterInitialized = false;
        return false;
    }

    float pressure = bmp.readPressure();

    if (pressure < 30000.0f || pressure > 110000.0f) {
        return false;
    }

    barometerData.pressure = pressure;
    barometerData.temperature = bmp.readTemperature();

    // Raw altitude
    barometerData.rawAltitude = 44330.0f *
        (1.0f - powf(
            pressure / referencePressure,
            0.1903f
        ));

    // Time between measurements [s]
    unsigned long now = millis();
    float dt = (now - lastBarometerRead) / 1000.0f;

    // Low-pass filter
    float alpha = dt / (altitudeTau + dt);

    if (!filterInitialized) {

        barometerData.altitude = barometerData.rawAltitude;
        filterInitialized = true;

    } else {

        barometerData.altitude += alpha *
            (barometerData.rawAltitude -
             barometerData.altitude);
    }

    lastBarometerRead = now;

    return true;
}

bool barometerConnected() {

    return barometerInitialized &&
           millis() - lastBarometerRead < 500;
}

void recoverBarometer() {

    if (millis() - lastBarometerRecover >= 1000) {

        lastBarometerRecover = millis();

        initBarometer();
    }
}

void getBarometerData(BarometerData& data) {
    data = barometerData;
}

void calibrateAltitude() {

    if (barometerConnected() &&
        barometerData.pressure > 0.0f) {

        referencePressure = barometerData.pressure;

        barometerData.rawAltitude = 0.0f;
        barometerData.altitude = 0.0f;

        filterInitialized = false;
    }
}