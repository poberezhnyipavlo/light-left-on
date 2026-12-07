#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "Config.h"
#include "LightStatusHandler.h"
#include "ReminderCore.h"
#include "ReminderPolicy.h"

namespace {
struct TimelineEntry {
    uint32_t seconds;
    uint16_t raw_light;
    bool is_present;
};

struct Scenario {
    std::vector<TimelineEntry> entries;
    uint32_t end_seconds;
};

Scenario readScenario(const char* path) {
    std::ifstream scenario_raw(path);
    std::string line;

    Scenario scenario;
    if (scenario_raw.fail()) {
        throw std::runtime_error("cannot open scenario file: " + std::string(path));
    }

    std::size_t line_number = 0;
    std::optional<uint32_t> prev_seconds;
    bool is_end = false;
    while (std::getline(scenario_raw, line)) {
        line_number++;
        if (line.empty() || line[0] == '#') {
            continue;
        }
        std::istringstream iss(line);

        uint32_t seconds;
        std::string raw_light;
        std::string is_present;

        if (!(iss >> seconds)) {
            throw std::runtime_error(
                "line " + std::to_string(line_number) + ": expected seconds as the first value"
            );
        }
        if (!prev_seconds && seconds != 0) {
            throw std::runtime_error(
                "line " + std::to_string(line_number) + ": first entry must start at second 0"
            );
        }
        if (prev_seconds && seconds <= *prev_seconds) {
            throw std::runtime_error(
                "line " + std::to_string(line_number) + ": seconds must increase " +
                std::to_string(*prev_seconds)
            );
        }
        prev_seconds = seconds;

        iss >> raw_light >> is_present;
        if (raw_light.empty() && is_present.empty()) {
            throw std::runtime_error(
                "line " + std::to_string(line_number) +
                ": expected '<seconds> <light> <presence>' or '<seconds> end'"
            );
        }
        if (raw_light == "end" && !is_present.empty()) {
            throw std::runtime_error(
                "line " + std::to_string(line_number) + ": unexpected value after 'end'"
            );
        }
        if (raw_light == "end") {
            is_end = true;
            scenario.end_seconds = seconds;
            break;
        }
        if (!raw_light.empty() || !is_present.empty()) {
            try {
                if (std::stoul(raw_light) > 4095) {
                    throw std::runtime_error(
                        "line " + std::to_string(line_number) + ": light must be 0..4095, " +
                        raw_light
                    );
                }
            } catch (const std::logic_error&) {
                throw std::runtime_error(
                    "line " + std::to_string(line_number) + ": light must be a number"
                );
            }
            if (is_present != "1" && is_present != "0") {
                throw std::runtime_error(
                    "line " + std::to_string(line_number) + ": presence must be 0 or 1, '" +
                    is_present + "'"
                );
            }

            TimelineEntry entry{
                seconds,
                static_cast<uint16_t>(std::stoul(raw_light)),
                is_present == "1",
            };
            scenario.entries.push_back(entry);
        }
    }

    if (!is_end) {
        throw std::runtime_error("scenario has no 'end' line");
    }

    if (scenario.entries.empty()) {
        throw std::runtime_error("scenario has no entries before 'end'");
    }
    return scenario;
}

std::string formatTime(uint32_t seconds) {
    const long long hours = seconds / 3600;
    const long long minutes = (seconds % 3600) / 60;
    const long long sec = seconds % 60;

    std::ostringstream oss;
    oss << std::setfill('0') << std::setw(2) << hours << ":" << std::setfill('0') << std::setw(2)
        << minutes << ":" << std::setfill('0') << std::setw(2) << sec;

    return oss.str();
}

const char* toString(LightStatus status) {
    switch (status) {
        case LightStatus::kOn:
            return "on";
        case LightStatus::kOff:
            return "off";
    }
    return "unknown";
}

const char* toString(ReminderAction action) {
    switch (action) {
        case ReminderAction::kNone:
            return "none";
        case ReminderAction::kGentle:
            return "gentle";
        case ReminderAction::kAngry:
            return "angry";
    }
    return "unknown";
}

ReminderCore core(
    reminder_config::kFirstReminderDelayMs,
    reminder_config::kRepeatIntervalMs,
    reminder_config::kMaxTimesSent,
    light_config::kOnBelow,
    light_config::kOffAbove
);
}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <scenario file>" << std::endl;
        return 1;
    }

    try {
        Scenario scenario = readScenario(argv[1]);
        const auto& entries = scenario.entries;
        std::size_t index = 0;
        std::optional<LightStatus> prev_light_status;

        std::cout << formatTime(entries[index].seconds) << " light=" << entries[index].raw_light
                  << " present=" << entries[index].is_present << std::endl;

        for (uint32_t t = 0; t <= scenario.end_seconds; t++) {
            if (index + 1 < entries.size() && entries[index + 1].seconds <= t) {
                index++;
                std::cout << formatTime(entries[index].seconds)
                          << " light=" << entries[index].raw_light
                          << " present=" << entries[index].is_present << std::endl;
            }

            const TimelineEntry entry = entries[index];
            const ReminderAction action = core.step(entry.is_present, entry.raw_light, t * 1000);
            if (prev_light_status != core.lightStatus()) {
                std::cout << formatTime(t) << " " << toString(core.lightStatus()) << std::endl;
                prev_light_status = core.lightStatus();
            }

            if (action != ReminderAction::kNone) {
                std::cout << formatTime(t) << " " << toString(action) << std::endl;
            }
        }

        std::cout << "end" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return 1;
    }

    return 0;
}
