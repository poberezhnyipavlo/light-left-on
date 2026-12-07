#include <Arduino.h>
#include <HTTPClient.h>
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
constexpr uint16_t kOnBelow = 1750;
constexpr uint16_t kOffAbove = 1950;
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

std::string power_on_text;

#ifdef LIGHT_LOGGING
namespace light_log_config {
constexpr uint32_t kIntervalMs = 30000;
constexpr int32_t kConnectTimeoutMs = 1500;
constexpr uint16_t kReadTimeoutMs = 1000;
constexpr uint32_t kTaskStackSize = 6144;
constexpr int kQueueLength = 1;
constexpr UBaseType_t kTaskPriority = 1;
}  // namespace light_log_config

struct LightSample {
    uint16_t raw;
    LightStatus status;
};

const char* toString(LightStatus status) {
    switch (status) {
        case LightStatus::kOn:
            return "on";
        case LightStatus::kOff:
            return "off";
    }
    return "unknown";
}

QueueHandle_t light_mailbox;

void lightLogTask(void* /*param*/) {
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(light_log_config::kIntervalMs));
        LightSample sample{};
        if (xQueuePeek(light_mailbox, &sample, 0) != pdTRUE) {
            continue;
        }
        const char* message = toString(sample.status);
        char body[48];
        snprintf(body, sizeof(body), R"({"raw":%u,"status":"%s"})", sample.raw, message);

        HTTPClient http;
        NetworkClient client;
        http.setConnectTimeout(light_log_config::kConnectTimeoutMs);
        http.setTimeout(light_log_config::kReadTimeoutMs);
        http.setReuse(false);
        if (!http.begin(client, LIGHT_LOG_URL)) {
            Serial.printf(
                "[%lu] Send failed log: cannot begin request\n",
                static_cast<unsigned long>(millis())
            );
            http.end();
            continue;
        }

        http.addHeader("Content-Type", "application/json");
        const int status = http.POST(body);
        if (status != 204) {
            Serial.printf(
                "[%lu] light log failed: %d\n",
                static_cast<unsigned long>(millis()),
                status
            );
        }
        http.end();
        Serial.printf(
            "[%lu] light log: stack free min %u bytes\n",
            static_cast<unsigned long>(millis()),
            static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr))
        );
        Serial.printf(
            "[%lu] heap free %u, min %u\n",
            static_cast<unsigned long>(millis()),
            static_cast<unsigned>(ESP.getFreeHeap()),
            static_cast<unsigned>(ESP.getMinFreeHeap())
        );
    }
}

#endif

enum class Notification {
    kPowerOn,
    kGentle,
    kAngry,
};

const char* toText(Notification notification) {
    switch (notification) {
        case Notification::kPowerOn:
            return power_on_text.c_str();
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

const char* resetReasonName(esp_reset_reason_t reason) {
    switch (reason) {
        case ESP_RST_POWERON:
            return "POWERON";
        case ESP_RST_BROWNOUT:
            return "BROWNOUT";
        case ESP_RST_EXT:
            return "EXT";
        case ESP_RST_SW:
            return "SW";
        case ESP_RST_PANIC:
            return "PANIC";
        case ESP_RST_INT_WDT:
            return "INT_WDT";
        case ESP_RST_TASK_WDT:
            return "TASK_WDT";
        case ESP_RST_WDT:
            return "WDT";
        default:
            return "OTHER";
    }
}
}  // namespace

void setup() {
    Serial.begin(115200);
    delay(500);

    Serial.println();
    Serial.println("light-left-on");
    const esp_reset_reason_t reset_reason = esp_reset_reason();
    const char* reason_restart = resetReasonName(reset_reason);
    power_on_text = std::string("🎉 УРА, світло є! 💡🎆(") + reason_restart + ")";

    Serial.printf("[%lu] reason restart: %s\n", static_cast<unsigned long>(millis()), reason_restart);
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

#ifdef LIGHT_LOGGING
    light_mailbox = xQueueCreate(light_log_config::kQueueLength, sizeof(LightSample));
    if (light_mailbox == nullptr) {
        Serial.printf("[%lu] cannot create log queue\n", static_cast<unsigned long>(millis()));
        abort();
    }
    const BaseType_t created_logger = xTaskCreate(
        lightLogTask,
        "lightLogTask",
        light_log_config::kTaskStackSize,
        nullptr,
        light_log_config::kTaskPriority,
        nullptr
    );
    if (created_logger != pdPASS) {
        Serial.printf("[%lu] cannot create logger\n", static_cast<unsigned long>(millis()));
        abort();
    }
#endif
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
#ifdef LIGHT_LOGGING
    const LightSample sample{raw_light, light_status};
    xQueueOverwrite(light_mailbox, &sample);
#endif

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
