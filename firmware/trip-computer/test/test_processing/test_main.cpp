#include <unity.h>

#include "processing/ButtonGesture.h"
#include "processing/EdgeRing.h"
#include "processing/PulseTracker.h"

using namespace corolla;

void setUp() {}
void tearDown() {}

static uint64_t feed(PulseTracker& tracker, uint64_t startUs, int count, uint32_t periodUs,
                     uint32_t highUs) {
    for (int i = 0; i < count; ++i, startUs += periodUs) {
        tracker.onEdge(true, startUs);
        tracker.onEdge(false, startUs + highUs);
    }
    return startUs;
}

void test_tracker_measures_reference_injector() {
    PulseTracker tracker(4000U, 500000U);
    const uint64_t end = feed(tracker, 1000U, 10, 100000U, 2000U);
    const PulseReading reading = tracker.read(end - 50000U);
    TEST_ASSERT_TRUE(reading.active);
    TEST_ASSERT_FLOAT_WITHIN(0.01F, 10.0F, reading.frequencyHz);
    TEST_ASSERT_FLOAT_WITHIN(0.001F, 2.0F, reading.highMs);
    TEST_ASSERT_EQUAL_UINT32(10U, reading.totalPulses);
    TEST_ASSERT_EQUAL_UINT64(20000U, reading.totalHighUs);
}

void test_tracker_never_freezes_after_signal_loss() {
    PulseTracker tracker(1000U, 500000U);
    const uint64_t end = feed(tracker, 0U, 10, 50000U, 25000U);
    TEST_ASSERT_TRUE(tracker.read(end + 200000U).frequencyHz < 5.0F);  // Already falling.
    const PulseReading lost = tracker.read(end + 600000U);
    TEST_ASSERT_FALSE(lost.active);
    TEST_ASSERT_EQUAL_FLOAT(0.0F, lost.frequencyHz);
    TEST_ASSERT_EQUAL_UINT32(10U, lost.totalPulses);
    // The silent gap must not be measured as a period when pulses return.
    const uint64_t again = feed(tracker, end + 5000000U, 3, 50000U, 25000U);
    TEST_ASSERT_FLOAT_WITHIN(0.01F, 20.0F, tracker.read(again - 40000U).frequencyHz);
}

void test_tracker_ignores_glitches_and_stray_falls() {
    PulseTracker tracker(1000U, 500000U);
    tracker.onEdge(false, 10U);
    TEST_ASSERT_EQUAL_UINT64(0U, tracker.read(20U).totalHighUs);
    tracker.onEdge(true, 1000U);
    tracker.onEdge(false, 1100U);
    tracker.onEdge(true, 1200U);  // 200 us after the previous rise.
    tracker.onEdge(false, 1250U);
    TEST_ASSERT_EQUAL_UINT32(1U, tracker.read(1300U).totalPulses);
    TEST_ASSERT_EQUAL_UINT64(100U, tracker.read(1300U).totalHighUs);
    TEST_ASSERT_FALSE(tracker.read(1300U).active);  // One pulse gives no frequency.
}

void test_tracker_reports_a_loose_wire_and_never_counts_it() {
    PulseTracker tracker(4000U, 500000U);
    const uint64_t end = feed(tracker, 1000U, 10, 100000U, 2000U);
    TEST_ASSERT_FALSE(tracker.read(end + 1000000U).heldActive);  // Resting: fuel cut.
    tracker.onEdge(true, end);
    TEST_ASSERT_FALSE(tracker.read(end + 100000U).heldActive);
    TEST_ASSERT_TRUE(tracker.read(end + 600000U).heldActive);
    tracker.onEdge(false, end + 60000000U);
    TEST_ASSERT_FALSE(tracker.read(end + 60000001U).heldActive);
    TEST_ASSERT_EQUAL_UINT64(20000U, tracker.read(end + 60000001U).totalHighUs);

    PulseTracker neverConnected(4000U, 500000U);
    neverConnected.onLevel(true);
    TEST_ASSERT_TRUE(neverConnected.read(600000U).heldActive);
}

void test_ring_keeps_order_and_counts_overflow() {
    EdgeRing<4> ring;
    for (uint64_t i = 0U; i < 6U; ++i) {
        ring.push({i, 1U, true});
    }
    TEST_ASSERT_EQUAL_UINT32(2U, ring.dropped());
    EdgeEvent event;
    for (uint64_t i = 0U; i < 4U; ++i) {
        TEST_ASSERT_TRUE(ring.pop(event));
        TEST_ASSERT_EQUAL_UINT64(i, event.timestampUs);
    }
    TEST_ASSERT_FALSE(ring.pop(event));
}

// Holds a button combination for a while; returns the only event seen.
static UiEvent hold(ButtonGesture& buttons, bool left, bool right, uint32_t ms, uint32_t& now) {
    UiEvent seen = UiEvent::kNone;
    for (const uint32_t end = now + ms; now < end; now += 10U) {
        const UiEvent event = buttons.update(left, right, now);
        if (event != UiEvent::kNone) {
            TEST_ASSERT_TRUE(seen == UiEvent::kNone);
            seen = event;
        }
    }
    return seen;
}

void test_buttons() {
    ButtonGesture buttons;
    uint32_t now = 0U;
    TEST_ASSERT_TRUE(hold(buttons, true, false, 20U, now) == UiEvent::kNone);  // Bounce.
    TEST_ASSERT_TRUE(hold(buttons, false, false, 100U, now) == UiEvent::kNone);
    TEST_ASSERT_TRUE(hold(buttons, true, false, 200U, now) == UiEvent::kNone);
    TEST_ASSERT_TRUE(hold(buttons, false, false, 100U, now) == UiEvent::kLeftShort);
    TEST_ASSERT_TRUE(hold(buttons, false, true, 3000U, now) == UiEvent::kRightLong);
    TEST_ASSERT_TRUE(hold(buttons, false, false, 100U, now) == UiEvent::kNone);
    TEST_ASSERT_TRUE(hold(buttons, true, false, 50U, now) == UiEvent::kNone);
    TEST_ASSERT_TRUE(hold(buttons, true, true, 2000U, now) == UiEvent::kBoth);
    TEST_ASSERT_TRUE(hold(buttons, false, true, 2000U, now) == UiEvent::kNone);
    TEST_ASSERT_TRUE(hold(buttons, false, false, 100U, now) == UiEvent::kNone);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_tracker_measures_reference_injector);
    RUN_TEST(test_tracker_never_freezes_after_signal_loss);
    RUN_TEST(test_tracker_ignores_glitches_and_stray_falls);
    RUN_TEST(test_tracker_reports_a_loose_wire_and_never_counts_it);
    RUN_TEST(test_ring_keeps_order_and_counts_overflow);
    RUN_TEST(test_buttons);
    return UNITY_END();
}
