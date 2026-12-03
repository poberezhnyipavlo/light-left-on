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

namespace notify_config {
constexpr int kQueueLength = 1;
constexpr uint32_t kTaskStackSize = 8192;
constexpr UBaseType_t kTaskPriority = 1;
constexpr uint32_t kPowerOnRetryDelayMs = 10000;
}  // namespace notify_config

enum class Notification {
    kPowerOn,
    kGentle,
    kAngry,
};

const char* toText(Notification notification) {
    switch (notification) {
        case Notification::kPowerOn:
            return "🎉 УРА, світло є! 💡🎆";
        case Notification::kGentle:
            return "💡 Світло горить, а нікого нема. Вимкни, будь ласка 🙏";
        case Notification::kAngry:
            return "😤 Та вимкни вже нарешті! Так ЗП ні на що не вистачить 💸";
    }

    return "Шось невідоме";
}

bool was_wifi_connected = false;

QueueHandle_t notify_queue;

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

void notifyTask(void* /*param*/) {
    for (;;) {
        Notification notification;
        if (xQueueReceive(notify_queue, &notification, portMAX_DELAY) != pdTRUE) {
            continue;
        }
        const char* message = toText(notification);
        Serial.printf("[%lu] notify: %s\n", static_cast<unsigned long>(millis()), message);

        while (!telegram_sender.send(message)) {
            if (notification != Notification::kPowerOn) {
                break;
            }
            vTaskDelay(pdMS_TO_TICKS(notify_config::kPowerOnRetryDelayMs));
        }
    }
}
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

    notify_queue = xQueueCreate(notify_config::kQueueLength, sizeof(Notification));
    if (notify_queue == nullptr) {
        Serial.printf("[%lu] cannot create queue\n", static_cast<unsigned long>(millis()));
        abort();
    }
    const BaseType_t created = xTaskCreate(
        notifyTask,
        "notifyTask",
        notify_config::kTaskStackSize,
        nullptr,
        notify_config::kTaskPriority,
        nullptr
    );
    if (created != pdPASS) {
        Serial.printf("[%lu] cannot create notify task\n", static_cast<unsigned long>(millis()));
        abort();
    }

    Notification notification = Notification::kPowerOn;
    xQueueSend(notify_queue, &notification, portMAX_DELAY);
}

void loop() {
    const bool is_wifi_connected = WiFi.status() == WL_CONNECTED;
    if (is_wifi_connected != was_wifi_connected) {
        if (is_wifi_connected) {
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
            Notification notification = Notification::kGentle;
            if (reminder == ReminderAction::kAngry) {
                notification = Notification::kAngry;
            }
            xQueueOverwrite(notify_queue, &notification);
        }
    }
}
