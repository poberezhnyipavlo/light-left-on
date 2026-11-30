#include <Arduino.h>

#include "LightStatusHandler.h"
#include "drivers/Light/LightDriver.h"

namespace {
namespace pins {
constexpr uint8_t kLightSensor = 34;
}  // namespace pins

namespace light_config {
constexpr uint16_t kOnBelow = 3400;
constexpr uint16_t kOffAbove = 3500;
static_assert(kOnBelow < kOffAbove, "kOnBelow must be less than kOffAbove, otherwise there is no hysteresis band");
}  // namespace light_config

LightDriver light_driver(pins::kLightSensor);
LightStatusHandler light_status_handler(light_config::kOnBelow, light_config::kOffAbove);
}  // namespace

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println();
    Serial.println("light-left-on");
}

void loop() {
    const auto raw_light = light_driver.read();
    const auto light_status = light_status_handler.update(raw_light);

    Serial.println(analogRead(pins::kLightSensor));
}
