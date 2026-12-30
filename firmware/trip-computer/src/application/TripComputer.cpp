#include "application/TripComputer.h"

namespace corolla {
namespace {

constexpr float kFuelFilterAlpha = 0.15F;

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

    // The first sample only sets the baseline for the cumulative totals.
    if (hasPrevious_ && sample.timestampUs > previous_.timestampUs) {
        const uint32_t deltaMs = static_cast<uint32_t>(sample.timestampUs / 1000U -
                                                       previous_.timestampUs / 1000U);
        const bool running = sample.rpm.active || sample.speed.active;
        const double deltaKm =
            trip_.update(sample.speed.totalPulses - previous_.speed.totalPulses, deltaMs, running);
        const double deltaLiters =
            consumption_.update(sample.injector.totalPulses - previous_.injector.totalPulses,
                                sample.injector.totalHighUs - previous_.injector.totalHighUs,
                                deltaMs);
        range_.update(deltaKm, deltaLiters);
    }
    previous_ = sample;
    hasPrevious_ = true;

    updateTrip();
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
    if (sample.fuelVoltsValid) {
        filteredFuelVolts_ = hasFuelFilter_
                                 ? filteredFuelVolts_ +
                                       kFuelFilterAlpha * (sample.fuelVolts - filteredFuelVolts_)
                                 : sample.fuelVolts;
        level = domain::interpolateFuel(calibration_.fuel, filteredFuelVolts_);
    }
    hasFuelFilter_ = sample.fuelVoltsValid;
    vehicle.fuelStatus = level.status;
    vehicle.fuelLiters = level.liters;
    vehicle.fuelPercent = level.liters * 100.0F / calibration_.fuel.totalTankLiters;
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
        consumption_.averageKmL(trip_.distanceKm(), trip.averageConsumptionKmL);

    trip.estimatedRangeKm = 0.0F;
    trip.estimatedRangeValid =
        state_.vehicle.fuelStatus == SignalStatus::kValid &&
        range_.estimateKm(state_.vehicle.fuelLiters, trip.estimatedRangeKm);
}

void TripComputer::updateFault() {
    const VehicleState& vehicle = state_.vehicle;
    FaultCode fault = FaultCode::kNone;
    if (!calibration_.isValid()) {
        fault = FaultCode::kCalibrationInvalid;
    } else if (vehicle.fuelStatus != SignalStatus::kValid) {
        fault = FaultCode::kFuelSensorOutOfRange;
    } else if (vehicle.rpmStatus != SignalStatus::kValid) {
        fault = FaultCode::kRpmSignalInvalid;
    } else if (vehicle.speedStatus == SignalStatus::kNoSignal) {
        fault = FaultCode::kSpdSignalInvalid;
    } else if (vehicle.injectorStatus == SignalStatus::kNoSignal) {
        fault = FaultCode::kInjectorSignalInvalid;
    }
    state_.system.lastFault = fault;
}

void TripComputer::resetTrip() {
    // The recent average survives on purpose: range must not vanish on a trip reset.
    trip_.reset();
    consumption_.reset();
    updateTrip();
}

void TripComputer::restore(const TripRecord& record) {
    if (!record.isValid()) {
        return;
    }
    trip_.restore(record.distanceKm, record.elapsedMs);
    consumption_.restore(record.fuelUsedLiters);
    range_.restore(record.recentKm, record.recentLiters);
    updateTrip();
}

TripRecord TripComputer::record() const {
    TripRecord record{};
    record.elapsedMs = trip_.elapsedMs();
    record.distanceKm = trip_.distanceKm();
    record.fuelUsedLiters = consumption_.fuelUsedLiters();
    record.recentKm = range_.recentKm();
    record.recentLiters = range_.recentLiters();
    return record;
}

}  // namespace corolla
