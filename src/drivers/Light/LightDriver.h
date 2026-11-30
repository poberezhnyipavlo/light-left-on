#pragma once

#include <esp32-hal-adc.h>

#include <cstdint>

class LightDriver {
public:
    explicit LightDriver(uint8_t pin) : pin_(pin) {}

    [[nodiscard]] uint16_t read() const {
        return analogRead(pin_);
    }

private:
    uint8_t pin_;
};
