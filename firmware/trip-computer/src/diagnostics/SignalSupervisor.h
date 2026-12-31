#pragma once

#include <cstdint>

#include "inputs/AcquisitionSample.h"
#include "models/SystemState.h"
#include "models/VehicleState.h"

namespace corolla {

// Tells a loose wire from a legitimate silence (stopped car, fuel cut, engine off).
// Hardware free. A fault stays until the signal returns.
// No speed pulses means "stopped" until something proves that the car is moving: an
// impossible stop, engine braking, or a long time at driving rpm.
// Not detectable: a speed wire that comes loose at low speed (until one of the above),
// and any wire while the engine is off, except fuel.
// TODO(open_question): every limit below is a bench choice, to confirm on the vehicle.
class SignalSupervisor {
public:
    SignalFaults update(const AcquisitionSample& sample, const VehicleState& vehicle,
                        uint32_t pulsesPerKm, uint32_t deltaMs) {
        updateSpeed(sample, vehicle, pulsesPerKm, deltaMs);

        const bool moving = vehicle.speedKph > kMovingKph || faults_.speed;
        rollingMs_ = moving && !sample.rpm.active ? add(rollingMs_, deltaMs) : 0U;
        // Injection without rotation is impossible, except for an instant at key-off.
        const bool onlyInjection = !sample.rpm.active && sample.injector.active;
        onlyInjectionMs_ = onlyInjection ? add(onlyInjectionMs_, deltaMs) : 0U;
        faults_.rpm = !sample.rpm.active &&
                      (onlyInjectionMs_ >= kKeyOffMs || faults_.speed || rollingMs_ >= kNoRpmLimitMs);

        dryMs_ = sample.rpm.active && !sample.injector.active ? add(dryMs_, deltaMs) : 0U;
        const bool lineDown = sample.injector.heldActive && (sample.rpm.active || moving);
        lineDownMs_ = lineDown ? add(lineDownMs_, deltaMs) : 0U;
        faults_.injector = lineDownMs_ >= kKeyOffMs ||
                           dryMs_ >= kFuelCutLimitMs;

        updateEmptyTank(sample, vehicle, deltaMs);
        faults_.fuel = sample.fuelWireOpen || vehicle.fuelStatus != SignalStatus::kValid ||
                       emptyRunningMs_ >= kEmptyRunningLimitMs;
        return faults_;
    }

    static constexpr uint32_t kKeyOffMs = 300U;
    static constexpr uint32_t kSpeedSilenceMs = 500U;
    static constexpr float kMaxBrakingKphPerS = 43.0F;  // About 1.2 g.
    static constexpr float kDrivingRpm = 2500.0F;
    static constexpr uint32_t kRevvingLimitMs = 10000U;
    static constexpr float kEngineBrakingRpm = 1200.0F;  // Above idle.
    static constexpr uint32_t kEngineBrakingLimitMs = 3000U;
    static constexpr float kMovingKph = 10.0F;
    static constexpr uint32_t kNoRpmLimitMs = 3000U;
    static constexpr uint32_t kFuelCutLimitMs = 60000U;
    static constexpr float kEmptyLiters = 0.5F;
    static constexpr float kNotEmptyLiters = 1.0F;
    static constexpr uint32_t kEmptyRunningLimitMs = 600000U;

private:
    static uint32_t add(uint32_t total, uint32_t delta) {
        return total > UINT32_MAX - delta ? UINT32_MAX : total + delta;
    }

    // With a really empty tank the engine dies. If it keeps turning, the sender is wrong.
    // The count pauses with the engine off and restarts once the tank reads fuel again.
    void updateEmptyTank(const AcquisitionSample& sample, const VehicleState& vehicle,
                         uint32_t deltaMs) {
        if (sample.fuelWireOpen || vehicle.fuelStatus != SignalStatus::kValid) {
            return;  // Already a fault of its own: says nothing about the level.
        }
        if (vehicle.fuelLiters > kNotEmptyLiters) {
            emptyRunningMs_ = 0U;
        } else if (vehicle.fuelLiters < kEmptyLiters && sample.rpm.active) {
            emptyRunningMs_ = add(emptyRunningMs_, deltaMs);
        }
    }

    void updateSpeed(const AcquisitionSample& sample, const VehicleState& vehicle,
                     uint32_t pulsesPerKm, uint32_t deltaMs) {
        if (sample.speed.totalPulses != lastPulses_) {
            lastPulses_ = sample.speed.totalPulses;
            lastSpeedKph_ = sample.speed.active ? vehicle.speedKph : 0.0F;
            silentMs_ = 0U;
            revvingMs_ = 0U;
            engineBrakingMs_ = 0U;
            faults_.speed = false;
            return;
        }
        silentMs_ = add(silentMs_, deltaMs);
        const bool revving = static_cast<float>(vehicle.rpm) >= kDrivingRpm && !sample.speed.active;
        revvingMs_ = revving ? add(revvingMs_, deltaMs) : 0U;
        if (silentMs_ >= kSpeedSilenceMs) {
            // A car cannot stop this fast. The next pulse, if any, bounds the real speed.
            const float silentS = static_cast<float>(silentMs_) / 1000.0F;
            const float boundKph = 3600.0F / (static_cast<float>(pulsesPerKm) * silentS);
            if (lastSpeedKph_ - boundKph > kMaxBrakingKphPerS * silentS) {
                faults_.speed = true;
            }
        }
        // Only the wheels can keep the engine turning without fuel: the car is moving.
        const bool engineBraking = static_cast<float>(vehicle.rpm) >= kEngineBrakingRpm &&
                                   !sample.injector.active && !sample.injector.heldActive &&
                                   !sample.speed.active;
        engineBrakingMs_ = engineBraking ? add(engineBrakingMs_, deltaMs) : 0U;
        if (engineBrakingMs_ >= kEngineBrakingLimitMs) {
            faults_.speed = true;
        }
        if (revvingMs_ >= kRevvingLimitMs) {
            faults_.speed = true;
        }
    }

    SignalFaults faults_{};
    uint32_t lastPulses_ = 0U;
    float lastSpeedKph_ = 0.0F;
    uint32_t silentMs_ = 0U;
    uint32_t revvingMs_ = 0U;
    uint32_t engineBrakingMs_ = 0U;
    uint32_t rollingMs_ = 0U;
    uint32_t dryMs_ = 0U;
    uint32_t onlyInjectionMs_ = 0U;
    uint32_t lineDownMs_ = 0U;
    uint32_t emptyRunningMs_ = 0U;
};

}  // namespace corolla
