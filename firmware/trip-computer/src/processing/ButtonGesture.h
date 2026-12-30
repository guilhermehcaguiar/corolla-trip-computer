#pragma once

#include <cstdint>

namespace corolla {

enum class UiEvent : uint8_t {
    kNone = 0,
    kLeftShort,
    kLeftLong,
    kRightShort,
    kRightLong,
    kBoth,
};

// Debounces two buttons and recognizes short, long and simultaneous presses.
// Long presses fire while still held, so the user gets immediate feedback.
class ButtonGesture {
public:
    UiEvent update(bool leftPressed, bool rightPressed, uint32_t nowMs) {
        left_.update(leftPressed, nowMs);
        right_.update(rightPressed, nowMs);

        if (left_.pressed && right_.pressed && !consumed_) {
            consumed_ = true;
            return UiEvent::kBoth;
        }
        UiEvent event = UiEvent::kNone;
        if (!consumed_) {
            if (left_.pressed && nowMs - left_.changedMs >= kLongPressMs) {
                event = UiEvent::kLeftLong;
            } else if (right_.pressed && nowMs - right_.changedMs >= kLongPressMs) {
                event = UiEvent::kRightLong;
            } else if (left_.released) {
                event = UiEvent::kLeftShort;
            } else if (right_.released) {
                event = UiEvent::kRightShort;
            }
            consumed_ = event == UiEvent::kLeftLong || event == UiEvent::kRightLong;
        }
        if (!left_.pressed && !right_.pressed) {
            consumed_ = false;
        }
        return event;
    }

    static constexpr uint32_t kDebounceMs = 30U;
    static constexpr uint32_t kLongPressMs = 800U;

private:
    struct Button {
        bool pressed = false;
        bool released = false;
        bool raw = false;
        uint32_t rawMs = 0U;
        uint32_t changedMs = 0U;

        void update(bool input, uint32_t nowMs) {
            released = false;
            if (input != raw) {
                raw = input;
                rawMs = nowMs;
            }
            if (raw != pressed && nowMs - rawMs >= kDebounceMs) {
                pressed = raw;
                released = !pressed;
                changedMs = nowMs;
            }
        }
    };

    Button left_;
    Button right_;
    bool consumed_ = false;
};

}  // namespace corolla
