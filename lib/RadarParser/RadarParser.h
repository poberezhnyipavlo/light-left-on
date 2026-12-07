#pragma once

#include <array>
#include <optional>
#include <cstdint>

enum class TargetState {
    kNone,
    kMoving,
    kStationary,
    kBoth,
};

struct RadarReport {
    TargetState state;
    uint16_t moving_distance_cm;
    uint16_t stationary_distance_cm;

    [[nodiscard]] bool isPresent() const {
        return state != TargetState::kNone;
    }
};

class RadarParser {
public:
    std::optional<RadarReport> feed(uint8_t b);

private:
    enum class ParserState {
        kSeekHeader,
        kReadLength,
        kReadData,
        kReadTail,
    };

    ParserState state_ = ParserState::kSeekHeader;
    uint8_t header_bytes_matched_ = 0;
    uint8_t tail_bytes_matched_ = 0;
    uint8_t length_bytes_read_ = 0;
    uint8_t length_low_byte_ = 0;
    uint16_t expected_data_length_ = 0;
    uint16_t data_bytes_read_ = 0;

    static constexpr std::size_t kReportDataLength = 13;
    std::array<uint8_t, kReportDataLength> data_{};

    static constexpr std::size_t kMarkerSize = 4;
    using FrameMarker = std::array<uint8_t, kMarkerSize>;

    static constexpr FrameMarker kHeader = {0xF4, 0xF3, 0xF2, 0xF1};
    static constexpr FrameMarker kTail = {0xF8, 0xF7, 0xF6, 0xF5};

    static constexpr std::size_t kTargetStateOffset = 2;
    static constexpr std::size_t kMovingDistanceOffset = 3;
    static constexpr std::size_t kStationaryDistanceOffset = 6;
    static constexpr uint8_t kReportDataType = 0x02;
    static constexpr uint8_t kDataHead = 0xAA;
    static constexpr uint8_t kDataTail = 0x55;
    static constexpr uint8_t kDataCheck = 0x00;
    static constexpr uint8_t kDataTypeOffset = 0;
    static constexpr uint8_t kDataHeadOffset = 1;
    static constexpr uint8_t kDataTailOffset = 11;
    static constexpr uint8_t kDataCheckOffset = 12;

    [[nodiscard]] std::optional<RadarReport> decodeReport() const;
    [[nodiscard]] uint16_t readUint16(std::size_t offset) const;
    [[nodiscard]] std::optional<TargetState> readState(std::size_t offset) const;
    [[nodiscard]] bool hasValidDataMarkers() const;
};
