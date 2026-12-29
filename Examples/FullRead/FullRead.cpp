#include "Ds1302Rtc.h"

using ds1302::Ds1302Rtc;
Ds1302Rtc rtc(10, 11, 13);
unsigned long lastPrintMs = 0;

void setup() {
    Serial.begin(115200);
    rtc.begin();

    if (rtc.isClockStopped()) {
        rtc.startClock();
        Ds1302Rtc::ClockTime startTime{2026, 12, 29, 12, 0, 0};
        rtc.setTime(startTime);
    }
    rtc.writeRam(0, 42);
    uint8_t ramVal = 0;
    if (rtc.readRam(0, ramVal)) {
        Serial.print(F("RAM[0]:"));
        Serial.println(ramVal);
    }
}
void loop() {
    rtc.update();

    if (millis() - lastPrintMs >= 1000UL) {
        lastPrintMs = millis();

        Ds1302Rtc::ClockTime now{};
        if (rtc.getTime(now)) {
            Serial.print(now.year);
            Serial.print("-");
            Serial.print(now.month);
            Serial.print("-");
            Serial.print(now.day);
            Serial.print(" ");
            Serial.print(now.hour);
            Serial.print(":");
            Serial.print(now.minute);
            Serial.print(":");
            Serial.println(now.second);
        } else {
            Serial.print(F("Ошибка кода: "));
            Serial.println(static_cast<uint8_t>(rtc.lastError()));
        }
    }
}
