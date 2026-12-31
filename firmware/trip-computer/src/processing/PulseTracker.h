#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace corolla {

struct PulseReading {
    uint32_t totalPulses = 0U;  // Monotonic: consumers integrate differences.
    uint64_t totalHighUs = 0U;
    float frequencyHz = 0.0F;
    float highMs = 0.0F;
    bool active = false;
    bool heldActive = false;  // Stuck at the active level for longer than any pulse.
};

// Turns timestamped edges into frequency, pulse width and running totals.
class PulseTracker {
public:
    PulseTracker(uint32_t minPeriodUs, uint32_t timeoutUs)
        : minPeriodUs_(minPeriodUs), timeoutUs_(timeoutUs) {}

    // Current pin level, for a line that never produced an edge.
    void onLevel(bool level) { level_ = level; }

    void onEdge(bool level, uint64_t timestampUs) {
        level_ = level;
        lastEdgeUs_ = timestampUs;
        if (level) {
            onRise(timestampUs);
        } else if (high_) {
            high_ = false;
            if (timestampUs - lastRiseUs_ > timeoutUs_) {
                return;  // A wire coming back, not a pulse: never count it as fuel.
            }
            lastHighUs_ = static_cast<uint32_t>(timestampUs - lastRiseUs_);
            totalHighUs_ += lastHighUs_;
        }
    }

    PulseReading read(uint64_t nowUs) const {
        PulseReading reading{};
        reading.totalPulses = totalPulses_;
        reading.totalHighUs = totalHighUs_;
        reading.heldActive = level_ && nowUs > lastEdgeUs_ && nowUs - lastEdgeUs_ > timeoutUs_;
        const uint64_t sinceRiseUs = nowUs > lastRiseUs_ ? nowUs - lastRiseUs_ : 0U;
        if (!hasRise_ || sinceRiseUs > timeoutUs_ || periodCount_ == 0U) {
            return reading;
        }
        // Average the newest periods, up to kWindowUs.
        uint64_t sumUs = 0U;
        uint32_t used = 0U;
        while (used < periodCount_ && (used == 0U || sumUs < kWindowUs)) {
            sumUs += periodsUs_[(nextPeriod_ + periodsUs_.size() - 1U - used) % periodsUs_.size()];
            ++used;
        }
        float periodUs = static_cast<float>(sumUs) / static_cast<float>(used);
        // A pulse later than expected means it is slowing down: follow it at once.
        if (static_cast<float>(sinceRiseUs) > periodUs) {
            periodUs = static_cast<float>(sinceRiseUs);
        }
        reading.frequencyHz = 1000000.0F / periodUs;
        reading.highMs = static_cast<float>(lastHighUs_) / 1000.0F;
        reading.active = true;
        return reading;
    }

private:
    void onRise(uint64_t timestampUs) {
        if (hasRise_) {
            const uint64_t periodUs = timestampUs - lastRiseUs_;
            if (periodUs < minPeriodUs_) {
                return;  // Glitch: faster than physically possible.
            }
            if (periodUs > timeoutUs_) {
                periodCount_ = 0U;  // Restart after silence; that gap is not a period.
            } else {
                periodsUs_[nextPeriod_] = static_cast<uint32_t>(periodUs);
                nextPeriod_ = (nextPeriod_ + 1U) % periodsUs_.size();
                if (periodCount_ < periodsUs_.size()) {
                    ++periodCount_;
                }
            }
        }
        hasRise_ = true;
        high_ = true;
        lastRiseUs_ = timestampUs;
        ++totalPulses_;
    }

    static constexpr uint64_t kWindowUs = 250000U;

    uint32_t minPeriodUs_;
    uint32_t timeoutUs_;
    std::array<uint32_t, 16> periodsUs_{};
    size_t nextPeriod_ = 0U;
    size_t periodCount_ = 0U;
    uint64_t lastRiseUs_ = 0U;
    uint64_t lastEdgeUs_ = 0U;
    uint64_t totalHighUs_ = 0U;
    uint32_t lastHighUs_ = 0U;
    uint32_t totalPulses_ = 0U;
    bool hasRise_ = false;
    bool high_ = false;
    bool level_ = false;
};

}  // namespace corolla
