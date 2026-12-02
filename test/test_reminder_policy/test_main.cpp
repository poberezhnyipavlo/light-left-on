#include <gtest/gtest.h>

#include "ReminderPolicy.h"

namespace {
constexpr uint32_t kMsPerMinute = 60 * 1000;
constexpr uint32_t kFirstReminderDelayMs = 3 * kMsPerMinute;
constexpr uint32_t kRepeatIntervalMs = 1 * kMsPerMinute;
constexpr uint8_t kMaxTimesSent = 10;
}

TEST(ReminderPolicy, StaysSilentWhileSomeoneIsPresent) {
    ReminderPolicy policy{kFirstReminderDelayMs, kRepeatIntervalMs, kMaxTimesSent};
    auto result = policy.update(LightStatus::kOn, true, 0);
    EXPECT_EQ(result, ReminderAction::kNone);
    result = policy.update(LightStatus::kOn, true, 600000);
    EXPECT_EQ(result, ReminderAction::kNone);
}

TEST(ReminderPolicy, StaysSilentBeforeThreeMinutes) {
    ReminderPolicy policy{kFirstReminderDelayMs, kRepeatIntervalMs, kMaxTimesSent};
    auto result = policy.update(LightStatus::kOn, false, 0);
    EXPECT_EQ(result, ReminderAction::kNone);
    result = policy.update(LightStatus::kOn, false, 179999);
    EXPECT_EQ(result, ReminderAction::kNone);
}

TEST(ReminderPolicy, SendsGentleAfterThreeMinutes) {
    ReminderPolicy policy{kFirstReminderDelayMs, kRepeatIntervalMs, kMaxTimesSent};
    auto result = policy.update(LightStatus::kOn, false, 0);
    EXPECT_EQ(result, ReminderAction::kNone);
    result = policy.update(LightStatus::kOn, false, 180000);
    EXPECT_EQ(result, ReminderAction::kGentle);
}

TEST(ReminderPolicy, SendsAngryEveryMinuteAfterGentle) {
    ReminderPolicy policy{kFirstReminderDelayMs, kRepeatIntervalMs, kMaxTimesSent};
    auto result = policy.update(LightStatus::kOn, false, 0);
    EXPECT_EQ(result, ReminderAction::kNone);
    result = policy.update(LightStatus::kOn, false, 180000);
    EXPECT_EQ(result, ReminderAction::kGentle);
    result = policy.update(LightStatus::kOn, false, 239999);
    EXPECT_EQ(result, ReminderAction::kNone);
    result = policy.update(LightStatus::kOn, false, 240000);
    EXPECT_EQ(result, ReminderAction::kAngry);
    result = policy.update(LightStatus::kOn, false, 300000);
    EXPECT_EQ(result, ReminderAction::kAngry);
}

TEST(ReminderPolicy, StopsAfterTenMessages) {
    ReminderPolicy policy{kFirstReminderDelayMs, kRepeatIntervalMs, kMaxTimesSent};
    auto result = policy.update(LightStatus::kOn, false, 0);
    EXPECT_EQ(result, ReminderAction::kNone);
    result = policy.update(LightStatus::kOn, false, 180000);
    EXPECT_EQ(result, ReminderAction::kGentle);
    result = policy.update(LightStatus::kOn, false, 240000);
    EXPECT_EQ(result, ReminderAction::kAngry);
    result = policy.update(LightStatus::kOn, false, 300000);
    EXPECT_EQ(result, ReminderAction::kAngry);
    result = policy.update(LightStatus::kOn, false, 360000);
    EXPECT_EQ(result, ReminderAction::kAngry);
    result = policy.update(LightStatus::kOn, false, 420000);
    EXPECT_EQ(result, ReminderAction::kAngry);
    result = policy.update(LightStatus::kOn, false, 480000);
    EXPECT_EQ(result, ReminderAction::kAngry);
    result = policy.update(LightStatus::kOn, false, 540000);
    EXPECT_EQ(result, ReminderAction::kAngry);
    result = policy.update(LightStatus::kOn, false, 600000);
    EXPECT_EQ(result, ReminderAction::kAngry);
    result = policy.update(LightStatus::kOn, false, 660000);
    EXPECT_EQ(result, ReminderAction::kAngry);
    result = policy.update(LightStatus::kOn, false, 720000);
    EXPECT_EQ(result, ReminderAction::kAngry);
    result = policy.update(LightStatus::kOn, false, 780000);
    EXPECT_EQ(result, ReminderAction::kNone);
    result = policy.update(LightStatus::kOn, false, 840000);
    EXPECT_EQ(result, ReminderAction::kNone);
}

TEST(ReminderPolicy, ResetsWhenLightTurnsOff) {
    ReminderPolicy policy{kFirstReminderDelayMs, kRepeatIntervalMs, kMaxTimesSent};
    auto result = policy.update(LightStatus::kOn, false, 0);
    EXPECT_EQ(result, ReminderAction::kNone);
    result = policy.update(LightStatus::kOn, false, 180000);
    EXPECT_EQ(result, ReminderAction::kGentle);
    result = policy.update(LightStatus::kOff, false, 200000);
    EXPECT_EQ(result, ReminderAction::kNone);
    result = policy.update(LightStatus::kOn, false, 210000);
    EXPECT_EQ(result, ReminderAction::kNone);
    result = policy.update(LightStatus::kOn, false, 389999);
    EXPECT_EQ(result, ReminderAction::kNone);
    result = policy.update(LightStatus::kOn, false, 390000);
    EXPECT_EQ(result, ReminderAction::kGentle);
}

TEST(ReminderPolicy, ResetsWhenSomeoneEnters) {
    ReminderPolicy policy{kFirstReminderDelayMs, kRepeatIntervalMs, kMaxTimesSent};
    auto result = policy.update(LightStatus::kOn, false, 0);
    EXPECT_EQ(result, ReminderAction::kNone);
    result = policy.update(LightStatus::kOn, false, 180000);
    EXPECT_EQ(result, ReminderAction::kGentle);
    result = policy.update(LightStatus::kOn, true, 200000);
    EXPECT_EQ(result, ReminderAction::kNone);
    result = policy.update(LightStatus::kOn, false, 210000);
    EXPECT_EQ(result, ReminderAction::kNone);
    result = policy.update(LightStatus::kOn, false, 389999);
    EXPECT_EQ(result, ReminderAction::kNone);
    result = policy.update(LightStatus::kOn, false, 390000);
    EXPECT_EQ(result, ReminderAction::kGentle);
}

TEST(ReminderPolicy, WorksAcrossMillisOverflow) {
    ReminderPolicy policy{kFirstReminderDelayMs, kRepeatIntervalMs, kMaxTimesSent};
    auto result = policy.update(LightStatus::kOn, false, 4294966295);
    EXPECT_EQ(result, ReminderAction::kNone);
    result = policy.update(LightStatus::kOn, false, 178998);
    EXPECT_EQ(result, ReminderAction::kNone);
    result = policy.update(LightStatus::kOn, false, 178999);
    EXPECT_EQ(result, ReminderAction::kGentle);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
