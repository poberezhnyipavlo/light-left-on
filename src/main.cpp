#include <Arduino.h>

#include "LightStatusHandler.h"
#include "drivers/Light/LightDriver.h"

namespace {
namespace pins {
constexpr uint8_t kLightSensor = 34;
constexpr uint8_t kRadarTx = 17;
constexpr uint8_t kRadarRx = 16;
}  // namespace pins

namespace light_config {
constexpr uint16_t kOnBelow = 3400;
constexpr uint16_t kOffAbove = 3500;
static_assert(kOnBelow < kOffAbove, "kOnBelow must be less than kOffAbove, otherwise there is no hysteresis band");
}  // namespace light_config

LightDriver light_driver(pins::kLightSensor);
LightStatusHandler light_status_handler(light_config::kOnBelow, light_config::kOffAbove);

enum class ParserState {
    kSeekHeader,
    kReadLength,
    kReadData,
    kReadTail,
};

uint8_t matched = 0;
uint8_t tail_matched = 0;
uint8_t length_bytes = 0;
uint8_t length_low = 0;
uint16_t length_data = 0;
uint16_t data_count = 0;
std::array<uint8_t, 32> buf;
ParserState state = ParserState::kSeekHeader;
}  // namespace

void setup() {
    Serial.begin(115200);
    delay(500);

    Serial2.begin(256000, SERIAL_8N1, pins::kRadarRx, pins::kRadarTx);

    Serial.println();
    Serial.println("light-left-on");
}

void loop() {
    // const auto raw_light = light_driver.read();
    // const auto light_status = light_status_handler.update(raw_light);

    constexpr std::array<uint8_t, 4> header = {0xF4, 0xF3, 0xF2, 0xF1};
    constexpr std::array<uint8_t, 4> tail = {0xF8, 0xF7, 0xF6, 0xF5};

    while (Serial2.available()) {
        const auto b = Serial2.read();
        if (state == ParserState::kSeekHeader) {
            if (b == header[matched]) {
                matched++;
                if (matched == header.size()) {
                    state = ParserState::kReadLength;
                    matched = 0;
                }
            } else {
                if (b == header[0]) {
                    matched = 1;
                } else {
                    matched = 0;
                }
            }
        } else if (state == ParserState::kReadLength) {
            if (length_bytes == 0) {
                length_low = b;
                length_bytes = 1;
            } else {
                length_data = length_low | (b << 8);
                length_bytes = 0;
                state = ParserState::kReadData;
            }
        } else if (state == ParserState::kReadData && length_data > buf.size()) {
            state = ParserState::kSeekHeader;
        } else if (state == ParserState::kReadData) {
            buf[data_count] = b;
            data_count++;
            if (data_count == length_data) {
                data_count = 0;
                state = ParserState::kReadTail;
            }
        } else if (state == ParserState::kReadTail) {
            if (b == tail[tail_matched]) {
                tail_matched++;
                if (tail_matched == tail.size()) {
                    tail_matched = 0;
                    state = ParserState::kSeekHeader;
                    for (const uint8_t c : buf) {
                        Serial.printf("%02X", c);
                    }
                    Serial.println();
                }
            } else {
                tail_matched = 0;
                state = ParserState::kSeekHeader;
                Serial.println("BAD TAIL");
            }
        }
    }
}
