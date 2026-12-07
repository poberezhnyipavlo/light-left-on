#pragma once

#include <cstdint>

namespace light_config {
inline constexpr uint16_t kOnBelow = 1750;
inline constexpr uint16_t kOffAbove = 1950;
static_assert(
    kOnBelow < kOffAbove,
    "kOnBelow must be less than kOffAbove, otherwise there is no hysteresis band"
);
}  // namespace light_config

namespace reminder_config {
inline constexpr uint32_t kMsPerMinute = 60 * 1000;
inline constexpr uint32_t kFirstReminderDelayMs = 3 * kMsPerMinute;
inline constexpr uint32_t kRepeatIntervalMs = 1 * kMsPerMinute;
inline constexpr uint8_t kMaxTimesSent = 10;
}  // namespace reminder_config
