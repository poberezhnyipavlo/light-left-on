#include "RadarDriver.h"

#include <Arduino.h>

RadarDriver::RadarDriver(uint32_t speed, uint32_t config, int8_t rx_pin, int8_t tx_pin)
    : speed_(speed), tx_pin_(tx_pin), rx_pin_(rx_pin), config_(config) {}

void RadarDriver::begin() const {
    Serial2.begin(speed_, config_, rx_pin_, tx_pin_);
}

bool RadarDriver::available() const {
    return Serial2.available();
}

uint8_t RadarDriver::read() const {
    return static_cast<uint8_t>(Serial2.read());
}
