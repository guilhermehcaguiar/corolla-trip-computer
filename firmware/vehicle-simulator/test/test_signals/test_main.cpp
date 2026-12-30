#include <unity.h>

#include "console/CommandParser.h"
#include "scenarios/ScenarioPlayer.h"
#include "signals/SimState.h"

using namespace corolla;
using namespace corolla::sim;

void setUp() {}
void tearDown() {}

void test_reference_matches_registered_stimuli() {
    TEST_ASSERT_EQUAL_UINT32(100000U, speedTrain(kReferenceState).periodUs);
    TEST_ASSERT_EQUAL_UINT32(50000U, speedTrain(kReferenceState).highUs);
    TEST_ASSERT_EQUAL_UINT32(50000U, rpmTrain(kReferenceState).periodUs);
    TEST_ASSERT_EQUAL_UINT32(100000U, injectorTrain(kReferenceState).periodUs);
    TEST_ASSERT_EQUAL_UINT32(2000U, injectorTrain(kReferenceState).highUs);
}

void test_zero_means_no_pulses() {
    const SimState stopped{};
    TEST_ASSERT_EQUAL_UINT32(0U, speedTrain(stopped).periodUs);
    TEST_ASSERT_EQUAL_UINT32(0U, injectorTrain(SimState{3000.0F, 80.0F, 0.0F, false}).periodUs);
}

void test_injector_keeps_a_low_phase() {
    const PulseTrain train = injectorTrain(SimState{8000.0F, 0.0F, 20.0F, false});
    TEST_ASSERT_TRUE(train.highUs < train.periodUs);
}

void test_scenarios_stay_in_range_and_change() {
    const SimScenario all[] = {SimScenario::kIdle, SimScenario::kCity, SimScenario::kHighway,
                               SimScenario::kAcceleration, SimScenario::kDeceleration};
    for (const SimScenario scenario : all) {
        ScenarioPlayer player;
        player.start(scenario, 1000U);
        for (uint32_t ms = 1000U; ms < 90000U; ms += 50U) {
            const SimState& state = player.state(ms);
            TEST_ASSERT_TRUE(state.rpm >= 700.0F && state.rpm <= kMaxRpm);
            TEST_ASSERT_TRUE(state.speedKph >= 0.0F && state.speedKph <= kMaxSpeedKph);
            TEST_ASSERT_TRUE(state.injectorPulseMs >= 0.0F &&
                             state.injectorPulseMs <= kMaxInjectorPulseMs);
        }
    }
    ScenarioPlayer player;
    player.start(SimScenario::kDeceleration, 0U);
    TEST_ASSERT_FLOAT_WITHIN(0.1F, 100.0F, player.state(0U).speedKph);
    TEST_ASSERT_FLOAT_WITHIN(0.1F, 50.0F, player.state(7500U).speedKph);
    TEST_ASSERT_EQUAL_FLOAT(0.0F, player.state(7500U).injectorPulseMs);  // Fuel cut.
}

void test_commands_apply() {
    ScenarioPlayer player;
    TEST_ASSERT_TRUE(runCommand("rpm 3000", player, 0U) == CommandResult::kApplied);
    TEST_ASSERT_TRUE(runCommand("  speed  80.5 ", player, 0U) == CommandResult::kApplied);
    TEST_ASSERT_TRUE(runCommand("inj 4", player, 0U) == CommandResult::kApplied);
    TEST_ASSERT_TRUE(runCommand("ill on", player, 0U) == CommandResult::kApplied);
    const SimState state = player.state(0U);
    TEST_ASSERT_EQUAL_FLOAT(3000.0F, state.rpm);
    TEST_ASSERT_EQUAL_FLOAT(80.5F, state.speedKph);
    TEST_ASSERT_EQUAL_FLOAT(4.0F, state.injectorPulseMs);
    TEST_ASSERT_TRUE(state.illuminationOn);

    TEST_ASSERT_TRUE(runCommand("scenario highway", player, 0U) == CommandResult::kApplied);
    TEST_ASSERT_EQUAL_FLOAT(100.0F, player.state(10U).speedKph);
    TEST_ASSERT_TRUE(player.state(10U).illuminationOn);  // Lights survive a scenario.
    TEST_ASSERT_TRUE(runCommand("speed 50", player, 20U) == CommandResult::kApplied);
    TEST_ASSERT_TRUE(player.scenario() == SimScenario::kManual);
    TEST_ASSERT_EQUAL_FLOAT(2800.0F, player.state(30U).rpm);

    TEST_ASSERT_TRUE(runCommand("cut rpm", player, 0U) == CommandResult::kApplied);
    TEST_ASSERT_TRUE(player.silenced().rpm);
    TEST_ASSERT_TRUE(runCommand("ref", player, 0U) == CommandResult::kApplied);
    TEST_ASSERT_FALSE(player.silenced().rpm);
    TEST_ASSERT_EQUAL_FLOAT(600.0F, player.state(0U).rpm);
}

void test_bad_commands_change_nothing() {
    ScenarioPlayer player;
    const char* const bad[] = {"rpm",         "rpm abc",   "rpm -5",    "rpm 9000",  "rpm nan",
                               "rpm 10 20",   "speed 500", "ill maybe", "cut fuel",  "scenario moon",
                               "speed 1e999", "status 1",  "xyz",       "inj 10ms"};
    for (const char* const line : bad) {
        TEST_ASSERT_TRUE_MESSAGE(runCommand(line, player, 0U) == CommandResult::kError, line);
    }
    TEST_ASSERT_TRUE(runCommand("   ", player, 0U) == CommandResult::kIgnored);
    TEST_ASSERT_TRUE(runCommand("status", player, 0U) == CommandResult::kStatus);
    TEST_ASSERT_TRUE(runCommand("help", player, 0U) == CommandResult::kHelp);
    TEST_ASSERT_EQUAL_FLOAT(600.0F, player.state(0U).rpm);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_reference_matches_registered_stimuli);
    RUN_TEST(test_zero_means_no_pulses);
    RUN_TEST(test_injector_keeps_a_low_phase);
    RUN_TEST(test_scenarios_stay_in_range_and_change);
    RUN_TEST(test_commands_apply);
    RUN_TEST(test_bad_commands_change_nothing);
    return UNITY_END();
}
