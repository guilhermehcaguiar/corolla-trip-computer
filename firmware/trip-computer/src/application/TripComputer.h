#pragma once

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
    void updateTrip();
    void updateFault();

    domain::CalibrationConfig calibration_;
    domain::TripEngine trip_;
    domain::ConsumptionEngine consumption_;
    domain::RangeEngine range_;
    AcquisitionSample previous_{};
    DashboardState state_{};
    float filteredFuelVolts_ = 0.0F;
    bool hasPrevious_ = false;
    bool hasFuelFilter_ = false;
};

}  // namespace corolla
