#include "LightStatusHandler.h"

LightStatusHandler::LightStatusHandler(uint16_t on_below, uint16_t off_above)
    : on_below_(on_below), off_above_(off_above) {}

LightStatus LightStatusHandler::update(uint16_t value) {
    if (value < on_below_) {
        status_ = LightStatus::kOn;
    }

    if (value > off_above_) {
        status_ = LightStatus::kOff;
    }

    return status_;
}
