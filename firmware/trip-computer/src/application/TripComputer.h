#pragma once

#include "diagnostics/SignalSupervisor.h"
#include "domain/CalibrationConfig.h"
#include "domain/ConsumptionEngine.h"
#include "domain/FuelCurve.h"
#include "domain/RangeEngine.h"
#include "domain/TripEngine.h"
#include "inputs/AcquisitionSample.h"
#include "models/DashboardState.h"
#include "storage/TripRecord.h"

namespace corolla {

// Turns raw samples into one consistent dashboard snapshot. Hardware free.
class TripComputer {
public:
    explicit TripComputer(const domain::CalibrationConfig& calibration);

    const DashboardState& process(const AcquisitionSample& sample);
    void resetTrip();
    void restore(const TripRecord& record);
    TripRecord record() const;

private:
    void updateVehicle(const AcquisitionSample& sample);
    void updateFuel(const AcquisitionSample& sample);
    void updateSignals(const AcquisitionSample& sample, uint32_t deltaMs);
    void updateTrip();
    void updateRange(uint32_t deltaMs);
    void updateFault();

    domain::CalibrationConfig calibration_;
    domain::TripEngine trip_;
    domain::ConsumptionEngine consumption_;
    domain::RangeEngine range_;
    SignalSupervisor supervisor_;
    double averageKm_ = 0.0;
    double averageLiters_ = 0.0;
    uint32_t rangeAgeMs_ = 0U;
    float rangeLiters_ = 0.0F;
    AcquisitionSample previous_{};
    DashboardState state_{};
    float fastFuelVolts_ = 0.0F;
    float filteredFuelVolts_ = 0.0F;
    bool hasPrevious_ = false;
    bool hasFuelFilter_ = false;
};

}  // namespace corolla
