#include <gtest/gtest.h>

#include "RadarParser.h"

namespace {
// clang-format off
constexpr uint8_t kStationary[] = {0xF4, 0xF3, 0xF2, 0xF1, 0x0D, 0x00, 0x02, 0xAA, 0x02, 0x4F, 0x00, 0x00, 0x4F, 0x00, 0x64, 0x3E, 0x00, 0x55, 0x00, 0xF8, 0xF7, 0xF6, 0xF5};
constexpr uint8_t kMoving[] = {0xF4, 0xF3, 0xF2, 0xF1, 0x0D, 0x00, 0x02, 0xAA, 0x01, 0x4F, 0x00, 0x3E, 0x4A, 0x00, 0x24, 0x37, 0x00, 0x55, 0x00, 0xF8, 0xF7, 0xF6, 0xF5};
constexpr uint8_t kBoth[] = {0xF4, 0xF3, 0xF2, 0xF1, 0x0D, 0x00, 0x02, 0xAA, 0x03, 0x53, 0x00, 0x64, 0x4F, 0x00, 0x35, 0x37, 0x00, 0x55, 0x00, 0xF8, 0xF7, 0xF6, 0xF5};
constexpr uint8_t kNoneFar[] = {0xF4, 0xF3, 0xF2, 0xF1, 0x0D, 0x00, 0x02, 0xAA, 0x00, 0x48, 0x01, 0x00, 0x48, 0x01, 0x05, 0x49, 0x01, 0x55, 0x00, 0xF8, 0xF7, 0xF6, 0xF5};
constexpr uint8_t kBrokenHeader[] = {0xF4, 0xF3, 0x00, 0xF1, 0x0D, 0x00, 0x02, 0xAA, 0x02, 0x4F, 0x00, 0x00, 0x4F, 0x00, 0x64, 0x3E, 0x00, 0x55, 0x00, 0xF8, 0xF7, 0xF6, 0xF5};
constexpr uint8_t kWithoutHeader[] = {0x0D, 0x00, 0x02, 0xAA, 0x02, 0x4F, 0x00, 0x00, 0x4F, 0x00, 0x64, 0x3E, 0x00, 0x55, 0x00, 0xF8, 0xF7, 0xF6, 0xF5};
constexpr uint8_t kWrongTail[] = {0xF4, 0xF3, 0xF2, 0xF1, 0x0D, 0x00, 0x02, 0xAA, 0x02, 0x4F, 0x00, 0x00, 0x4F, 0x00, 0x64, 0x3E, 0x00, 0x55, 0x00, 0xF8, 0xF7, 0xF6, 0x00};
constexpr uint8_t kRepeatedTailByte[] = {0xF4, 0xF3, 0xF2, 0xF1, 0x0D, 0x00, 0x02, 0xAA, 0x02, 0x4F, 0x00, 0x00, 0x4F, 0x00, 0x64, 0x3E, 0x00, 0x55, 0x00, 0xF8, 0xF8, 0xF7, 0xF6, 0xF5};
constexpr uint8_t kWithoutTail[] = {0xF4, 0xF3, 0xF2, 0xF1, 0x0D, 0x00, 0x02, 0xAA, 0x02, 0x4F, 0x00, 0x00, 0x4F, 0x00, 0x64, 0x3E, 0x00, 0x55, 0x00};
constexpr uint8_t kTooLongLength[] = {0xF4, 0xF3, 0xF2, 0xF1, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
constexpr uint8_t kDataShorterThanLength[] = {0xF4, 0xF3, 0xF2, 0xF1, 0x0D, 0x00, 0x02, 0xAA, 0x02, 0x4F, 0x00, 0x00, 0x4F, 0x00, 0x64, 0x3E, 0x00, 0x55, 0xF8, 0xF7, 0xF6, 0xF5};
constexpr uint8_t kDataLongerThanLength[] = {0xF4, 0xF3, 0xF2, 0xF1, 0x0D, 0x00, 0x02, 0xAA, 0x02, 0x4F, 0x00, 0x00, 0x4F, 0x00, 0x64, 0x3E, 0x00, 0x55, 0x00, 0x00, 0xF8, 0xF7, 0xF6, 0xF5};
constexpr uint8_t kZeroLength[] = {0xF4, 0xF3, 0xF2, 0xF1, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
constexpr uint8_t kTooShortForReport[] = {0xF4, 0xF3, 0xF2, 0xF1, 0x03, 0x00, 0x02, 0xAA, 0x02, 0xF8, 0xF7, 0xF6, 0xF5};
constexpr uint8_t kUnknownTargetState[] = {0xF4, 0xF3, 0xF2, 0xF1, 0x0D, 0x00, 0x02, 0xAA, 0x07, 0x4F, 0x00, 0x00, 0x4F, 0x00, 0x64, 0x3E, 0x00, 0x55, 0x00, 0xF8, 0xF7, 0xF6, 0xF5};
constexpr uint8_t kWrongDataHead[] = {0xF4, 0xF3, 0xF2, 0xF1, 0x0D, 0x00, 0x02, 0xAB, 0x02, 0x4F, 0x00, 0x00, 0x4F, 0x00, 0x64, 0x3E, 0x00, 0x55, 0x00, 0xF8, 0xF7, 0xF6, 0xF5};

// clang-format on

std::optional<RadarReport> feedAll(RadarParser& parser, const uint8_t* bytes, std::size_t size) {
    std::optional<RadarReport> result;

    for (std::size_t i = 0; i < size; i++) {
        if (const auto report = parser.feed(bytes[i])) {
            result = report;
        }
    }

    return result;
}
}  // namespace

TEST(RadarParser, ParsesStationaryFrame) {
    RadarParser parser;
    constexpr RadarReport expected_report{TargetState::kStationary, 79, 79};
    const auto result = feedAll(parser, kStationary, sizeof(kStationary));
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(expected_report.state, result->state);
    EXPECT_EQ(expected_report.moving_distance_cm, result->moving_distance_cm);
    EXPECT_EQ(expected_report.stationary_distance_cm, result->stationary_distance_cm);
}

TEST(RadarParser, ParsesMovingFrame) {
    RadarParser parser;
    constexpr RadarReport expected_report{TargetState::kMoving, 79, 74};
    const auto result = feedAll(parser, kMoving, sizeof(kMoving));
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(expected_report.state, result->state);
    EXPECT_EQ(expected_report.moving_distance_cm, result->moving_distance_cm);
    EXPECT_EQ(expected_report.stationary_distance_cm, result->stationary_distance_cm);
}

TEST(RadarParser, ParsesBothFrame) {
    RadarParser parser;
    constexpr RadarReport expected_report{TargetState::kBoth, 83, 79};
    const auto result = feedAll(parser, kBoth, sizeof(kBoth));
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(expected_report.state, result->state);
    EXPECT_EQ(expected_report.moving_distance_cm, result->moving_distance_cm);
    EXPECT_EQ(expected_report.stationary_distance_cm, result->stationary_distance_cm);
}

TEST(RadarParser, ParsesNoneFrameWithTwoByteDistance) {
    RadarParser parser;
    constexpr RadarReport expected_report{TargetState::kNone, 328, 328};
    const auto result = feedAll(parser, kNoneFar, sizeof(kNoneFar));
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(expected_report.state, result->state);
    EXPECT_EQ(expected_report.moving_distance_cm, result->moving_distance_cm);
    EXPECT_EQ(expected_report.stationary_distance_cm, result->stationary_distance_cm);
}

TEST(RadarParser, ParsesTwoFramesInRow) {
    RadarParser parser;
    constexpr RadarReport expected_stationary{TargetState::kStationary, 79, 79};
    constexpr RadarReport expected_moving{TargetState::kMoving, 79, 74};
    const auto result_stationary = feedAll(parser, kStationary, sizeof(kStationary));
    const auto result_moving = feedAll(parser, kMoving, sizeof(kMoving));
    ASSERT_TRUE(result_stationary.has_value());
    ASSERT_TRUE(result_moving.has_value());
    EXPECT_EQ(expected_stationary.state, result_stationary->state);
    EXPECT_EQ(expected_stationary.stationary_distance_cm, result_stationary->stationary_distance_cm);
    EXPECT_EQ(expected_stationary.moving_distance_cm, result_stationary->moving_distance_cm);
    EXPECT_EQ(expected_moving.state, result_moving->state);
    EXPECT_EQ(expected_moving.stationary_distance_cm, result_moving->stationary_distance_cm);
    EXPECT_EQ(expected_moving.moving_distance_cm, result_moving->moving_distance_cm);
}

TEST(RadarParser, ReturnsNothingForIncompleteFrame) {
    RadarParser parser;
    const auto result = feedAll(parser, kStationary, sizeof(kStationary) - 1);
    EXPECT_FALSE(result.has_value());
}

TEST(RadarParser, CompletesFrameAfterLastByte) {
    RadarParser parser;
    constexpr RadarReport expected_report{TargetState::kStationary, 79, 79};
    const auto result_without_last_bytes = feedAll(parser, kStationary, sizeof(kStationary) - 1);
    ASSERT_FALSE(result_without_last_bytes.has_value());
    const auto result = parser.feed(kStationary[sizeof(kStationary) - 1]);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(expected_report.state, result->state);
    EXPECT_EQ(expected_report.moving_distance_cm, result->moving_distance_cm);
    EXPECT_EQ(expected_report.stationary_distance_cm, result->stationary_distance_cm);
}

TEST(RadarParser, SkipsGarbageBeforeHeader) {
    RadarParser parser;
    constexpr RadarReport expected_report{TargetState::kStationary, 79, 79};
    constexpr uint8_t garbage_bytes[] = {0x00, 0x11, 0x22, 0x33};
    const auto after_garbage = feedAll(parser, garbage_bytes, sizeof(garbage_bytes));
    EXPECT_FALSE(after_garbage.has_value());
    const auto result = feedAll(parser, kStationary, sizeof(kStationary));
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(expected_report.state, result->state);
    EXPECT_EQ(expected_report.moving_distance_cm, result->moving_distance_cm);
    EXPECT_EQ(expected_report.stationary_distance_cm, result->stationary_distance_cm);
}

TEST(RadarParser, RestartsOnRepeatedFirstHeaderByte) {
    RadarParser parser;
    constexpr RadarReport expected_report{TargetState::kStationary, 79, 79};
    constexpr uint8_t repeat_first_header[] = {0xF4};
    const auto repeat_first_result = feedAll(parser, repeat_first_header, sizeof(repeat_first_header));
    EXPECT_FALSE(repeat_first_result.has_value());
    const auto result = feedAll(parser, kStationary, sizeof(kStationary));
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(expected_report.state, result->state);
    EXPECT_EQ(expected_report.moving_distance_cm, result->moving_distance_cm);
    EXPECT_EQ(expected_report.stationary_distance_cm, result->stationary_distance_cm);
}

TEST(RadarParser, RestartsWhenHeaderBreaksInMiddle) {
    RadarParser parser;
    constexpr RadarReport expected_report{TargetState::kStationary, 79, 79};
    constexpr uint8_t break_header[] = {0xF4, 0xF3, 0xF2};
    const auto break_result = feedAll(parser, break_header, sizeof(break_header));
    EXPECT_FALSE(break_result.has_value());
    const auto result = feedAll(parser, kStationary, sizeof(kStationary));
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(expected_report.state, result->state);
    EXPECT_EQ(expected_report.moving_distance_cm, result->moving_distance_cm);
    EXPECT_EQ(expected_report.stationary_distance_cm, result->stationary_distance_cm);
}

TEST(RadarParser, IgnoresBrokenHeader) {
    RadarParser parser;
    const auto result = feedAll(parser, kBrokenHeader, sizeof(kBrokenHeader));
    EXPECT_FALSE(result.has_value());
}

TEST(RadarParser, IgnoresFrameWithoutHeader) {
    RadarParser parser;
    const auto result = feedAll(parser, kWithoutHeader, sizeof(kWithoutHeader));
    EXPECT_FALSE(result.has_value());
}

TEST(RadarParser, RejectsWrongTail) {
    RadarParser parser;
    const auto result = feedAll(parser, kWrongTail, sizeof(kWrongTail));
    EXPECT_FALSE(result.has_value());
}

TEST(RadarParser, RejectsTailWithRepeatedByte) {
    RadarParser parser;
    const auto result = feedAll(parser, kRepeatedTailByte, sizeof(kRepeatedTailByte));
    EXPECT_FALSE(result.has_value());
}

TEST(RadarParser, LosesNextFrameAfterMissingTail) {
    RadarParser parser;
    constexpr RadarReport expected_report{TargetState::kStationary, 79, 79};
    const auto broken_frame = feedAll(parser, kWithoutTail, sizeof(kWithoutTail));
    EXPECT_FALSE(broken_frame.has_value());
    const auto lost_frame = feedAll(parser, kStationary, sizeof(kStationary));
    EXPECT_FALSE(lost_frame.has_value());
    const auto result = feedAll(parser, kStationary, sizeof(kStationary));
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(expected_report.state, result->state);
    EXPECT_EQ(expected_report.moving_distance_cm, result->moving_distance_cm);
    EXPECT_EQ(expected_report.stationary_distance_cm, result->stationary_distance_cm);
}

TEST(RadarParser, RecoversAfterBadTail) {
    RadarParser parser;
    constexpr RadarReport expected_report{TargetState::kStationary, 79, 79};
    const auto result_wrong_tail = feedAll(parser, kWrongTail, sizeof(kWrongTail));
    EXPECT_FALSE(result_wrong_tail.has_value());
    const auto result = feedAll(parser, kStationary, sizeof(kStationary));
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(expected_report.state, result->state);
    EXPECT_EQ(expected_report.moving_distance_cm, result->moving_distance_cm);
    EXPECT_EQ(expected_report.stationary_distance_cm, result->stationary_distance_cm);
}

TEST(RadarParser, RejectsTooLongLength) {
    RadarParser parser;
    constexpr RadarReport expected_report{TargetState::kStationary, 79, 79};
    const auto too_long_length = feedAll(parser, kTooLongLength, sizeof(kTooLongLength));
    EXPECT_FALSE(too_long_length.has_value());
    const auto result = feedAll(parser, kStationary, sizeof(kStationary));
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(expected_report.state, result->state);
    EXPECT_EQ(expected_report.moving_distance_cm, result->moving_distance_cm);
    EXPECT_EQ(expected_report.stationary_distance_cm, result->stationary_distance_cm);
}

TEST(RadarParser, RejectsDataShorterThanLength) {
    RadarParser parser;
    const auto result = feedAll(parser, kDataShorterThanLength, sizeof(kDataShorterThanLength));
    EXPECT_FALSE(result.has_value());
}

TEST(RadarParser, RejectsDataLongerThanLength) {
    RadarParser parser;
    const auto result = feedAll(parser, kDataLongerThanLength, sizeof(kDataLongerThanLength));
    EXPECT_FALSE(result.has_value());
}

TEST(RadarParser, RejectsZeroLength) {
    RadarParser parser;
    constexpr RadarReport expected_report{TargetState::kStationary, 79, 79};
    const auto zero_result = feedAll(parser, kZeroLength, sizeof(kZeroLength));
    EXPECT_FALSE(zero_result.has_value());
    const auto result = feedAll(parser, kStationary, sizeof(kStationary));
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(expected_report.state, result->state);
    EXPECT_EQ(expected_report.moving_distance_cm, result->moving_distance_cm);
    EXPECT_EQ(expected_report.stationary_distance_cm, result->stationary_distance_cm);
}

TEST(RadarParser, RejectsTooShortForReport) {
    RadarParser parser;
    const auto result = feedAll(parser, kTooShortForReport, sizeof(kTooShortForReport));
    EXPECT_FALSE(result.has_value());
}

TEST(RadarParser, RejectsUnknownTargetState) {
    RadarParser parser;
    const auto result = feedAll(parser, kUnknownTargetState, sizeof(kUnknownTargetState));
    EXPECT_FALSE(result.has_value());
}

TEST(RadarParser, RejectsWrongDataHead) {
    RadarParser parser;
    const auto result = feedAll(parser, kWrongDataHead, sizeof(kWrongDataHead));
    EXPECT_FALSE(result.has_value());
}

TEST(RadarReport, IsPresentWhenStationary) {
    constexpr RadarReport report{TargetState::kStationary, 79, 79};
    EXPECT_TRUE(report.isPresent());
}

TEST(RadarReport, IsPresentWhenMoving) {
    constexpr RadarReport report{TargetState::kMoving, 79, 79};
    EXPECT_TRUE(report.isPresent());
}

TEST(RadarReport, IsNotPresentWhenNone) {
    constexpr RadarReport report{TargetState::kNone, 328, 328};
    EXPECT_FALSE(report.isPresent());
}

TEST(RadarReport, IsPresentWhenBoth) {
    constexpr RadarReport report{TargetState::kBoth, 83, 79};
    EXPECT_TRUE(report.isPresent());
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
