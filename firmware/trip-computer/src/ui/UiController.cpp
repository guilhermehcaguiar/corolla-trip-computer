#include "ui/UiController.h"

namespace corolla {
namespace {

uint8_t step(uint8_t index, uint8_t count, bool forward) {
    return static_cast<uint8_t>((index + (forward ? 1U : count - 1U)) % count);
}

bool isCarousel(Screen screen) { return static_cast<uint8_t>(screen) < kCarouselCount; }

}  // namespace

void UiController::tick(uint32_t nowMs) {
    if (view_.boot != BootStage::kDone) {
        view_.bootMs = nowMs;
        view_.boot = nowMs < kDotsEndMs   ? BootStage::kDots
                     : nowMs < kLogoEndMs ? BootStage::kLogo
                     : nowMs < kBootEndMs ? BootStage::kModel
                                          : BootStage::kDone;
        summaryStartMs_ = nowMs;
    }
    if (view_.alert) {
        summaryStartMs_ = nowMs;  // The summary waits behind the alert.
    }
    if (view_.tripSummary && nowMs - summaryStartMs_ >= kSummaryMs) {
        view_.tripSummary = false;
    }
    if (view_.confirmReset && nowMs - confirmStartMs_ >= kConfirmTimeoutMs) {
        view_.confirmReset = false;
    }
}

void UiController::setFaults(const SignalFaults& faults) {
    if (faults.worseThan(faults_)) {
        view_.alert = true;
        view_.displayOn = true;
        view_.confirmReset = false;
    } else if (!faults.any()) {
        view_.alert = false;
    }
    faults_ = faults;
}

UiAction UiController::onEvent(UiEvent event, uint32_t nowMs) {
    if (event == UiEvent::kNone || view_.boot != BootStage::kDone) {
        return UiAction::kNone;
    }
    if (view_.alert) {
        view_.alert = false;
        return UiAction::kNone;
    }
    if (view_.tripSummary) {
        view_.tripSummary = false;
        return event == UiEvent::kRightShort ? UiAction::kResetTrip : UiAction::kNone;
    }
    if (!view_.displayOn) {
        view_.displayOn = true;  // The first press only wakes the display.
        return UiAction::kNone;
    }
    if (view_.confirmReset) {
        view_.confirmReset = false;
        return event == UiEvent::kRightShort ? UiAction::kResetTrip : UiAction::kNone;
    }
    switch (event) {
        case UiEvent::kLeftShort:
            navigate(false);
            break;
        case UiEvent::kRightShort:
            navigate(true);
            break;
        case UiEvent::kRightLong:
            view_.displayOn = false;
            break;
        case UiEvent::kLeftLong:
            if (isCarousel(view_.screen)) {
                view_.confirmReset = true;
                confirmStartMs_ = nowMs;
            } else {
                back();
            }
            break;
        case UiEvent::kBoth:
            select();
            break;
        case UiEvent::kNone:
            break;
    }
    return UiAction::kNone;
}

void UiController::navigate(bool forward) {
    if (isCarousel(view_.screen)) {
        view_.screen = static_cast<Screen>(
            step(static_cast<uint8_t>(view_.screen), kCarouselCount, forward));
    } else if (view_.screen == Screen::kMenu) {
        view_.menuIndex = step(view_.menuIndex, kMenuCount, forward);
    } else if (view_.screen == Screen::kSettings) {
        view_.settingsIndex = step(view_.settingsIndex, kSettingsCount, forward);
    } else if (view_.screen == Screen::kDisplaySettings) {
        view_.brightness =
            static_cast<Brightness>(step(static_cast<uint8_t>(view_.brightness), 3U, forward));
    } else {
        back();
    }
}

void UiController::select() {
    static constexpr Screen kMenuTargets[kMenuCount] = {Screen::kMain, Screen::kTrip,
                                                        Screen::kMaintenance, Screen::kSettings};
    static constexpr Screen kSettingsTargets[kSettingsCount] = {
        Screen::kCalibrationInfo, Screen::kDisplaySettings, Screen::kSystemInfo};

    if (view_.screen == Screen::kMenu) {
        view_.screen = kMenuTargets[view_.menuIndex];
    } else if (view_.screen == Screen::kSettings) {
        view_.screen = kSettingsTargets[view_.settingsIndex];
    } else if (isCarousel(view_.screen)) {
        view_.screen = Screen::kMenu;
    } else {
        back();
    }
}

void UiController::back() {
    switch (view_.screen) {
        case Screen::kCalibrationInfo:
        case Screen::kDisplaySettings:
        case Screen::kSystemInfo:
            view_.screen = Screen::kSettings;
            break;
        case Screen::kSettings:
        case Screen::kMaintenance:
            view_.screen = Screen::kMenu;
            break;
        default:
            view_.screen = Screen::kMain;
            break;
    }
}

}  // namespace corolla
