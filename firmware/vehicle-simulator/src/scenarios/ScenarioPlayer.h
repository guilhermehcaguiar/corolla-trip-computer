#pragma once

#include <cstdint>

#include "protocols/SignalContracts.h"
#include "signals/SimState.h"

namespace corolla {
namespace sim {

// Plays the bench scenarios. Shapes are plausible, not recorded from a vehicle.
class ScenarioPlayer {
public:
    void start(SimScenario scenario, uint32_t nowMs) {
        scenario_ = scenario;
        startMs_ = nowMs;
        if (scenario != SimScenario::kManual) {
            silenced_ = {};
        }
    }

    // Any manual value freezes the current state and leaves the scenario.
    SimState& edit(uint32_t nowMs) {
        state(nowMs);
        scenario_ = SimScenario::kManual;
        return state_;
    }

    // Independent from the scenario: lights work while driving.
    void setIllumination(bool on) { state_.illuminationOn = on; }

    const SimState& state(uint32_t nowMs) {
        const float t = static_cast<float>(nowMs - startMs_) / 1000.0F;
        switch (scenario_) {
            case SimScenario::kIdle:
                set(800.0F, 0.0F, 2.6F);
                break;
            case SimScenario::kCity: {
                // 40 s cycle: 0 -> 45 -> cruise -> stop.
                const float c = cycle(t, 40.0F);
                if (c < 10.0F) {
                    set(1200.0F + 130.0F * c, 4.5F * c, 5.0F);
                } else if (c < 26.0F) {
                    set(1900.0F, 45.0F, 3.0F);
                } else if (c < 34.0F) {
                    set(1900.0F - 135.0F * (c - 26.0F), 45.0F - 5.6F * (c - 26.0F), 0.0F);
                } else {
                    set(800.0F, 0.0F, 2.6F);
                }
                break;
            }
            case SimScenario::kHighway:
                set(2800.0F, 100.0F, 3.4F);
                break;
            case SimScenario::kAcceleration: {
                const float c = cycle(t, 20.0F);
                const float k = c < 15.0F ? c / 15.0F : 1.0F;
                set(1500.0F + 2500.0F * k, 100.0F * k, c < 15.0F ? 8.0F : 3.4F);
                break;
            }
            case SimScenario::kDeceleration: {
                const float c = cycle(t, 20.0F);
                const float k = c < 15.0F ? 1.0F - c / 15.0F : 0.0F;
                // Injectors shut off while coasting in gear, as in a real fuel cut.
                set(800.0F + 2200.0F * k, 100.0F * k, k > 0.1F ? 0.0F : 2.6F);
                break;
            }
            case SimScenario::kManual:
                break;
        }
        return state_;
    }

    struct Silenced {
        bool speed = false;
        bool rpm = false;
        bool injector = false;
    };
    // Simulates a broken wire without touching the other signals.
    Silenced& silenced() { return silenced_; }
    SimScenario scenario() const { return scenario_; }

private:
    static float cycle(float seconds, float period) {
        return seconds - period * static_cast<float>(static_cast<uint32_t>(seconds / period));
    }
    void set(float rpm, float speedKph, float injectorPulseMs) {
        state_.rpm = rpm;
        state_.speedKph = speedKph > 0.0F ? speedKph : 0.0F;
        state_.injectorPulseMs = injectorPulseMs;
    }

    SimScenario scenario_ = SimScenario::kManual;
    SimState state_ = kReferenceState;
    Silenced silenced_{};
    uint32_t startMs_ = 0U;
};

}  // namespace sim
}  // namespace corolla
