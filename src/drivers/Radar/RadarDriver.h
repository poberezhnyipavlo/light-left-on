#pragma once


#include <cstdint>

class RadarDriver {
public:
    RadarDriver(uint16_t speed, uint16_t tx_pin, uint16_t rx_pin);

    [[nodiscard]] bool isConnect() const;
    void read() const;
    [[nodiscard]] bool isPresent() const;
private:
};
