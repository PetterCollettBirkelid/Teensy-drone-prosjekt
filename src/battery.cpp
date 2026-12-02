#include "battery.h"
#include <Arduino.h>

void readBatteryVoltage(float& voltage, int pin){
    voltage = analogRead(pin) * 3.3f / 4095.0f * 6.0f;
}