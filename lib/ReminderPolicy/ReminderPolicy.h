#pragma once

#include <cstdint>
#include <optional>

#include "LightStatusHandler.h"

enum class ReminderAction {
    kNone,
    kGentle,
    kAngry,
};

class ReminderPolicy {
public:
    ReminderPolicy(uint32_t first_delay_ms, uint32_t repeat_interval_ms, uint8_t max_times_sent);
    [[nodiscard]] ReminderAction update(LightStatus light, bool someone_present, uint32_t now_ms);

private:
    uint32_t last_sent_ = 0;
    std::optional<uint32_t> empty_since_ms_;
    uint8_t times_sent_ = 0;

    uint32_t first_delay_ms_;
    uint32_t repeat_interval_ms_;
    uint8_t max_times_sent_;
};
