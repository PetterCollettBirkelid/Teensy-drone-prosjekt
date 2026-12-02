
#include "OLED.h"
#include <Arduino.h>
#include <U8g2lib.h>
#include <math.h>

U8G2_SH1106_128X64_NONAME_F_4W_SW_SPI u8g2(
    U8G2_R0,
    27,  // CLK
    26,  // MOSI
    30,  // CS
    29,  // DC
    28   // RES
);

static bool OLEDInitialized = false;

void OLEDPrint(
    Orientation orientation,
    bool IMUConnected,
    float voltage,
    BarometerData barometerData,
    bool BarometerConnected
) {

    if (!OLEDInitialized) {
        u8g2.begin();
        OLEDInitialized = true;
    }

    u8g2.clearBuffer();
    u8g2.setDrawColor(1);
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.setFontMode(1);

    // ==========================
    // IMU
    // ==========================

    if (IMUConnected) {

        float pitch = orientation.roll - 90.0f;
        float roll = -orientation.pitch;
        float yaw = -orientation.yaw;

        float rollRad = roll * DEG_TO_RAD;

        const float cx = 64.0f;
        const float cy = 32.0f;
        const float scale = 1.5f;

        float pitchOffset = pitch * scale;

        float c = cosf(rollRad);
        float s = sinf(rollRad);

        // ==========================
        // Artificial horizon
        // ==========================

        for (int x = 0; x < 128; x++) {
            for (int y = 0; y < 64; y++) {

                float rotatedY =
                    -(x - cx) * s
                    + (y - cy) * c;

                if (rotatedY > pitchOffset) {
                    u8g2.drawPixel(x, y);
                }
            }
        }

        u8g2.setDrawColor(2);

        // ==========================
        // Pitch ladder
        // ==========================

        for (int angle = -30; angle <= 30; angle += 10) {

            if (angle == 0) {
                continue;
            }

            float offset = pitchOffset - angle * scale;
            float length = (angle % 20 == 0) ? 16.0f : 9.0f;

            float lineX = cx - offset * s;
            float lineY = cy + offset * c;

            int x1 = roundf(lineX - length * c);
            int y1 = roundf(lineY - length * s);

            int x2 = roundf(lineX + length * c);
            int y2 = roundf(lineY + length * s);

            if (x1 >= 0 && x1 < 128 &&
                x2 >= 0 && x2 < 128 &&
                y1 >= 0 && y1 < 64 &&
                y2 >= 0 && y2 < 64) {

                u8g2.drawLine(x1, y1, x2, y2);
            }
        }

        // ==========================
        // Fixed aircraft reference
        // ==========================

        u8g2.drawHLine(44, 32, 14);
        u8g2.drawHLine(70, 32, 14);

        u8g2.drawVLine(57, 33, 4);
        u8g2.drawVLine(70, 33, 4);

        u8g2.drawCircle(64, 32, 2);

        // ==========================
        // Heading ladder
        // ==========================

        float heading = fmodf(yaw, 360.0f);

        if (heading < 0.0f) {
            heading += 360.0f;
        }

        const float headingScale = 1.8f;

        u8g2.setFont(u8g2_font_4x6_tf);

        for (int angle = 0; angle < 360; angle += 10) {

            float delta = angle - heading;

            if (delta > 180.0f) {
                delta -= 360.0f;
            }

            if (delta < -180.0f) {
                delta += 360.0f;
            }

            int x = roundf(cx + delta * headingScale);

            if (x < 4 || x > 123) {
                continue;
            }

            bool majorTick = (angle % 30 == 0);

            int tickLength = majorTick ? 6 : 3;

            u8g2.drawVLine(x, 15, tickLength);

            if (majorTick) {

                char label[5];

                switch (angle) {
                    case 0:
                        snprintf(label, sizeof(label), "N");
                        break;

                    case 90:
                        snprintf(label, sizeof(label), "E");
                        break;

                    case 180:
                        snprintf(label, sizeof(label), "S");
                        break;

                    case 270:
                        snprintf(label, sizeof(label), "W");
                        break;

                    default:
                        snprintf(label, sizeof(label), "%d", angle / 10);
                        break;
                }

                int width = u8g2.getStrWidth(label);
                int labelX = x - width / 2;

                if (labelX >= 0 &&
                    labelX + width <= 128) {

                    u8g2.drawStr(labelX, 13, label);
                }
            }
        }

        // Fixed heading indicator

        u8g2.drawTriangle(
            61, 25,
            67, 25,
            64, 22
        );

        // Current heading

        const char* directions[] = {
            "N", "NE", "E", "SE",
            "S", "SW", "W", "NW"
        };

        int course = (int)roundf(heading) % 360;
        int direction = (int)((heading + 22.5f) / 45.0f) % 8;

        char compassText[16];

        snprintf(
            compassText,
            sizeof(compassText),
            "%03d %s",
            course,
            directions[direction]
        );

        u8g2.setFont(u8g2_font_6x10_tf);

        int compassWidth = u8g2.getStrWidth(compassText);

        u8g2.drawStr(
            (128 - compassWidth) / 2,
            8,
            compassText
        );

    } else {

        u8g2.setDrawColor(1);
        u8g2.setFont(u8g2_font_6x10_tf);

        const char* errorText = "IMU OFFLINE";

        int textWidth = u8g2.getStrWidth(errorText);

        u8g2.drawStr(
            (108 - textWidth) / 2,
            32,
            errorText
        );
    }

    // ==========================
    // Barometer
    // ==========================

    u8g2.setDrawColor(2);

    if (BarometerConnected &&
        isfinite(barometerData.altitude)) {

        float altitude = 100.0f * barometerData.altitude;

        const float altitudeScale = 0.35f;
        const int altitudeCenterY = 32;

        u8g2.setFont(u8g2_font_4x6_tf);

        int centerAltitude = (int)floorf(altitude / 10.0f) * 10;

        // Altitude ladder

        for (int h = centerAltitude - 100;
            h <= centerAltitude + 100;
            h += 10) {

            int y = roundf(
                altitudeCenterY +
                (altitude - h) * altitudeScale
            );

            // Limit drawing area
            if (y < 23 || y > 53) {
                continue;
            }

            bool majorTick = (h % 50 == 0);

            // Leave space for current altitude
            int clearance = majorTick ? 7 : 5;

            if (abs(y - altitudeCenterY) <= clearance) {
                continue;
            }

            int tickLength = majorTick ? 7 : 3;

            u8g2.drawHLine(
                128 - tickLength,
                y,
                tickLength
            );

            // Major altitude labels

            if (majorTick) {

                char label[12];

                snprintf(
                    label,
                    sizeof(label),
                    "%d",
                    h
                );

                int width = u8g2.getStrWidth(label);

                u8g2.drawStr(
                    118 - width,
                    y + 2,
                    label
                );
            }
        }

        // Current altitude

        u8g2.setFont(u8g2_font_6x10_tf);

        char altitudeText[16];

        snprintf(
            altitudeText,
            sizeof(altitudeText),
            "%.1fcm",
            altitude
        );

        int altitudeWidth =
            u8g2.getStrWidth(altitudeText);

        int textX = 127 - altitudeWidth;

        if (textX < 0) {
            textX = 0;
        }

        u8g2.drawStr(
            textX,
            altitudeCenterY + 4,
            altitudeText
        );

        // Fixed altitude indicator

        if (textX >= 7) {
            u8g2.drawTriangle(
                textX - 7, altitudeCenterY,
                textX - 3, altitudeCenterY - 2,
                textX - 3, altitudeCenterY + 2
            );
        }

    } else {

        u8g2.setFont(u8g2_font_4x6_tf);

        u8g2.drawStr(96, 34, "ALT ERR");
    }

    // ==========================
    // Battery
    // ==========================

    u8g2.setDrawColor(2);
    u8g2.setFont(u8g2_font_6x10_tf);

    char batteryText[16];

    snprintf(
        batteryText,
        sizeof(batteryText),
        "%.1fV",
        voltage
    );

    int batteryWidth = u8g2.getStrWidth(batteryText);

    u8g2.drawStr(
        126 - batteryWidth,
        63,
        batteryText
    );

    // ==========================
    // Update display
    // ==========================

    u8g2.setDrawColor(1);
    u8g2.sendBuffer();
}
