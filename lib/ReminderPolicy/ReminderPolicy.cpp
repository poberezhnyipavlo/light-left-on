#include "ReminderPolicy.h"

ReminderPolicy::ReminderPolicy(
    uint32_t first_delay_ms,
    uint32_t repeat_interval_ms,
    uint8_t times_sent
)
    : first_delay_ms_(first_delay_ms),
      repeat_interval_ms_(repeat_interval_ms),
      max_times_sent_(times_sent) {
}

ReminderAction ReminderPolicy::update(LightStatus light, bool someone_present, uint32_t now_ms) {
    if (light == LightStatus::kOff || someone_present) {
        times_sent_ = 0;
        last_sent_ = 0;
        empty_since_ms_.reset();

        return ReminderAction::kNone;
    }

    if (!empty_since_ms_) {
        empty_since_ms_ = now_ms;

        return ReminderAction::kNone;
    }

    if (times_sent_ == 0 && now_ms - *empty_since_ms_ >= first_delay_ms_) {
        times_sent_++;
        last_sent_ = now_ms;

        return ReminderAction::kGentle;
    }

    if (times_sent_ > 0 && times_sent_ < max_times_sent_ &&
        now_ms - last_sent_ >= repeat_interval_ms_) {
        times_sent_++;
        last_sent_ = now_ms;

        return ReminderAction::kAngry;
    }

    return ReminderAction::kNone;
}
