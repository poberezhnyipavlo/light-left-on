#include "ReminderCore.h"

ReminderCore::ReminderCore(
    uint32_t first_delay_ms,
    uint32_t repeat_interval_ms,
    uint8_t max_times_sent,
    uint16_t on_below,
    uint16_t off_above
)
    : policy_{first_delay_ms, repeat_interval_ms, max_times_sent},
      light_status_handler_{on_below, off_above} {
}

LightStatus ReminderCore::lightStatus() const {
    return light_status_;
}

ReminderAction ReminderCore::step(bool is_present, uint16_t raw_light, uint32_t now_ms) {
    light_status_ = light_status_handler_.update(raw_light);

    return policy_.update(light_status_, is_present, now_ms);
}
