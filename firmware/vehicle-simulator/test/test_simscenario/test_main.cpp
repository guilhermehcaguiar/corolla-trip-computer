#include "protocols/SignalContracts.h"
#include "unity.h"

void setUp() {}

void tearDown() {}

void test_sim_scenario_enum_has_expected_order() {
    TEST_ASSERT_EQUAL_UINT8(0U, static_cast<uint8_t>(corolla::sim::SimScenario::kIdle));
    TEST_ASSERT_EQUAL_UINT8(1U, static_cast<uint8_t>(corolla::sim::SimScenario::kCity));
    TEST_ASSERT_EQUAL_UINT8(2U, static_cast<uint8_t>(corolla::sim::SimScenario::kHighway));
    TEST_ASSERT_EQUAL_UINT8(3U, static_cast<uint8_t>(corolla::sim::SimScenario::kAcceleration));
    TEST_ASSERT_EQUAL_UINT8(4U, static_cast<uint8_t>(corolla::sim::SimScenario::kDeceleration));
    TEST_ASSERT_EQUAL_UINT8(5U, static_cast<uint8_t>(corolla::sim::SimScenario::kManual));
    TEST_ASSERT_EQUAL_UINT8(6U, static_cast<uint8_t>(corolla::sim::SimScenario::kTrafficLight));
    TEST_ASSERT_EQUAL_UINT8(7U, static_cast<uint8_t>(corolla::sim::SimScenario::kTrafficHeavy));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_sim_scenario_enum_has_expected_order);
    return UNITY_END();
}