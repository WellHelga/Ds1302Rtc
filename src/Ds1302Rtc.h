#pragma once
#include <Arduino.h>

namespace ds1302 {
// Неблокирующий класс для часов реального времени DS1302
// Выводы задаются в конструкторе
class Ds1302Rtc {
public:
    enum class Error : uint8_t {
        None = 0,
        NotReady,
        BadNumber,
        BatteryOrClockStopped
    };
    struct ClockTime {
        uint16_t year;
        uint8_t month;
        uint8_t day;
        uint8_t hour;
        uint8_t minute;
        uint8_t second;
    };
    // Сохраняет номера выводов, работу с железом не начинает до вызова begin()
    Ds1302Rtc(uint8_t pin_rst, uint8_t pin_dat, uint8_t pin_clk);

    // Настраивает выводы, снимает защиту от записи и проверяет флаг остановки генератора
    bool begin();

    // Неблокирующая проверка флага остановки, вызывать из loop()
    void update();

    // Проверяет диапазон значений, переводит в BCD и записывает время или дату
    bool setTime(const ClockTime &time);

    // Читает время или дату и переводит из BCD; при ошибке или остановке возвращает false
    bool getTime(ClockTime &outTime) const;

    // Возвращает true, если генератор остановлен или замечены признаки севшей батарейки
    bool isClockStopped() const;

    // Сбрасывает бит остановки генератора CH
    bool startClock();

    // Записывает один байт в энергонезависимую RAM (0 - 30)
    bool writeRam(uint8_t slot, uint8_t value);

    // Читает один байт из энергонезависимой RAM (0 - 30)
    bool readRam(uint8_t slot, uint8_t &outValue) const;

    // Возвращает код последней ошибки
    Error lastError() const;
private:
    uint8_t pin_rst;
		uint8_t pin_dat;
    uint8_t pin_clk;

    bool ready;
    mutable bool stopped;
    unsigned long last_check_ms;
    mutable Error error;

    static uint8_t toBcd(uint8_t n);
    static uint8_t fromBcd(uint8_t bcd);

    void sendByte(uint8_t byteVal) const;
    uint8_t recvByte() const;
    void writeReg(uint8_t addr, uint8_t val) const;
    uint8_t readReg(uint8_t addr) const;
};
}
