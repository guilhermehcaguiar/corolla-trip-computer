#include "application/App.h"

#include "config/LogTags.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_system.h"
#include "protocols/BenchProfile.h"
#include "esp_timer.h"
#include "freertos/task.h"
#include "ui/Screens.h"

namespace corolla {
namespace {

constexpr TickType_t kPollTicks = pdMS_TO_TICKS(10U);
constexpr uint32_t kSamplePeriodMs = 100U;
constexpr uint32_t kFramePeriodMs = 50U;
constexpr uint32_t kLogPeriodMs = 1000U;
// Flash wear: at most one write per minute, and only when the trip moved.
constexpr uint32_t kCheckpointMs = 60000U;
constexpr double kCheckpointMinKm = 0.05;
constexpr double kSummaryMinKm = 0.1;  // Shorter trips have no average yet.
constexpr uint8_t kInjectorIndex = static_cast<uint8_t>(PulseChannel::kInjector);
constexpr uint8_t kContrastDay = 255U;
constexpr uint8_t kContrastNight = 40U;

uint32_t nowMs() { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }

const char* statusName(SignalStatus status) {
    switch (status) {
        case SignalStatus::kNoSignal:
            return "no-signal";
        case SignalStatus::kNoPulses:
            return "no-pulses";
        case SignalStatus::kValid:
            return "ok";
        case SignalStatus::kOutOfRange:
            return "out-of-range";
    }
    return "?";
}

}  // namespace

App::App(const domain::CalibrationConfig& calibration)
    : calibration_(calibration), computer_(calibration) {}

void App::start() {
    store_.begin();
    TripRecord record{};
    if (store_.load(record)) {
        computer_.restore(record);
        ESP_LOGI(LogTag::kNvs, "trip restored: %.2f km", record.distanceKm);
        if (record.distanceKm >= kSummaryMinKm) {
            ui_.offerTripSummary();
        }
    }

    sampleBox_ = xQueueCreate(1U, sizeof(AcquisitionSample));
    frameBox_ = xQueueCreate(1U, sizeof(Frame));
    saveBox_ = xQueueCreate(1U, sizeof(TripRecord));
    ESP_ERROR_CHECK(sampleBox_ && frameBox_ && saveBox_ ? ESP_OK : ESP_ERR_NO_MEM);

    digital_.begin();
    fuelAdc_.begin();

    const auto spawn = [this](TaskFunction_t entry, const char* name, uint32_t stack,
                              UBaseType_t priority, BaseType_t core) {
        ESP_ERROR_CHECK(xTaskCreatePinnedToCore(entry, name, stack, this, priority, nullptr,
                                                core) == pdPASS
                            ? ESP_OK
                            : ESP_ERR_NO_MEM);
    };
    // Acquisition and calculation stay on core 1; drawing and flash stay on core 0.
    spawn(&taskEntry<&App::runInput>, "input", 4096U, 10U, 1);
    spawn(&taskEntry<&App::runApplication>, "app", 6144U, 6U, 1);
    spawn(&taskEntry<&App::runUi>, "ui", 6144U, 4U, 0);
    spawn(&taskEntry<&App::runStorage>, "storage", 4096U, 2U, 0);
}

void App::runInput() {
    // Shortest plausible period and silence limit, per channel.
    PulseTracker trackers[] = {
        PulseTracker(1000U, 2000000U),  // SPD
        PulseTracker(1000U, 500000U),   // RPM
        PulseTracker(4000U, 500000U),   // INJ
    };
    pulses_.begin();

    AcquisitionSample sample{};
    uint32_t lastSampleMs = nowMs();
    for (;;) {
        EdgeEvent event;
        while (pulses_.pop(event)) {
            const bool inverted = event.channel == kInjectorIndex && bench::kInjectorActiveLow;
            trackers[event.channel].onEdge(event.level != inverted, event.timestampUs);
        }
        trackers[kInjectorIndex].onLevel(pulses_.level(PulseChannel::kInjector) !=
                                         bench::kInjectorActiveLow);
        fuelAdc_.testWire(nowMs());
        if (nowMs() - lastSampleMs >= kSamplePeriodMs) {
            lastSampleMs += kSamplePeriodMs;
            sample.timestampUs = static_cast<uint64_t>(esp_timer_get_time());
            sample.speed = trackers[0].read(sample.timestampUs);
            sample.rpm = trackers[1].read(sample.timestampUs);
            sample.injector = trackers[2].read(sample.timestampUs);
            sample.fuelVoltsValid = fuelAdc_.readVolts(sample.fuelVolts);
            sample.fuelWireOpen = fuelAdc_.wireOpen();
            sample.illuminationOn = digital_.illuminationOn();
            sample.droppedEdges = pulses_.droppedEdges();
            xQueueOverwrite(sampleBox_, &sample);
        }
        vTaskDelay(kPollTicks);
    }
}

void App::runApplication() {
    ButtonGesture buttons;
    AcquisitionSample sample{};
    DashboardState state{};
    double savedKm = computer_.record().distanceKm;
    uint32_t lastSaveMs = nowMs();
    uint32_t lastLogMs = lastSaveMs;

    for (;;) {
        const uint32_t now = nowMs();
        if (xQueueReceive(sampleBox_, &sample, 0U) == pdTRUE) {
            state = computer_.process(sample);
            ui_.setFaults(state.system.faults);
        }
        ui_.tick(now);
        const UiAction action =
            ui_.onEvent(buttons.update(digital_.leftPressed(), digital_.rightPressed(), now), now);

        const TripRecord record = computer_.record();
        bool save = now - lastSaveMs >= kCheckpointMs &&
                    record.distanceKm - savedKm >= kCheckpointMinKm;
        if (action == UiAction::kResetTrip) {
            computer_.resetTrip();
            ESP_LOGI(LogTag::kTrip, "trip reset");
            save = true;
        }
        if (save) {
            const TripRecord toSave = computer_.record();
            xQueueOverwrite(saveBox_, &toSave);
            savedKm = toSave.distanceKm;
            lastSaveMs = now;
        }
        if (now - lastLogMs >= kLogPeriodMs) {
            lastLogMs = now;
            logStatus(sample, state);
        }

        state.system.freeHeapBytes = static_cast<int32_t>(esp_get_free_heap_size());
        const Frame frame{state, ui_.view()};
        xQueueOverwrite(frameBox_, &frame);
        vTaskDelay(kPollTicks);
    }
}

void App::runUi() {
    display_.begin();
    bool on = true;
    int contrast = -1;
    for (;;) {
        Frame frame;
        if (xQueuePeek(frameBox_, &frame, portMAX_DELAY) == pdTRUE) {
            if (frame.view.displayOn != on) {
                on = frame.view.displayOn;
                display_.setOn(on);
            }
            const bool dim = frame.view.brightness == Brightness::kLow ||
                             (frame.view.brightness == Brightness::kAuto &&
                              frame.state.vehicle.illuminationOn);
            const int wanted = dim ? kContrastNight : kContrastDay;
            if (wanted != contrast) {
                contrast = wanted;
                display_.setContrast(static_cast<uint8_t>(contrast));
            }
            if (on) {
                renderScreen(display_.buffer(), frame.state, frame.view, calibration_);
                display_.flush();
            }
        }
        vTaskDelay(pdMS_TO_TICKS(kFramePeriodMs));
    }
}

void App::runStorage() {
    for (;;) {
        TripRecord record{};
        if (xQueueReceive(saveBox_, &record, portMAX_DELAY) == pdTRUE && store_.save(record)) {
            ESP_LOGI(LogTag::kNvs, "trip saved: %.2f km", record.distanceKm);
        }
    }
}

void App::logStatus(const AcquisitionSample& sample, const DashboardState& state) {
    const VehicleState& vehicle = state.vehicle;
    ESP_LOGI(LogTag::kSpeed, "%6.2f Hz %6.1f km/h %s", static_cast<double>(sample.speed.frequencyHz),
             static_cast<double>(vehicle.speedKph), statusName(vehicle.speedStatus));
    ESP_LOGI(LogTag::kRpm, "%6.2f Hz %6lu rpm %s", static_cast<double>(sample.rpm.frequencyHz),
             static_cast<unsigned long>(vehicle.rpm), statusName(vehicle.rpmStatus));
    ESP_LOGI(LogTag::kInjector, "%6.2f Hz %6.3f ms %s",
             static_cast<double>(sample.injector.frequencyHz),
             static_cast<double>(vehicle.injectorPulseMs), statusName(vehicle.injectorStatus));
    ESP_LOGI(LogTag::kFuel, "%6.3f V %6.1f L %s | ILL %s | dropped %lu",
             static_cast<double>(sample.fuelVolts), static_cast<double>(vehicle.fuelLiters),
             statusName(vehicle.fuelStatus), vehicle.illuminationOn ? "on" : "off",
             static_cast<unsigned long>(sample.droppedEdges));

    // -1 stands for the "--" on the display.
    const TripState& trip = state.trip;
    const auto shown = [](bool valid, float value) {
        return valid ? static_cast<double>(value) : -1.0;
    };
    ESP_LOGI(LogTag::kTrip, "%.2f km %lu s %.4f L", static_cast<double>(trip.distanceKm),
             static_cast<unsigned long>(trip.elapsedSeconds),
             static_cast<double>(trip.fuelUsedLiters));
    ESP_LOGI(LogTag::kConsumption, "instant %.1f average %.1f km/L",
             shown(trip.instantConsumptionValid, trip.instantConsumptionKmL),
             shown(trip.averageConsumptionValid, trip.averageConsumptionKmL));
    ESP_LOGI(LogTag::kRange, "%.0f km", shown(trip.estimatedRangeValid, trip.estimatedRangeKm));
    const SignalFaults& faults = state.system.faults;
    if (faults.any()) {
        ESP_LOGW(LogTag::kSystem, "loose wire?%s%s%s%s", faults.speed ? " SPD" : "",
                 faults.rpm ? " RPM" : "", faults.injector ? " INJ" : "",
                 faults.fuel ? " FUEL" : "");
    }
}

}  // namespace corolla
