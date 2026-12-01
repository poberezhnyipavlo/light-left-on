#include <Arduino.h>

#include "RadarParser.h"
#include "LightStatusHandler.h"
#include "drivers/Light/LightDriver.h"
#include "drivers/Radar/RadarDriver.h"

namespace {
namespace pins {
constexpr uint8_t kLightSensor = 34;
constexpr int8_t kRadarTx = 17;
constexpr int8_t kRadarRx = 16;
}  // namespace pins

namespace light_config {
constexpr uint16_t kOnBelow = 3400;
constexpr uint16_t kOffAbove = 3500;
static_assert(
    kOnBelow < kOffAbove,
    "kOnBelow must be less than kOffAbove, otherwise there is no hysteresis band"
);
}  // namespace light_config

namespace radar_config {
constexpr uint32_t kConfig = SERIAL_8N1;
constexpr uint32_t kSpeed = 256000;
}  // namespace radar_config

RadarDriver
    radar_driver(radar_config::kSpeed, radar_config::kConfig, pins::kRadarRx, pins::kRadarTx);
LightDriver light_driver(pins::kLightSensor);
LightStatusHandler light_status_handler(light_config::kOnBelow, light_config::kOffAbove);
RadarParser radar_parser{};
}  // namespace

void setup() {
    Serial.begin(115200);
    delay(500);

    Serial.println();
    Serial.println("light-left-on");

    radar_driver.begin();
}

void loop() {
    // const auto raw_light = light_driver.read();
    // const auto light_status = light_status_handler.update(raw_light);

    while (radar_driver.available()) {
        if (const auto report = radar_parser.feed(radar_driver.read())) {
            Serial.printf(
                "state=%d moving=%u cm stationary=%u cm\n",
                static_cast<int>(report->state),
                static_cast<unsigned>(report->moving_distance_cm),
                static_cast<unsigned>(report->stationary_distance_cm)
            );
        }
    }
}
