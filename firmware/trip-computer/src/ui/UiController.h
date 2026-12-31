#pragma once

#include <cstdint>

#include "models/SystemState.h"
#include "processing/ButtonGesture.h"

namespace corolla {

enum class Screen : uint8_t {
    // Carousel, in button order.
    kMain = 0,
    kConsumption,
    kTrip,
    kFuel,
    kSensors,
    kDiagnostics,
    // Reached through the menu.
    kMenu,
    kSettings,
    kMaintenance,
    kCalibrationInfo,
    kDisplaySettings,
    kSystemInfo,
};
constexpr uint8_t kCarouselCount = 6U;

enum class BootStage : uint8_t { kDots, kLogo, kModel, kDone };
enum class Brightness : uint8_t { kAuto = 0, kHigh, kLow };
enum class UiAction : uint8_t { kNone, kResetTrip };

struct UiView {
    BootStage boot = BootStage::kDots;
    uint32_t bootMs = 0U;
    Screen screen = Screen::kMain;
    uint8_t menuIndex = 0U;
    uint8_t settingsIndex = 0U;
    Brightness brightness = Brightness::kAuto;
    bool confirmReset = false;
    bool alert = false;
    bool tripSummary = false;
    bool displayOn = true;
};

// Navigation state machine. Hardware free.
//   left short: previous     left long: reset trip (asks first), or back in menus
//   right short: next        right long: display off/on
//   both: open menu / select
class UiController {
public:
    UiAction onEvent(UiEvent event, uint32_t nowMs);
    void tick(uint32_t nowMs);
    // A new fault opens the alert at once, even with the display off. Any button closes it.
    void setFaults(const SignalFaults& faults);
    // After the splash, shows the restored trip: right resets it, anything else (or
    // nothing for kSummaryMs) keeps counting on top of it.
    void offerTripSummary() { view_.tripSummary = true; }
    const UiView& view() const { return view_; }

    static constexpr uint32_t kDotsEndMs = 500U;
    static constexpr uint32_t kLogoEndMs = 1300U;
    static constexpr uint32_t kBootEndMs = 2000U;
    static constexpr uint32_t kSummaryMs = 10000U;
    static constexpr uint32_t kConfirmTimeoutMs = 6000U;
    static constexpr uint8_t kMenuCount = 4U;
    static constexpr uint8_t kSettingsCount = 3U;

private:
    void navigate(bool forward);
    void select();
    void back();

    UiView view_{};
    SignalFaults faults_{};
    uint32_t summaryStartMs_ = 0U;
    uint32_t confirmStartMs_ = 0U;
};

}  // namespace corolla
