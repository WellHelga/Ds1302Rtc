#include "Ds1302Rtc.h"

namespace ds1302 {
namespace {
const uint8_t REG_SEC = 0x80;
const uint8_t REG_MIN = 0x82;
const uint8_t REG_HOUR = 0x84;
const uint8_t REG_DAY = 0x86;
const uint8_t REG_MONTH = 0x88;
const uint8_t REG_YEAR = 0x8C;
const uint8_t REG_WP = 0x8E;
const uint8_t REG_RAM0 = 0xC0;
const uint8_t BIT_CH = 0x80;
}

Ds1302Rtc::Ds1302Rtc(uint8_t pin_rst, uint8_t pin_dat, uint8_t pin_clk)
    : pin_rst(pin_rst),
      pin_dat(pin_dat),
      pin_clk(pin_clk),
      ready(false),
      stopped(false),
      last_check_ms(0),
      error(Error::NotReady) {}

bool Ds1302Rtc::begin() {
    pinMode(pin_rst, OUTPUT);
    pinMode(pin_clk, OUTPUT);
    pinMode(pin_dat, INPUT);

    digitalWrite(pin_rst, LOW);
    digitalWrite(pin_clk, LOW);

    // Снимает защиту от записи перед обращением к регистрам и RAM
    writeReg(REG_WP, 0x00);

    stopped = (readReg(REG_SEC) & BIT_CH) != 0;
    ready = true;
    last_check_ms = millis();
    error = stopped ? Error::BatteryOrClockStopped : Error::None;
    return true;
}
void Ds1302Rtc::update() {
    if (!ready) {
        return;
    }
    last_check_ms = millis();
    stopped = (readReg(REG_SEC) & BIT_CH) != 0;
    error = stopped ? Error::BatteryOrClockStopped : Error::None;
}
bool Ds1302Rtc::setTime(const ClockTime &time) {
    if (!ready) {
        error = Error::NotReady;
        return false;
    }
    if (time.year < 2000 || time.year > 2099 || time.month < 1 || time.month > 12 || time.day < 1 || 
				time.day > 31 || time.hour > 23 || time.minute > 59 || time.second > 59) {
        error = Error::BadNumber;
        return false;
    }
    // Записывает поля в BCD, сбрасываем бит CH в секундах, чтобы генератор работал
    writeReg(REG_SEC, static_cast<uint8_t>(toBcd(time.second) & static_cast<uint8_t>(~BIT_CH)));
    writeReg(REG_MIN, toBcd(time.minute));
    writeReg(REG_HOUR, toBcd(time.hour));
    writeReg(REG_DAY, toBcd(time.day));
    writeReg(REG_MONTH, toBcd(time.month));
    writeReg(REG_YEAR, toBcd(static_cast<uint8_t>(time.year - 2000)));

    stopped = false;
    error = Error::None;
    return true;
}
bool Ds1302Rtc::getTime(ClockTime &outTime) const {
    if (!ready) {
        error = Error::NotReady;
        return false;
    }
    const uint8_t secRaw = readReg(REG_SEC);

    outTime.second = fromBcd(static_cast<uint8_t>(secRaw & 0x7F));
    outTime.minute = fromBcd(static_cast<uint8_t>(readReg(REG_MIN) & 0x7F));
    outTime.hour = fromBcd(static_cast<uint8_t>(readReg(REG_HOUR) & 0x3F));
    outTime.day = fromBcd(static_cast<uint8_t>(readReg(REG_DAY) & 0x3F));
    outTime.month = fromBcd(static_cast<uint8_t>(readReg(REG_MONTH) & 0x1F));
    outTime.year = static_cast<uint16_t>(2000U + fromBcd(readReg(REG_YEAR)));

    if ((secRaw & BIT_CH) != 0) {
        stopped = true;
        error = Error::BatteryOrClockStopped;
        return false;
    }
    stopped = false;
    error = Error::None;
    return true;
}
bool Ds1302Rtc::isClockStopped() const {
    return stopped;
}
bool Ds1302Rtc::startClock() {
    if (!ready) {
        error = Error::NotReady;
        return false;
    }
    const uint8_t secRaw = readReg(REG_SEC);
    writeReg(REG_SEC, static_cast<uint8_t>(secRaw & static_cast<uint8_t>(~BIT_CH)));
    stopped = (readReg(REG_SEC) & BIT_CH) != 0;
    error = stopped ? Error::BatteryOrClockStopped : Error::None;
    return !stopped;
}
bool Ds1302Rtc::writeRam(uint8_t slot, uint8_t value) {
    if (!ready) {
        error = Error::NotReady;
        return false;
    }
    if (slot >= 31) {
        error = Error::BadNumber;
        return false;
    }
    writeReg(static_cast<uint8_t>(REG_RAM0 + (slot * 2)), value);
    error = Error::None;
    return true;
}
bool Ds1302Rtc::readRam(uint8_t slot, uint8_t &outValue) const {
    if (!ready) {
        error = Error::NotReady;
        return false;
    }
    if (slot >= 31) {
        error = Error::BadNumber;
        return false;
    }
    outValue = readReg(static_cast<uint8_t>(REG_RAM0 + (slot * 2)));
    error = Error::None;
    return true;
}
Ds1302Rtc::Error Ds1302Rtc::lastError() const {
    return error;
}
uint8_t Ds1302Rtc::toBcd(uint8_t n) {
    return static_cast<uint8_t>(((n / 10) << 4) | (n % 10));
}
uint8_t Ds1302Rtc::fromBcd(uint8_t bcd) {
    const uint8_t tens = static_cast<uint8_t>((bcd >> 4) & 0x0F);
    const uint8_t ones = static_cast<uint8_t>(bcd & 0x0F);

    if (tens > 9 || ones > 9) {
        return 0;
    }
    return static_cast<uint8_t>(tens * 10 + ones);
}
void Ds1302Rtc::sendByte(uint8_t byteVal) const {
    pinMode(pin_dat, OUTPUT);

    for (uint8_t i = 0; i < 8; i++) {
        uint8_t bitVal = static_cast<uint8_t>((byteVal >> i) & 0x01);
        digitalWrite(pin_dat, bitVal ? HIGH : LOW);
        digitalWrite(pin_clk, HIGH);
        digitalWrite(pin_clk, LOW);
    }
}
uint8_t Ds1302Rtc::recvByte() const {
    pinMode(pin_dat, INPUT);
    uint8_t result = 0;

    for (uint8_t i = 0; i < 8; i++) {
        if (digitalRead(pin_dat) == HIGH) {
            result = static_cast<uint8_t>(result | static_cast<uint8_t>(1U << i));
        }
        digitalWrite(pin_clk, HIGH);
        digitalWrite(pin_clk, LOW);
    }
    return result;
}
void Ds1302Rtc::writeReg(uint8_t addr, uint8_t val) const {
    digitalWrite(pin_clk, LOW);
    digitalWrite(pin_rst, HIGH);

    sendByte(static_cast<uint8_t>(addr & ~0x01));
    sendByte(val);

    digitalWrite(pin_rst, LOW);
}
uint8_t Ds1302Rtc::readReg(uint8_t addr) const {
    digitalWrite(pin_clk, LOW);
    digitalWrite(pin_rst, HIGH);

    sendByte(static_cast<uint8_t>(addr | 0x01));
    const uint8_t val = recvByte();

    pinMode(pin_dat, INPUT);
    digitalWrite(pin_rst, LOW);
    return val;
}
}
