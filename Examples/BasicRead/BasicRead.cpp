#include "Ds1302Rtc.h"

ds1302::Ds1302Rtc rtc(10, 11, 13);
unsigned long lastMs = 0;

void setup() {
    Serial.begin(115200);
    rtc.begin();
}
void loop() {
    rtc.update();
    ds1302::Ds1302Rtc::ClockTime t{};
    if (millis() - lastMs >= 1000UL && rtc.getTime(t)) {
        lastMs = millis();
        Serial.println(t.second);
    }
}
