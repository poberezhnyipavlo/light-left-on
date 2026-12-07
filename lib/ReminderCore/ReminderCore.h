#pragma once

#include <cstdint>

#include "ReminderPolicy.h"
#include "LightStatusHandler.h"

class ReminderCore {
public:
    ReminderCore(
        uint32_t first_delay_ms,
        uint32_t repeat_interval_ms,
        uint8_t max_times_sent,
        uint16_t on_below,
        uint16_t off_above
    );

    [[nodiscard]] ReminderAction step(bool is_present, uint16_t raw_light, uint32_t now_ms);

    [[nodiscard]] LightStatus lightStatus() const;

private:
    ReminderPolicy policy_;
    LightStatusHandler light_status_handler_;

    LightStatus light_status_ = LightStatus::kOff;
};
