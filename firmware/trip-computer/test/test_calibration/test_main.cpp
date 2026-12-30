#include "domain/CalibrationConfig.h"
#include "test_support/FloatUtils.h"
#include "unity.h"

void setUp() {}

void tearDown() {}

// Hypothetical validation-only curve; NOT real calibration data.
static void fillFakeFuelCurve(corolla::domain::FuelCalibration& fuel) {
    fuel.points[0] = {0.5F, 0.0F};
    fuel.points[1] = {1.5F, 20.0F};
    fuel.points[2] = {2.5F, 50.0F};
    fuel.pointCount = 3U;
}

void test_default_config_is_invalid_until_measured() {
    const corolla::domain::CalibrationConfig defaults{};
    TEST_ASSERT_FALSE(defaults.isValid());
    TEST_ASSERT_FALSE(defaults.speed.isValid());
    TEST_ASSERT_FALSE(defaults.rpm.isValid());
    TEST_ASSERT_FALSE(defaults.injector.isValid());
    TEST_ASSERT_FALSE(defaults.fuel.isValid());
}

void test_tank_total_is_confirmed_50l() {
    const corolla::domain::CalibrationConfig cfg{};
    TEST_ASSERT_EQUAL_FLOAT(50.0F, cfg.fuel.totalTankLiters);
}

void test_validation_rejects_zero_flow_rate() {
    corolla::domain::CalibrationConfig cfg{};
    // Hypothetical validation-only values; NOT real calibration data.
    cfg.speed.pulsesPerKm = 1U;
    cfg.rpm.pulsesPerRevolution = 1U;
    fillFakeFuelCurve(cfg.fuel);
    TEST_ASSERT_FALSE(cfg.isValid());  // injector.flowRateCcMin is still zero.
}

void test_full_fake_config_passes_validation() {
    corolla::domain::CalibrationConfig cfg{};
    // Hypothetical validation-only values; NOT real calibration data.
    cfg.speed.pulsesPerKm = 1U;
    cfg.rpm.pulsesPerRevolution = 1U;
    cfg.injector.flowRateCcMin = 1.0F;
    fillFakeFuelCurve(cfg.fuel);
    TEST_ASSERT_TRUE(cfg.isValid());
}

void test_fuel_curve_rejects_bad_shapes() {
    corolla::domain::FuelCalibration fuel{};
    fillFakeFuelCurve(fuel);
    TEST_ASSERT_TRUE(fuel.isValid());
    fuel.pointCount = 1U;
    TEST_ASSERT_FALSE(fuel.isValid());
    fuel.pointCount = 9U;  // Regression: used to pass and would read past the array.
    TEST_ASSERT_FALSE(fuel.isValid());
    fillFakeFuelCurve(fuel);
    fuel.points[1].liters = 60.0F;
    TEST_ASSERT_FALSE(fuel.isValid());
    fillFakeFuelCurve(fuel);
    fuel.points[1].adcValue = 0.5F;
    TEST_ASSERT_FALSE(fuel.isValid());
    fuel.points[1].adcValue = NAN;
    TEST_ASSERT_FALSE(fuel.isValid());
}

void test_approx_float_helper() {
    TEST_ASSERT_TRUE(corolla::test_support::approximatelyEqual(1.0F, 1.0000001F, 1e-4F, 1e-4F));
    TEST_ASSERT_FALSE(corolla::test_support::approximatelyEqual(1.0F, 2.0F, 0.01F, 0.01F));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_default_config_is_invalid_until_measured);
    RUN_TEST(test_tank_total_is_confirmed_50l);
    RUN_TEST(test_validation_rejects_zero_flow_rate);
    RUN_TEST(test_full_fake_config_passes_validation);
    RUN_TEST(test_fuel_curve_rejects_bad_shapes);
    RUN_TEST(test_approx_float_helper);
    return UNITY_END();
}