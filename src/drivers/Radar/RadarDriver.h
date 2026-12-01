#pragma once

#include <cstdint>

class RadarDriver {
public:
    RadarDriver(uint32_t speed, uint32_t config, int8_t rx_pin, int8_t tx_pin);

    void begin() const;
    [[nodiscard]] bool available() const;
    [[nodiscard]] uint8_t read() const;

private:
    uint32_t speed_;
    int8_t tx_pin_;
    int8_t rx_pin_;
    uint32_t config_;
};
