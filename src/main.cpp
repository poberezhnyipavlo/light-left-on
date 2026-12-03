#include <Arduino.h>
#include <WiFi.h>

#include "LightStatusHandler.h"
#include "RadarParser.h"
#include "ReminderPolicy.h"
#include "drivers/Light/LightDriver.h"
#include "drivers/Radar/RadarDriver.h"
#include "net/Telegram/TelegramSender.h"
#include "secrets.h"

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

namespace reminder_config {
constexpr uint32_t kMsPerMinute = 60 * 1000;
constexpr uint32_t kFirstReminderDelayMs = 3 * kMsPerMinute;
constexpr uint32_t kRepeatIntervalMs = 1 * kMsPerMinute;
constexpr uint8_t kMaxTimesSent = 10;
}  // namespace reminder_config

namespace telegram_config {
constexpr uint32_t kHandshakeTimeoutS = 15;
constexpr int32_t kConnectTimeoutMs = 10000;
constexpr uint16_t kReadTimeoutMs = 10000;
}  // namespace telegram_config

bool was_wifi_connected = false;

RadarDriver
    radar_driver(radar_config::kSpeed, radar_config::kConfig, pins::kRadarRx, pins::kRadarTx);
LightDriver light_driver(pins::kLightSensor);
LightStatusHandler light_status_handler(light_config::kOnBelow, light_config::kOffAbove);
RadarParser radar_parser{};
ReminderPolicy reminder_policy{
    reminder_config::kFirstReminderDelayMs,
    reminder_config::kRepeatIntervalMs,
    reminder_config::kMaxTimesSent
};
TelegramSender telegram_sender{
    TELEGRAM_BOT_TOKEN,
    TELEGRAM_CHAT_ID,
    telegram_config::kHandshakeTimeoutS,
    telegram_config::kConnectTimeoutMs,
    telegram_config::kReadTimeoutMs
};
}  // namespace

void setup() {
    Serial.begin(115200);
    delay(500);

    Serial.println();
    Serial.println("light-left-on");

    radar_driver.begin();

    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

void loop() {
    const bool is_wifi_connected = WiFi.status() == WL_CONNECTED;
    if (is_wifi_connected != was_wifi_connected) {
        if (is_wifi_connected) {
            bool status = telegram_sender.send("test");
            Serial.printf(
                "[%lu] Wi-Fi connected, IP %s, RSSI %ld dBm\n",
                static_cast<unsigned long>(millis()),
                WiFi.localIP().toString().c_str(),
                static_cast<long>(WiFi.RSSI())
            );
        } else {
            Serial.printf("[%lu] Wi-Fi lost\n", static_cast<unsigned long>(millis()));
        }
        was_wifi_connected = is_wifi_connected;
    }

    const auto raw_light = light_driver.read();
    const auto light_status = light_status_handler.update(raw_light);

    while (radar_driver.available()) {
        if (const auto report = radar_parser.feed(radar_driver.read())) {
            const bool is_present = report->state != TargetState::kNone;
            const auto reminder = reminder_policy.update(light_status, is_present, millis());
            if (reminder == ReminderAction::kNone) {
                continue;
            }
            const char* reminder_text = reminder == ReminderAction::kGentle ? "перше" : "наступні";
            Serial.printf(
                "[%lu] нагадування: %s\n",
                static_cast<unsigned long>(millis()),
                reminder_text
            );
        }
    }
}
