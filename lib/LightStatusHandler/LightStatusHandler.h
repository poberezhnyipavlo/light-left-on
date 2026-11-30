#pragma once

#include <cstdint>

enum class LightStatus {
    kOn,
    kOff,
};

class LightStatusHandler {
public:
    LightStatusHandler(uint16_t on_below, uint16_t off_above);

    [[nodiscard]] LightStatus update(uint16_t value);
private:
    LightStatus status_ = LightStatus::kOff;

    uint16_t on_below_;
    uint16_t off_above_;
};
