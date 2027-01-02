#include <Arduino.h>
#include "Ds1302Rtc.h"

const uint8_t LED_PIN = 5;
const uint8_t BTN_PIN = 2;

ds1302::Ds1302Rtc rtc(10, 11, 13);
unsigned long lastBlinkMs = 0;
bool ledState = false;

void setup() {
    pinMode(LED_PIN, OUTPUT);
    pinMode(BTN_PIN, INPUT_PULLUP);
    rtc.begin();
}
void loop() {
    rtc.update();

    if (digitalRead(BTN_PIN) == LOW) {
        rtc.startClock();
        ds1302::Ds1302Rtc::ClockTime startTime{2026, 12, 30, 13, 15, 0};
        rtc.setTime(startTime);
    }
    if (rtc.isClockStopped()) {
        const unsigned long nowMs = millis();
        if (nowMs - lastBlinkMs >= 250UL) {
            lastBlinkMs = nowMs;
            ledState = !ledState;
            digitalWrite(LED_PIN, ledState ? HIGH : LOW);
        }
    } else {
        ledState = false;
        digitalWrite(LED_PIN, LOW);
    }
}
