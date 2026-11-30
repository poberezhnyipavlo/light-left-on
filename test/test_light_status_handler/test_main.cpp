#include <gtest/gtest.h>

#include "LightStatusHandler.h"

namespace {
constexpr uint16_t kOnBelow = 100;
constexpr uint16_t kOffAbove = 200;
}  // namespace

TEST(LightStatusHandler, IsOffAboveOffThreshold) {
    LightStatusHandler handler(kOnBelow, kOffAbove);
    const auto light_status = handler.update(250);
    EXPECT_EQ(light_status, LightStatus::kOff);
}

TEST(LightStatusHandler, TurnsOnBelowOnThreshold) {
    LightStatusHandler handler(kOnBelow, kOffAbove);
    const auto light_status = handler.update(90);
    EXPECT_EQ(light_status, LightStatus::kOn);
}

TEST(LightStatusHandler, TurnsOffAboveOffThreshold) {
    LightStatusHandler handler(kOnBelow, kOffAbove);
    auto light_status = handler.update(90);
    ASSERT_EQ(light_status, LightStatus::kOn);
    light_status = handler.update(250);
    EXPECT_EQ(light_status, LightStatus::kOff);
}

TEST(LightStatusHandler, TurnsOnAfterBeingOff) {
    LightStatusHandler handler(kOnBelow, kOffAbove);
    auto light_status = handler.update(250);
    ASSERT_EQ(light_status, LightStatus::kOff);
    light_status = handler.update(90);
    EXPECT_EQ(light_status, LightStatus::kOn);
}

TEST(LightStatusHandler, StaysOffInsideBand) {
    LightStatusHandler handler(kOnBelow, kOffAbove);
    auto light_status = handler.update(250);
    ASSERT_EQ(light_status, LightStatus::kOff);
    light_status = handler.update(150);
    EXPECT_EQ(light_status, LightStatus::kOff);
}

TEST(LightStatusHandler, StaysOnInsideBand) {
    LightStatusHandler handler(kOnBelow, kOffAbove);
    auto light_status = handler.update(90);
    ASSERT_EQ(light_status, LightStatus::kOn);
    light_status = handler.update(150);
    EXPECT_EQ(light_status, LightStatus::kOn);
}

TEST(LightStatusHandler, DoesNotTurnOnExactlyAtOnThreshold) {
    LightStatusHandler handler(kOnBelow, kOffAbove);
    auto light_status = handler.update(150);
    ASSERT_EQ(light_status, LightStatus::kOff);
    light_status = handler.update(100);
    EXPECT_EQ(light_status, LightStatus::kOff);
}

TEST(LightStatusHandler, DoesNotTurnOffExactlyAtOffThreshold) {
    LightStatusHandler handler(kOnBelow, kOffAbove);
    auto light_status = handler.update(90);
    ASSERT_EQ(light_status, LightStatus::kOn);
    light_status = handler.update(200);
    EXPECT_EQ(light_status, LightStatus::kOn);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
