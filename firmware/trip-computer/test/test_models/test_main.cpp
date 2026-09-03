#include "models/DashboardState.h"
#include "models/FaultCode.h"
#include "models/SystemState.h"
#include "models/TripState.h"
#include "models/VehicleState.h"
#include "unity.h"

void setUp() {}

void tearDown() {}

void test_vehicle_state_defaults_to_zero() {
    const corolla::VehicleState state{};
    TEST_ASSERT_EQUAL_UINT32(0U, state.rpm);
    TEST_ASSERT_EQUAL_FLOAT(0.0F, state.speedKph);
    TEST_ASSERT_EQUAL_FLOAT(0.0F, state.injectorPulseMs);
    TEST_ASSERT_EQUAL_FLOAT(0.0F, state.injectorDuty);
    TEST_ASSERT_EQUAL_FLOAT(0.0F, state.fuelLiters);
    TEST_ASSERT_EQUAL_FLOAT(0.0F, state.fuelPercent);
    TEST_ASSERT_FALSE(state.illuminationOn);
    TEST_ASSERT_EQUAL_UINT64(0ULL, state.timestampUs);
}

void test_trip_state_defaults_to_zero() {
    const corolla::TripState state{};
    TEST_ASSERT_EQUAL_FLOAT(0.0F, state.distanceKm);
    TEST_ASSERT_EQUAL_UINT32(0U, state.elapsedSeconds);
    TEST_ASSERT_EQUAL_FLOAT(0.0F, state.averageSpeedKph);
    TEST_ASSERT_EQUAL_FLOAT(0.0F, state.instantConsumptionKmL);
    TEST_ASSERT_EQUAL_FLOAT(0.0F, state.averageConsumptionKmL);
    TEST_ASSERT_EQUAL_FLOAT(0.0F, state.fuelUsedLiters);
    TEST_ASSERT_EQUAL_FLOAT(0.0F, state.estimatedRangeKm);
}

void test_system_state_defaults_to_no_fault() {
    const corolla::SystemState state{};
    TEST_ASSERT_EQUAL_UINT32(0U, state.uptimeSeconds);
    TEST_ASSERT_EQUAL_INT32(0, state.freeHeapBytes);
    TEST_ASSERT_EQUAL(corolla::FaultCode::kNone, state.lastFault);
}

void test_dashboard_state_aggregates_layers() {
    corolla::DashboardState snapshot{};
    snapshot.vehicle.rpm = 800U;
    snapshot.vehicle.speedKph = 42.0F;
    snapshot.trip.distanceKm = 12.5F;
    snapshot.system.lastFault = corolla::FaultCode::kCalibrationInvalid;

    TEST_ASSERT_EQUAL_UINT32(800U, snapshot.vehicle.rpm);
    TEST_ASSERT_EQUAL_FLOAT(42.0F, snapshot.vehicle.speedKph);
    TEST_ASSERT_EQUAL_FLOAT(12.5F, snapshot.trip.distanceKm);
    TEST_ASSERT_EQUAL(corolla::FaultCode::kCalibrationInvalid, snapshot.system.lastFault);
}

void test_fault_none_is_zero_and_enum_is_ordered() {
    TEST_ASSERT_EQUAL_UINT8(0U, static_cast<uint8_t>(corolla::FaultCode::kNone));
    TEST_ASSERT_TRUE(static_cast<uint8_t>(corolla::FaultCode::kSpdSignalInvalid) >
                     static_cast<uint8_t>(corolla::FaultCode::kNone));
    TEST_ASSERT_EQUAL(corolla::FaultSeverity::kInfo,
                      corolla::FaultSeverity::kInfo);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_vehicle_state_defaults_to_zero);
    RUN_TEST(test_trip_state_defaults_to_zero);
    RUN_TEST(test_system_state_defaults_to_no_fault);
    RUN_TEST(test_dashboard_state_aggregates_layers);
    RUN_TEST(test_fault_none_is_zero_and_enum_is_ordered);
    return UNITY_END();
}