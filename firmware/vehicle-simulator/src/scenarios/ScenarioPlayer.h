#pragma once

#include <cstddef>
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
            case SimScenario::kTrafficLight:
                play(kLightTraffic, t);
                break;
            case SimScenario::kTrafficHeavy:
                play(kHeavyTraffic, t);
                break;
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
    struct Phase {
        float seconds;
        float fromKph;
        float toKph;
        float fromRpm;
        float toRpm;
        float pulseMs;
    };
    // Same shapes as scripts/simulate_traffic.py: about 4 and 7 km/L.
    static constexpr Phase kHeavyTraffic[] = {
        {4.0F, 0.0F, 15.0F, 900.0F, 1700.0F, 4.0F},   {5.0F, 15.0F, 15.0F, 1300.0F, 1300.0F, 2.8F},
        {3.0F, 15.0F, 0.0F, 1300.0F, 800.0F, 0.0F},   {10.0F, 0.0F, 0.0F, 800.0F, 800.0F, 2.6F},
        {7.0F, 0.0F, 30.0F, 1000.0F, 2300.0F, 4.5F},  {8.0F, 30.0F, 30.0F, 1700.0F, 1700.0F, 2.8F},
        {5.0F, 30.0F, 0.0F, 1700.0F, 800.0F, 0.0F},   {8.0F, 0.0F, 0.0F, 800.0F, 800.0F, 2.6F},
    };
    static constexpr Phase kLightTraffic[] = {
        {3.0F, 0.0F, 15.0F, 1000.0F, 2200.0F, 4.7F},  {3.0F, 15.0F, 30.0F, 1500.0F, 2200.0F, 4.7F},
        {4.0F, 30.0F, 45.0F, 1600.0F, 2200.0F, 4.7F}, {22.0F, 45.0F, 45.0F, 1700.0F, 1700.0F, 3.2F},
        {7.0F, 45.0F, 0.0F, 1700.0F, 800.0F, 0.0F},   {6.0F, 0.0F, 0.0F, 800.0F, 800.0F, 2.6F},
        {3.0F, 0.0F, 15.0F, 1000.0F, 2200.0F, 4.7F},  {3.0F, 15.0F, 30.0F, 1500.0F, 2200.0F, 4.7F},
        {4.0F, 30.0F, 45.0F, 1600.0F, 2200.0F, 4.7F}, {22.0F, 45.0F, 45.0F, 1700.0F, 1700.0F, 3.2F},
        {7.0F, 45.0F, 0.0F, 1700.0F, 800.0F, 0.0F},   {6.0F, 0.0F, 0.0F, 800.0F, 800.0F, 2.6F},
        // First, second and third gears stretched to 4000-5000 rpm.
        {3.0F, 0.0F, 35.0F, 1200.0F, 5000.0F, 8.0F},  {4.0F, 35.0F, 65.0F, 2900.0F, 4800.0F, 8.0F},
        {3.0F, 65.0F, 75.0F, 3300.0F, 4000.0F, 8.0F}, {18.0F, 75.0F, 60.0F, 2300.0F, 1900.0F, 2.6F},
        {9.0F, 60.0F, 0.0F, 1900.0F, 800.0F, 0.0F},   {6.0F, 0.0F, 0.0F, 800.0F, 800.0F, 2.6F},
    };

    template <size_t N>
    void play(const Phase (&phases)[N], float seconds) {
        float total = 0.0F;
        for (const Phase& phase : phases) {
            total += phase.seconds;
        }
        float t = cycle(seconds, total);
        for (const Phase& phase : phases) {
            if (t < phase.seconds) {
                const float k = t / phase.seconds;
                set(phase.fromRpm + (phase.toRpm - phase.fromRpm) * k,
                    phase.fromKph + (phase.toKph - phase.fromKph) * k, phase.pulseMs);
                return;
            }
            t -= phase.seconds;
        }
    }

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
