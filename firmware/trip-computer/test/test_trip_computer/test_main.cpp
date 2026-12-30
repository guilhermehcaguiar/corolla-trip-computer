#include <unity.h>

#include <cmath>

#include "application/TripComputer.h"
#include "config/BenchCalibration.h"

using namespace corolla;

void setUp() {}
void tearDown() {}

// Drives the real trackers with synthetic pulses, like the bench does.
class Bench {
public:
    explicit Bench(const domain::CalibrationConfig& calibration = makeBenchCalibration())
        : computer(calibration) {}

    void run(float seconds, float speedHz, float rpmHz, float injHz, float injMs,
             float fuelVolts = 1.6F) {
        const float hz[] = {speedHz, rpmHz, injHz};
        const uint64_t end = nowUs_ + static_cast<uint64_t>(seconds * 1000000.0F);
        for (int i = 0; i < 3; ++i) {
            nextUs_[i] = nowUs_;
        }
        while (nowUs_ < end) {
            nowUs_ += 100000U;
            AcquisitionSample sample{};
            PulseReading* const readings[] = {&sample.speed, &sample.rpm, &sample.injector};
            for (int i = 0; i < 3; ++i) {
                if (hz[i] > 0.0F) {
                    const uint64_t period = static_cast<uint64_t>(1000000.0F / hz[i]);
                    const uint64_t high =
                        i == 2 ? static_cast<uint64_t>(injMs * 1000.0F) : period / 2U;
                    for (; nextUs_[i] + high <= nowUs_; nextUs_[i] += period) {
                        trackers_[i].onEdge(true, nextUs_[i]);
                        trackers_[i].onEdge(false, nextUs_[i] + high);
                    }
                }
                *readings[i] = trackers_[i].read(nowUs_);
            }
            sample.fuelVolts = fuelVolts;
            sample.fuelVoltsValid = std::isfinite(fuelVolts);
            sample.timestampUs = nowUs_;
            state = computer.process(sample);
        }
    }

    TripComputer computer;
    DashboardState state{};

private:
    PulseTracker trackers_[3] = {PulseTracker(1000U, 2000000U), PulseTracker(1000U, 500000U),
                                 PulseTracker(4000U, 500000U)};
    uint64_t nextUs_[3] = {};
    uint64_t nowUs_ = 1000000U;
};

void test_reference_stimuli() {
    Bench bench;
    bench.run(60.0F, 10.0F, 20.0F, 10.0F, 2.0F);
    const VehicleState& vehicle = bench.state.vehicle;
    TEST_ASSERT_FLOAT_WITHIN(0.1F, 60.0F, vehicle.speedKph);
    TEST_ASSERT_EQUAL_UINT32(600U, vehicle.rpm);
    TEST_ASSERT_FLOAT_WITHIN(0.01F, 2.0F, vehicle.injectorPulseMs);
    TEST_ASSERT_FLOAT_WITHIN(0.001F, 0.02F, vehicle.injectorDuty);
    TEST_ASSERT_FLOAT_WITHIN(0.1F, 25.0F, vehicle.fuelLiters);
    TEST_ASSERT_TRUE(bench.state.system.lastFault == FaultCode::kNone);

    const TripState& trip = bench.state.trip;
    TEST_ASSERT_FLOAT_WITHIN(0.01F, 1.0F, trip.distanceKm);
    TEST_ASSERT_UINT32_WITHIN(1U, 60U, trip.elapsedSeconds);
    // 600 pulses x 2 ms x 200 cc/min x 4 injectors = 0.016 L.
    TEST_ASSERT_FLOAT_WITHIN(0.0002F, 0.016F, trip.fuelUsedLiters);
    TEST_ASSERT_TRUE(trip.averageConsumptionValid && trip.instantConsumptionValid);
    TEST_ASSERT_FLOAT_WITHIN(1.0F, 62.5F, trip.averageConsumptionKmL);
    TEST_ASSERT_FLOAT_WITHIN(1.0F, 62.5F, trip.instantConsumptionKmL);
    TEST_ASSERT_TRUE(trip.estimatedRangeValid);
    TEST_ASSERT_FLOAT_WITHIN(25.0F, 1562.0F, trip.estimatedRangeKm);
}

void test_nothing_connected_shows_no_data() {
    Bench bench;
    bench.run(5.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F);
    const VehicleState& vehicle = bench.state.vehicle;
    TEST_ASSERT_TRUE(vehicle.speedStatus == SignalStatus::kNoSignal);
    TEST_ASSERT_TRUE(vehicle.rpmStatus == SignalStatus::kNoSignal);
    TEST_ASSERT_TRUE(vehicle.injectorStatus == SignalStatus::kNoSignal);
    TEST_ASSERT_TRUE(vehicle.fuelStatus == SignalStatus::kOutOfRange);
    TEST_ASSERT_FALSE(bench.state.trip.instantConsumptionValid);
    TEST_ASSERT_FALSE(bench.state.trip.averageConsumptionValid);
    TEST_ASSERT_FALSE(bench.state.trip.estimatedRangeValid);
    TEST_ASSERT_EQUAL_UINT32(0U, bench.state.trip.elapsedSeconds);
}

void test_stopped_with_engine_running() {
    Bench bench;
    bench.run(5.0F, 0.0F, 26.7F, 13.3F, 2.6F);
    TEST_ASSERT_TRUE(bench.state.vehicle.speedStatus == SignalStatus::kNoPulses);
    TEST_ASSERT_EQUAL_FLOAT(0.0F, bench.state.vehicle.speedKph);
    TEST_ASSERT_FALSE(bench.state.trip.instantConsumptionValid);  // No division by zero.
    TEST_ASSERT_TRUE(bench.state.trip.fuelUsedLiters > 0.0F);
}

void test_signal_loss_never_freezes_the_value() {
    Bench bench;
    bench.run(10.0F, 10.0F, 20.0F, 10.0F, 2.0F);
    const float distanceKm = bench.state.trip.distanceKm;
    bench.run(3.0F, 0.0F, 0.0F, 0.0F, 0.0F);
    TEST_ASSERT_EQUAL_FLOAT(0.0F, bench.state.vehicle.speedKph);
    TEST_ASSERT_EQUAL_UINT32(0U, bench.state.vehicle.rpm);
    TEST_ASSERT_TRUE(bench.state.vehicle.rpmStatus == SignalStatus::kNoSignal);
    TEST_ASSERT_FLOAT_WITHIN(0.002F, distanceKm, bench.state.trip.distanceKm);
}

void test_fuel_cut_is_bounded() {
    Bench bench;
    bench.run(10.0F, 10.0F, 60.0F, 30.0F, 3.0F);
    bench.run(15.0F, 10.0F, 60.0F, 0.0F, 0.0F);
    TEST_ASSERT_TRUE(bench.state.trip.instantConsumptionValid);
    TEST_ASSERT_FLOAT_WITHIN(0.5F, 99.9F, bench.state.trip.instantConsumptionKmL);
}

void test_highway_consumption_is_plausible() {
    Bench bench;  // C3 "highway": 100 km/h, 2800 rpm, 3.4 ms.
    bench.run(120.0F, 16.667F, 93.333F, 46.667F, 3.4F);
    TEST_ASSERT_TRUE(bench.state.trip.averageConsumptionKmL > 8.0F &&
                     bench.state.trip.averageConsumptionKmL < 18.0F);
}

void test_reset_keeps_range_and_restore_round_trips() {
    Bench bench;
    bench.run(60.0F, 10.0F, 20.0F, 10.0F, 2.0F);
    const TripRecord saved = bench.computer.record();
    TEST_ASSERT_TRUE(saved.isValid());
    bench.computer.resetTrip();
    bench.run(1.0F, 10.0F, 20.0F, 10.0F, 2.0F);
    TEST_ASSERT_TRUE(bench.state.trip.distanceKm < 0.05F);
    TEST_ASSERT_TRUE(bench.state.trip.estimatedRangeValid);

    Bench other;
    other.computer.restore(saved);
    TEST_ASSERT_TRUE(other.computer.record().distanceKm == saved.distanceKm);

    TripRecord bad = saved;
    bad.distanceKm = NAN;
    TEST_ASSERT_FALSE(bad.isValid());
    bad = saved;
    bad.version = 99U;
    TEST_ASSERT_FALSE(bad.isValid());
}

void test_uncalibrated_unit_shows_nothing() {
    Bench bench{domain::CalibrationConfig{}};
    bench.run(10.0F, 10.0F, 20.0F, 10.0F, 2.0F);
    TEST_ASSERT_TRUE(bench.state.vehicle.speedStatus == SignalStatus::kNoSignal);
    TEST_ASSERT_TRUE(bench.state.vehicle.rpmStatus == SignalStatus::kNoSignal);
    TEST_ASSERT_TRUE(bench.state.vehicle.fuelStatus == SignalStatus::kNoSignal);
    TEST_ASSERT_TRUE(bench.state.system.lastFault == FaultCode::kCalibrationInvalid);
}

void test_fuel_curve_falling_and_limits() {
    domain::FuelCalibration fuel{};
    fuel.points[0] = {0.5F, 50.0F};
    fuel.points[1] = {2.5F, 0.0F};
    fuel.pointCount = 2U;
    TEST_ASSERT_FLOAT_WITHIN(0.01F, 25.0F, domain::interpolateFuel(fuel, 1.5F).liters);
    TEST_ASSERT_FLOAT_WITHIN(0.01F, 50.0F, domain::interpolateFuel(fuel, 0.45F).liters);
    TEST_ASSERT_TRUE(domain::interpolateFuel(fuel, 0.2F).status == SignalStatus::kOutOfRange);
    TEST_ASSERT_TRUE(domain::interpolateFuel(fuel, 3.0F).status == SignalStatus::kOutOfRange);
    TEST_ASSERT_TRUE(domain::interpolateFuel(fuel, NAN).status == SignalStatus::kNoSignal);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_reference_stimuli);
    RUN_TEST(test_nothing_connected_shows_no_data);
    RUN_TEST(test_stopped_with_engine_running);
    RUN_TEST(test_signal_loss_never_freezes_the_value);
    RUN_TEST(test_fuel_cut_is_bounded);
    RUN_TEST(test_highway_consumption_is_plausible);
    RUN_TEST(test_reset_keeps_range_and_restore_round_trips);
    RUN_TEST(test_uncalibrated_unit_shows_nothing);
    RUN_TEST(test_fuel_curve_falling_and_limits);
    return UNITY_END();
}
