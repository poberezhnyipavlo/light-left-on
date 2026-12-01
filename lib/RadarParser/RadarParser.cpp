#include "RadarParser.h"

std::optional<RadarReport> RadarParser::feed(uint8_t b) {
    if (state_ == ParserState::kSeekHeader) {
        if (b == kHeader[header_bytes_matched_]) {
            header_bytes_matched_++;
            if (header_bytes_matched_ == kMarkerSize) {
                state_ = ParserState::kReadLength;
                header_bytes_matched_ = 0;
            }
        } else {
            if (b == kHeader[0]) {
                header_bytes_matched_ = 1;
            } else {
                header_bytes_matched_ = 0;
            }
        }
    } else if (state_ == ParserState::kReadLength) {
        if (length_bytes_read_ == 0) {
            length_low_byte_ = b;
            length_bytes_read_ = 1;
        } else {
            expected_data_length_ = length_low_byte_ | (b << 8);
            length_bytes_read_ = 0;
            state_ = ParserState::kReadData;
        }
    } else if (state_ == ParserState::kReadData && expected_data_length_ > kMaxDataLength) {
        state_ = ParserState::kSeekHeader;
    } else if (state_ == ParserState::kReadData) {
        data_[data_bytes_read_] = b;
        data_bytes_read_++;
        if (data_bytes_read_ == expected_data_length_) {
            data_bytes_read_ = 0;
            state_ = ParserState::kReadTail;
        }
    } else if (state_ == ParserState::kReadTail) {
        if (b == kTail[tail_bytes_matched_]) {
            tail_bytes_matched_++;
            if (tail_bytes_matched_ == kMarkerSize) {
                tail_bytes_matched_ = 0;
                state_ = ParserState::kSeekHeader;
                return decodeReport();
            }
        } else {
            tail_bytes_matched_ = 0;
            state_ = ParserState::kSeekHeader;
        }
    }

    return std::nullopt;
}

std::optional<RadarReport> RadarParser::decodeReport() const {
    std::optional<TargetState> state = readState(kTargetStateOffset);
    if (!state) {
        return std::nullopt;
    }

    const uint16_t moving_distance_cm = readUint16(kMovingDistanceOffset);
    const uint16_t stationary_distance_cm = readUint16(kStationaryDistanceOffset);

    RadarReport report;
    report.state = state.value();
    report.moving_distance_cm = moving_distance_cm;
    report.stationary_distance_cm = stationary_distance_cm;

    return report;
}

uint16_t RadarParser::readUint16(std::size_t offset) const {
    return data_[offset] | (data_[offset + 1] << 8);
}

std::optional<TargetState> RadarParser::readState(std::size_t offset) const {
    const uint8_t state = data_[offset];
    switch (state) {
        case 0:
            return TargetState::kNone;
        case 1:
            return TargetState::kMoving;
        case 2:
            return TargetState::kStationary;
        case 3:
            return TargetState::kBoth;
        default:
            return std::nullopt;
    }
}
