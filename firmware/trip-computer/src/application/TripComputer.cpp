#include "application/TripComputer.h"

#include <cmath>

namespace corolla {
namespace {

// Per 100 ms sample. The slow filter hides ripple and slosh; a larger change (refuel,
// potentiometer) is followed at once. TODO(calibration): tune on the vehicle.
constexpr float kFuelFastAlpha = 0.15F;
constexpr float kFuelSlowAlpha = 0.02F;
constexpr float kFuelStepVolts = 0.15F;

// The range on the display is recalculated once a minute, or after a refuel.
constexpr uint32_t kRangeRefreshMs = 60000U;
constexpr float kRefuelLiters = 2.0F;

SignalStatus pulseStatus(const PulseReading& reading, bool calibrated, bool engineRunning) {
    if (!calibrated) {
        return SignalStatus::kNoSignal;
    }
    if (reading.active) {
        return SignalStatus::kValid;
    }
    return engineRunning ? SignalStatus::kNoPulses : SignalStatus::kNoSignal;
}

}  // namespace

TripComputer::TripComputer(const domain::CalibrationConfig& calibration)
    : calibration_(calibration),
      trip_(calibration.speed),
      consumption_(calibration.injector) {}

const DashboardState& TripComputer::process(const AcquisitionSample& sample) {
    updateVehicle(sample);
    updateFuel(sample);

    uint32_t deltaMs = 0U;
    // The first sample only sets the baseline for the cumulative totals.
    if (hasPrevious_ && sample.timestampUs > previous_.timestampUs) {
        deltaMs = static_cast<uint32_t>(sample.timestampUs / 1000U -
                                        previous_.timestampUs / 1000U);
        updateSignals(sample, deltaMs);
        const bool running = sample.rpm.active || sample.speed.active;
        const double deltaKm =
            trip_.update(sample.speed.totalPulses - previous_.speed.totalPulses, deltaMs, running);
        const double deltaLiters =
            consumption_.update(sample.injector.totalPulses - previous_.injector.totalPulses,
                                sample.injector.totalHighUs - previous_.injector.totalHighUs,
                                deltaMs);
        // Distance without fuel, or the opposite, would poison both averages.
        if (!state_.system.faults.speed && !state_.system.faults.injector) {
            averageKm_ += deltaKm;
            averageLiters_ += deltaLiters;
            range_.update(deltaKm, deltaLiters);
        }
    }
    previous_ = sample;
    hasPrevious_ = true;

    updateTrip();
    updateRange(deltaMs);
    state_.system.uptimeSeconds = static_cast<uint32_t>(sample.timestampUs / 1000000U);
    updateFault();
    return state_;
}

void TripComputer::updateVehicle(const AcquisitionSample& sample) {
    VehicleState& vehicle = state_.vehicle;
    const bool engineRunning = calibration_.rpm.isValid() && sample.rpm.active;

    vehicle.timestampUs = sample.timestampUs;
    vehicle.illuminationOn = sample.illuminationOn;

    vehicle.rpmStatus = pulseStatus(sample.rpm, calibration_.rpm.isValid(), false);
    vehicle.rpm = engineRunning ? static_cast<uint32_t>(
                                      sample.rpm.frequencyHz * 60.0F /
                                          static_cast<float>(calibration_.rpm.pulsesPerRevolution) +
                                      0.5F)
                                : 0U;

    vehicle.speedStatus =
        pulseStatus(sample.speed, calibration_.speed.isValid(), engineRunning);
    vehicle.speedKph = vehicle.speedStatus == SignalStatus::kValid
                           ? sample.speed.frequencyHz * 3600.0F /
                                 static_cast<float>(calibration_.speed.pulsesPerKm)
                           : 0.0F;

    vehicle.injectorStatus =
        pulseStatus(sample.injector, calibration_.injector.isValid(), engineRunning);
    vehicle.injectorPulseMs = sample.injector.active ? sample.injector.highMs : 0.0F;
    vehicle.injectorDuty = vehicle.injectorPulseMs * sample.injector.frequencyHz / 1000.0F;
}

void TripComputer::updateFuel(const AcquisitionSample& sample) {
    VehicleState& vehicle = state_.vehicle;
    domain::FuelLevel level{};
    const bool usable = sample.fuelVoltsValid && !sample.fuelWireOpen;
    if (usable) {
        if (hasFuelFilter_) {
            fastFuelVolts_ += kFuelFastAlpha * (sample.fuelVolts - fastFuelVolts_);
            filteredFuelVolts_ += kFuelSlowAlpha * (fastFuelVolts_ - filteredFuelVolts_);
        } else {
            fastFuelVolts_ = filteredFuelVolts_ = sample.fuelVolts;
        }
        if (std::fabs(fastFuelVolts_ - filteredFuelVolts_) > kFuelStepVolts) {
            filteredFuelVolts_ = fastFuelVolts_;
        }
        level = domain::interpolateFuel(calibration_.fuel, filteredFuelVolts_);
    }
    hasFuelFilter_ = usable;
    vehicle.fuelStatus = level.status;
    vehicle.fuelLiters = level.liters;
    vehicle.fuelPercent = level.liters * 100.0F / calibration_.fuel.totalTankLiters;
}

// A lost signal is "unknown", never zero: the UI then shows "--".
void TripComputer::updateSignals(const AcquisitionSample& sample, uint32_t deltaMs) {
    if (!calibration_.isValid()) {
        return;
    }
    VehicleState& vehicle = state_.vehicle;
    SignalFaults& faults = state_.system.faults;
    faults = supervisor_.update(sample, vehicle, calibration_.speed.pulsesPerKm, deltaMs);
    if (faults.speed) {
        vehicle.speedStatus = SignalStatus::kNoSignal;
        vehicle.speedKph = 0.0F;
    }
    if (faults.injector) {
        vehicle.injectorStatus = SignalStatus::kNoSignal;
    }
    if (faults.fuel && vehicle.fuelStatus == SignalStatus::kValid) {
        vehicle.fuelStatus = SignalStatus::kNoSignal;  // Reads empty, but the engine runs.
    }
}

void TripComputer::updateTrip() {
    TripState& trip = state_.trip;
    trip.distanceKm = static_cast<float>(trip_.distanceKm());
    trip.elapsedSeconds = static_cast<uint32_t>(trip_.elapsedMs() / 1000U);
    trip.averageSpeedKph = trip_.averageSpeedKph();
    trip.fuelUsedLiters = static_cast<float>(consumption_.fuelUsedLiters());

    trip.instantConsumptionKmL = 0.0F;
    trip.instantConsumptionValid =
        state_.vehicle.injectorStatus != SignalStatus::kNoSignal &&
        consumption_.instantKmL(state_.vehicle.speedKph, trip.instantConsumptionKmL);

    trip.averageConsumptionKmL = 0.0F;
    trip.averageConsumptionValid =
        domain::ConsumptionEngine::averageKmL(averageKm_, averageLiters_,
                                              trip.averageConsumptionKmL);
}

void TripComputer::updateRange(uint32_t deltaMs) {
    TripState& trip = state_.trip;
    const VehicleState& vehicle = state_.vehicle;
    const SignalFaults& faults = state_.system.faults;
    rangeAgeMs_ += deltaMs;

    float rangeKm = 0.0F;
    if (vehicle.fuelStatus != SignalStatus::kValid || faults.speed || faults.injector ||
        !range_.estimateKm(vehicle.fuelLiters, rangeKm)) {
        trip.estimatedRangeValid = false;
        trip.estimatedRangeKm = 0.0F;
        return;
    }
    if (trip.estimatedRangeValid && rangeAgeMs_ < kRangeRefreshMs &&
        std::fabs(vehicle.fuelLiters - rangeLiters_) < kRefuelLiters) {
        return;
    }
    trip.estimatedRangeValid = true;
    trip.estimatedRangeKm = rangeKm;
    rangeAgeMs_ = 0U;
    rangeLiters_ = vehicle.fuelLiters;
}

void TripComputer::updateFault() {
    const SignalFaults& faults = state_.system.faults;
    FaultCode fault = FaultCode::kNone;
    if (!calibration_.isValid()) {
        fault = FaultCode::kCalibrationInvalid;
    } else if (faults.fuel) {
        fault = FaultCode::kFuelSensorOutOfRange;
    } else if (faults.rpm) {
        fault = FaultCode::kRpmSignalInvalid;
    } else if (faults.speed) {
        fault = FaultCode::kSpdSignalInvalid;
    } else if (faults.injector) {
        fault = FaultCode::kInjectorSignalInvalid;
    }
    state_.system.lastFault = fault;
}

void TripComputer::resetTrip() {
    // The range restarts too, so that it always agrees with the average on the display.
    trip_.reset();
    consumption_.reset();
    averageKm_ = averageLiters_ = 0.0;
    range_.restore(0.0, 0.0);
    updateTrip();
    updateRange(0U);
}

void TripComputer::restore(const TripRecord& record) {
    if (!record.isValid()) {
        return;
    }
    trip_.restore(record.distanceKm, record.elapsedMs);
    consumption_.restore(record.fuelUsedLiters);
    averageKm_ = record.averageKm;
    averageLiters_ = record.averageLiters;
    range_.restore(record.recentKm, record.recentLiters);
    updateTrip();
}

TripRecord TripComputer::record() const {
    TripRecord record{};
    record.elapsedMs = trip_.elapsedMs();
    record.distanceKm = trip_.distanceKm();
    record.fuelUsedLiters = consumption_.fuelUsedLiters();
    record.averageKm = averageKm_;
    record.averageLiters = averageLiters_;
    record.recentKm = range_.recentKm();
    record.recentLiters = range_.recentLiters();
    return record;
}

}  // namespace corolla
