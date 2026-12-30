#pragma once

#include "application/TripComputer.h"
#include "domain/CalibrationConfig.h"
#include "drivers/DigitalInputs.h"
#include "drivers/FuelAdc.h"
#include "drivers/OledDisplay.h"
#include "drivers/PulseInputs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "storage/TripStore.h"
#include "ui/UiController.h"

namespace corolla {

// Wires drivers, domain and UI together. Ownership per task:
//   input:       PulseInputs, FuelAdc, trackers  -> sampleBox_
//   application: TripComputer, UiController      -> frameBox_, saveBox_
//   ui:          OledDisplay
//   storage:     TripStore (after begin)
class App {
public:
    explicit App(const domain::CalibrationConfig& calibration);
    void start();

private:
    struct Frame {
        DashboardState state;
        UiView view;
    };

    void runInput();
    void runApplication();
    void runUi();
    void runStorage();
    static void logStatus(const AcquisitionSample& sample, const DashboardState& state);

    template <void (App::*Method)()>
    static void taskEntry(void* self) {
        (static_cast<App*>(self)->*Method)();
    }

    const domain::CalibrationConfig calibration_;
    PulseInputs pulses_;
    DigitalInputs digital_;
    FuelAdc fuelAdc_;
    OledDisplay display_;
    TripStore store_;
    TripComputer computer_;
    UiController ui_;
    // Length-1 mailboxes: readers always get the newest complete snapshot.
    QueueHandle_t sampleBox_ = nullptr;
    QueueHandle_t frameBox_ = nullptr;
    QueueHandle_t saveBox_ = nullptr;
};

}  // namespace corolla
