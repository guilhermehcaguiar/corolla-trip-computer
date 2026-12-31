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
            nextUs_[i] = nextUs_[i] > nowUs_ ? nextUs_[i] : nowUs_;  // Keep the phase.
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
            sample.injector.heldActive = injectorLineDown;
            sample.fuelWireOpen = fuelWireOpen;
            sample.fuelVolts = fuelVolts;
            sample.fuelVoltsValid = std::isfinite(fuelVolts);
            sample.timestampUs = nowUs_;
            state = computer.process(sample);
            anyFault = anyFault || state.system.faults.any();
        }
    }

    TripComputer computer;
    DashboardState state{};
    bool injectorLineDown = false;
    bool fuelWireOpen = false;
    bool anyFault = false;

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
    bench.fuelWireOpen = true;
    bench.run(5.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F);
    const VehicleState& vehicle = bench.state.vehicle;
    TEST_ASSERT_TRUE(vehicle.speedStatus == SignalStatus::kNoSignal);
    TEST_ASSERT_TRUE(vehicle.rpmStatus == SignalStatus::kNoSignal);
    TEST_ASSERT_TRUE(vehicle.injectorStatus == SignalStatus::kNoSignal);
    TEST_ASSERT_TRUE(vehicle.fuelStatus == SignalStatus::kNoSignal);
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

void test_reset_restarts_range_and_restore_round_trips() {
    Bench bench;
    bench.run(60.0F, 10.0F, 20.0F, 10.0F, 2.0F);
    const TripRecord saved = bench.computer.record();
    TEST_ASSERT_TRUE(saved.isValid());
    bench.computer.resetTrip();
    bench.run(1.0F, 10.0F, 20.0F, 10.0F, 2.0F);
    TEST_ASSERT_TRUE(bench.state.trip.distanceKm < 0.05F);
    TEST_ASSERT_FALSE(bench.state.trip.estimatedRangeValid);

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

void test_range_follows_the_trip_average_after_a_reset() {
    Bench bench;
    bench.run(600.0F, 16.667F, 93.333F, 46.667F, 3.4F);  // Highway, 13 km/L.
    bench.computer.resetTrip();
    bench.run(300.0F, 5.0F, 50.0F, 25.0F, 4.5F);  // 30 km/h, about 5.5 km/L.
    const TripState& trip = bench.state.trip;
    TEST_ASSERT_TRUE(trip.estimatedRangeValid);
    TEST_ASSERT_FLOAT_WITHIN(5.0F, bench.state.vehicle.fuelLiters * trip.averageConsumptionKmL,
                             trip.estimatedRangeKm);
}

void test_range_is_refreshed_once_a_minute_or_on_refuel() {
    Bench bench;
    bench.run(120.0F, 16.667F, 93.333F, 46.667F, 3.4F);
    int changes = 0;
    float last = bench.state.trip.estimatedRangeKm;
    for (int i = 0; i < 180; ++i) {
        bench.run(1.0F, 5.0F, 50.0F, 25.0F, 4.5F);
        changes += bench.state.trip.estimatedRangeKm != last ? 1 : 0;
        last = bench.state.trip.estimatedRangeKm;
    }
    TEST_ASSERT_EQUAL_INT(3, changes);
    bench.run(3.0F, 5.0F, 50.0F, 25.0F, 4.5F, 2.3F);
    TEST_ASSERT_TRUE(bench.state.trip.estimatedRangeKm > last * 1.2F);
}

void test_fuel_ripple_is_smoothed() {
    Bench bench;
    bench.run(10.0F, 0.0F, 26.7F, 13.3F, 2.6F, 2.69F);
    const float liters = bench.state.vehicle.fuelLiters;
    for (int i = 0; i < 20; ++i) {
        bench.run(0.5F, 0.0F, 26.7F, 13.3F, 2.6F, i % 2 == 0 ? 2.77F : 2.69F);
        TEST_ASSERT_FLOAT_WITHIN(1.0F, liters, bench.state.vehicle.fuelLiters);
    }
    bench.run(3.0F, 0.0F, 26.7F, 13.3F, 2.6F, 0.9F);  // A real change is not delayed.
    TEST_ASSERT_FLOAT_WITHIN(3.0F, 12.5F, bench.state.vehicle.fuelLiters);
}

void test_loose_wires_raise_a_fault_within_a_second() {
    Bench speed;
    speed.run(30.0F, 16.667F, 93.333F, 46.667F, 3.4F);
    speed.run(1.0F, 0.0F, 93.333F, 46.667F, 3.4F);
    TEST_ASSERT_TRUE(speed.state.system.faults.speed);
    TEST_ASSERT_FALSE(speed.state.system.faults.rpm || speed.state.system.faults.injector);
    TEST_ASSERT_TRUE(speed.state.vehicle.speedStatus == SignalStatus::kNoSignal);
    TEST_ASSERT_TRUE(speed.state.system.lastFault == FaultCode::kSpdSignalInvalid);
    speed.run(2.0F, 16.667F, 93.333F, 46.667F, 3.4F);
    TEST_ASSERT_FALSE(speed.state.system.faults.any());

    Bench rpm;
    rpm.run(30.0F, 16.667F, 93.333F, 46.667F, 3.4F);
    rpm.run(1.0F, 16.667F, 0.0F, 46.667F, 3.4F);
    TEST_ASSERT_TRUE(rpm.state.system.faults.rpm);

    Bench injector;
    injector.run(30.0F, 16.667F, 93.333F, 46.667F, 3.4F);
    injector.injectorLineDown = true;
    injector.run(0.5F, 16.667F, 93.333F, 0.0F, 0.0F);
    TEST_ASSERT_TRUE(injector.state.system.faults.injector);
    TEST_ASSERT_FALSE(injector.state.trip.estimatedRangeValid);

    Bench fuel;
    fuel.run(5.0F, 16.667F, 93.333F, 46.667F, 3.4F);
    fuel.fuelWireOpen = true;
    fuel.run(0.2F, 16.667F, 93.333F, 46.667F, 3.4F);
    TEST_ASSERT_TRUE(fuel.state.system.faults.fuel);
    TEST_ASSERT_FALSE(fuel.state.trip.estimatedRangeValid);
}

void test_normal_driving_raises_no_fault() {
    Bench bench;
    bench.run(5.0F, 0.0F, 0.0F, 0.0F, 0.0F);         // Key on, engine off.
    bench.run(20.0F, 0.0F, 26.7F, 13.3F, 2.6F);      // Idle.
    bench.run(8.0F, 0.0F, 120.0F, 60.0F, 3.0F);      // Revving while parked.
    bench.run(2.0F, 0.0F, 70.0F, 0.0F, 0.0F);        // Fuel cut as the revs fall.
    bench.run(600.0F, 0.0F, 26.7F, 13.3F, 2.6F);     // Ten minutes at a red light.
    bench.run(30.0F, 16.667F, 93.333F, 46.667F, 3.4F);
    bench.run(50.0F, 16.667F, 93.333F, 0.0F, 0.0F);  // Long descent in fuel cut.
    for (float kph = 100.0F; kph > 0.0F; kph -= 3.5F) {  // Hard braking, 35 km/h per second.
        bench.run(0.1F, kph / 6.0F, 50.0F, 25.0F, 2.6F);
    }
    bench.run(20.0F, 0.0F, 26.7F, 13.3F, 2.6F);
    bench.run(5.0F, 0.0F, 0.0F, 0.0F, 0.0F);  // Key off.
    TEST_ASSERT_FALSE(bench.anyFault);
}

void test_slow_speed_wire_loss_shows_up_when_the_car_moves() {
    Bench bench;
    bench.run(60.0F, 0.0F, 26.7F, 13.3F, 2.6F);  // Stopped: nothing to tell yet.
    TEST_ASSERT_FALSE(bench.state.system.faults.any());
    bench.run(15.0F, 0.0F, 60.0F, 30.0F, 4.0F);  // Pulling away without speed pulses.
    TEST_ASSERT_FALSE(bench.state.system.faults.any());
    bench.run(4.5F, 0.0F, 60.0F, 0.0F, 0.0F);  // Engine braking proves the movement.
    TEST_ASSERT_TRUE(bench.state.system.faults.speed);
    bench.run(30.0F, 0.0F, 26.7F, 13.3F, 2.6F);  // Still broken at the next light.
    TEST_ASSERT_TRUE(bench.state.system.faults.speed);
}

void test_loose_injector_does_not_poison_the_averages() {
    Bench bench;
    bench.run(120.0F, 16.667F, 93.333F, 46.667F, 3.4F);
    const float average = bench.state.trip.averageConsumptionKmL;
    const float distanceKm = bench.state.trip.distanceKm;
    bench.injectorLineDown = true;
    bench.run(600.0F, 16.667F, 93.333F, 0.0F, 0.0F);
    TEST_ASSERT_FLOAT_WITHIN(0.5F, average, bench.state.trip.averageConsumptionKmL);
    TEST_ASSERT_TRUE(bench.state.trip.distanceKm > distanceKm + 16.0F);
}

void test_empty_tank_is_a_fault_only_if_the_engine_keeps_running() {
    Bench bench;
    bench.run(60.0F, 16.667F, 93.333F, 46.667F, 3.4F);
    bench.run(590.0F, 16.667F, 93.333F, 46.667F, 3.4F, 0.0F);
    TEST_ASSERT_FALSE(bench.anyFault);
    TEST_ASSERT_TRUE(bench.state.vehicle.fuelStatus == SignalStatus::kValid);
    TEST_ASSERT_FLOAT_WITHIN(0.1F, 0.0F, bench.state.vehicle.fuelLiters);
    TEST_ASSERT_FLOAT_WITHIN(1.0F, 0.0F, bench.state.trip.estimatedRangeKm);
    bench.run(20.0F, 16.667F, 93.333F, 46.667F, 3.4F, 0.0F);
    TEST_ASSERT_TRUE(bench.state.system.faults.fuel);
    TEST_ASSERT_TRUE(bench.state.vehicle.fuelStatus == SignalStatus::kNoSignal);
    TEST_ASSERT_FALSE(bench.state.trip.estimatedRangeValid);
    bench.run(5.0F, 16.667F, 93.333F, 46.667F, 3.4F, 0.9F);  // The sender works again.
    TEST_ASSERT_FALSE(bench.state.system.faults.any());
    TEST_ASSERT_TRUE(bench.state.vehicle.fuelStatus == SignalStatus::kValid);
}

void test_running_out_of_fuel_is_not_a_fault() {
    Bench bench;
    bench.run(300.0F, 0.0F, 26.7F, 13.3F, 2.6F, 0.0F);
    bench.run(1800.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F);  // The engine died.
    TEST_ASSERT_FALSE(bench.anyFault);
    bench.run(5.0F, 0.0F, 26.7F, 13.3F, 2.6F, 0.9F);  // Refuelled: the count restarts.
    bench.run(590.0F, 0.0F, 26.7F, 13.3F, 2.6F, 0.0F);
    TEST_ASSERT_FALSE(bench.anyFault);
}

void test_potentiometer_ends_are_not_faults() {
    Bench bench;
    bench.run(30.0F, 0.0F, 26.7F, 13.3F, 2.6F, 0.0F);
    bench.run(30.0F, 0.0F, 26.7F, 13.3F, 2.6F, 3.3F);
    TEST_ASSERT_FALSE(bench.anyFault);
    TEST_ASSERT_FLOAT_WITHIN(0.1F, 50.0F, bench.state.vehicle.fuelLiters);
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
    TEST_ASSERT_TRUE(domain::interpolateFuel(fuel, 3.0F).status == SignalStatus::kValid);
    TEST_ASSERT_EQUAL_FLOAT(0.0F, domain::interpolateFuel(fuel, 3.0F).liters);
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
    RUN_TEST(test_reset_restarts_range_and_restore_round_trips);
    RUN_TEST(test_range_follows_the_trip_average_after_a_reset);
    RUN_TEST(test_range_is_refreshed_once_a_minute_or_on_refuel);
    RUN_TEST(test_fuel_ripple_is_smoothed);
    RUN_TEST(test_loose_wires_raise_a_fault_within_a_second);
    RUN_TEST(test_normal_driving_raises_no_fault);
    RUN_TEST(test_slow_speed_wire_loss_shows_up_when_the_car_moves);
    RUN_TEST(test_loose_injector_does_not_poison_the_averages);
    RUN_TEST(test_empty_tank_is_a_fault_only_if_the_engine_keeps_running);
    RUN_TEST(test_running_out_of_fuel_is_not_a_fault);
    RUN_TEST(test_potentiometer_ends_are_not_faults);
    RUN_TEST(test_uncalibrated_unit_shows_nothing);
    RUN_TEST(test_fuel_curve_falling_and_limits);
    return UNITY_END();
}
