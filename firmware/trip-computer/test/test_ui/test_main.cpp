#include <unity.h>

#include <cstdio>
#include <cstdlib>
#include <string>

#include "config/BenchCalibration.h"
#include "ui/Screens.h"
extern "C" {
#include "clib/u8g2.h"
}

using namespace corolla;

static u8g2_t display;

static uint8_t noHardware(u8x8_t*, uint8_t, uint8_t, void*) { return 1U; }

void setUp() {
    u8g2_Setup_ssd1309_128x64_noname0_f(&display, U8G2_R0, noHardware, noHardware);
}
void tearDown() {}

static DashboardState sampleState() {
    DashboardState state{};
    VehicleState& vehicle = state.vehicle;
    vehicle.speedStatus = vehicle.rpmStatus = vehicle.injectorStatus = vehicle.fuelStatus =
        SignalStatus::kValid;
    vehicle.speedKph = 100.0F;
    vehicle.rpm = 2800U;
    vehicle.injectorPulseMs = 3.4F;
    vehicle.fuelLiters = 38.0F;
    vehicle.fuelPercent = 76.0F;
    TripState& trip = state.trip;
    trip.instantConsumptionKmL = 12.4F;
    trip.averageConsumptionKmL = 10.8F;
    trip.estimatedRangeKm = 412.0F;
    trip.instantConsumptionValid = trip.averageConsumptionValid = trip.estimatedRangeValid = true;
    trip.distanceKm = 128.4F;
    trip.elapsedSeconds = 5400U;
    trip.averageSpeedKph = 85.0F;
    state.system.uptimeSeconds = 780U;
    state.system.freeHeapBytes = 312 * 1024;
    return state;
}

static DashboardState extremeState() {
    DashboardState state = sampleState();
    state.vehicle.speedKph = 220.0F;
    state.vehicle.rpm = 99999U;
    state.vehicle.injectorPulseMs = 499.9F;
    state.trip.instantConsumptionKmL = state.trip.averageConsumptionKmL = 99.9F;
    state.trip.estimatedRangeKm = 1.0e9F;
    state.trip.distanceKm = 1.0e9F;
    state.trip.elapsedSeconds = 0xFFFFFFFFU;
    state.trip.averageSpeedKph = 220.0F;
    return state;
}

// With SCREEN_PREVIEW_DIR set, also dumps every frame as PBM (scripts/preview_screens.py).
static void draw(const char* name, const DashboardState& state, const UiView& view) {
    TEST_ASSERT_TRUE_MESSAGE(renderScreen(&display, state, view, makeBenchCalibration()), name);
    const uint8_t* const buffer = u8g2_GetBufferPtr(&display);
    const char* const directory = std::getenv("SCREEN_PREVIEW_DIR");
    std::FILE* const file =
        directory == nullptr
            ? nullptr
            : std::fopen((std::string(directory) + "/" + name + ".pbm").c_str(), "wb");
    if (file != nullptr) {
        std::fprintf(file, "P1\n128 64\n");
    }
    int lit = 0;
    for (int y = 0; y < 64; ++y) {
        for (int x = 0; x < 128; ++x) {
            const int pixel = (buffer[(y / 8) * 128 + x] >> (y % 8)) & 1;
            lit += pixel;
            if (file != nullptr) {
                std::fprintf(file, "%d ", pixel);
            }
        }
    }
    if (file != nullptr) {
        std::fclose(file);
    }
    TEST_ASSERT_TRUE_MESSAGE(lit > 20, name);
}

static UiView at(Screen screen) {
    UiView view{};
    view.boot = BootStage::kDone;
    view.screen = screen;
    return view;
}

static constexpr const char* kNames[] = {
    "04_painel", "05_consumo", "06_viagem",     "07_abastecimento", "08_sensores", "09_diagnostico",
    "10_menu",   "11_ajustes", "12_manutencao", "13_calibracao",    "14_tela",     "15_sistema"};

void test_all_screens_fit() {
    UiView boot{};
    boot.bootMs = 300U;
    draw("01_inicio", sampleState(), boot);
    boot.boot = BootStage::kLogo;
    draw("02_marca", sampleState(), boot);
    boot.boot = BootStage::kModel;
    draw("03_modelo", sampleState(), boot);
    for (int i = 0; i < 12; ++i) {
        draw(kNames[i], sampleState(), at(static_cast<Screen>(i)));
    }
    UiView confirm = at(Screen::kTrip);
    confirm.confirmReset = true;
    draw("16_zerar", sampleState(), confirm);

    UiView alert = at(Screen::kMain);
    alert.alert = true;
    DashboardState faulty = sampleState();
    faulty.system.faults.injector = true;
    draw("17_alerta", faulty, alert);
    faulty.system.faults = {true, true, true, true};
    draw("18_alertas", faulty, alert);

    UiView summary = at(Screen::kMain);
    summary.tripSummary = true;
    draw("19_resumo", sampleState(), summary);
    draw("19_resumo_max", extremeState(), summary);
    for (int i = 0; i < 12; ++i) {
        draw((std::string(kNames[i]) + "_falha").c_str(), faulty, at(static_cast<Screen>(i)));
    }
}

void test_no_data_and_extremes_fit() {
    DashboardState outOfRange{};
    outOfRange.vehicle.fuelStatus = SignalStatus::kOutOfRange;
    outOfRange.vehicle.speedStatus = SignalStatus::kNoPulses;
    for (int i = 0; i < 12; ++i) {
        const std::string name(kNames[i]);
        draw((name + "_vazio").c_str(), outOfRange, at(static_cast<Screen>(i)));
        draw((name + "_max").c_str(), extremeState(), at(static_cast<Screen>(i)));
    }
}

static UiController booted() {
    UiController ui;
    ui.tick(UiController::kBootEndMs);
    return ui;
}

void test_splash_does_not_block_and_ends() {
    UiController ui;
    ui.tick(0U);
    TEST_ASSERT_TRUE(ui.view().boot == BootStage::kDots);
    ui.tick(UiController::kDotsEndMs);
    TEST_ASSERT_TRUE(ui.view().boot == BootStage::kLogo);
    ui.tick(UiController::kLogoEndMs);
    TEST_ASSERT_TRUE(ui.view().boot == BootStage::kModel);
    ui.tick(UiController::kBootEndMs);
    TEST_ASSERT_TRUE(ui.view().boot == BootStage::kDone);
    TEST_ASSERT_TRUE(ui.view().screen == Screen::kMain);
}

void test_carousel_wraps_both_ways() {
    UiController ui = booted();
    ui.onEvent(UiEvent::kLeftShort, 3000U);
    TEST_ASSERT_TRUE(ui.view().screen == Screen::kDiagnostics);
    ui.onEvent(UiEvent::kRightShort, 3000U);
    TEST_ASSERT_TRUE(ui.view().screen == Screen::kMain);
}

void test_reset_needs_confirmation() {
    UiController ui = booted();
    TEST_ASSERT_TRUE(ui.onEvent(UiEvent::kLeftLong, 3000U) == UiAction::kNone);
    TEST_ASSERT_TRUE(ui.view().confirmReset);
    TEST_ASSERT_TRUE(ui.onEvent(UiEvent::kLeftShort, 3100U) == UiAction::kNone);
    TEST_ASSERT_FALSE(ui.view().confirmReset);

    ui.onEvent(UiEvent::kLeftLong, 4000U);
    TEST_ASSERT_TRUE(ui.onEvent(UiEvent::kRightShort, 4100U) == UiAction::kResetTrip);

    ui.onEvent(UiEvent::kLeftLong, 5000U);
    ui.tick(5000U + UiController::kConfirmTimeoutMs);
    TEST_ASSERT_FALSE(ui.view().confirmReset);
    TEST_ASSERT_TRUE(ui.onEvent(UiEvent::kRightShort, 12000U) == UiAction::kNone);
}

void test_display_off_wakes_without_acting() {
    UiController ui = booted();
    ui.onEvent(UiEvent::kRightLong, 3000U);
    TEST_ASSERT_FALSE(ui.view().displayOn);
    ui.onEvent(UiEvent::kRightShort, 4000U);
    TEST_ASSERT_TRUE(ui.view().displayOn);
    TEST_ASSERT_TRUE(ui.view().screen == Screen::kMain);
}

void test_summary_keeps_the_trip_unless_right_is_pressed() {
    UiController ui;
    ui.offerTripSummary();
    ui.tick(UiController::kBootEndMs);
    TEST_ASSERT_TRUE(ui.view().tripSummary);
    ui.tick(UiController::kBootEndMs + UiController::kSummaryMs - 1U);
    TEST_ASSERT_TRUE(ui.view().tripSummary);
    ui.tick(UiController::kBootEndMs + UiController::kSummaryMs);
    TEST_ASSERT_FALSE(ui.view().tripSummary);
    TEST_ASSERT_TRUE(ui.onEvent(UiEvent::kRightShort, 20000U) == UiAction::kNone);

    UiController left = booted();
    left.offerTripSummary();
    TEST_ASSERT_TRUE(left.onEvent(UiEvent::kLeftShort, 3000U) == UiAction::kNone);
    TEST_ASSERT_FALSE(left.view().tripSummary);
    TEST_ASSERT_TRUE(left.view().screen == Screen::kMain);

    UiController right = booted();
    right.offerTripSummary();
    SignalFaults faults{};
    faults.fuel = true;
    right.setFaults(faults);
    right.tick(60000U);  // The alert comes first and does not consume the summary.
    TEST_ASSERT_TRUE(right.onEvent(UiEvent::kRightShort, 60000U) == UiAction::kNone);
    TEST_ASSERT_TRUE(right.view().tripSummary);
    TEST_ASSERT_TRUE(right.onEvent(UiEvent::kRightShort, 60100U) == UiAction::kResetTrip);
}

void test_diagnostics_is_clean_when_stopped_at_a_light() {
    const auto frame = [](SignalStatus speed) {
        DashboardState state = sampleState();
        state.vehicle.speedStatus = speed;
        renderScreen(&display, state, at(Screen::kDiagnostics), makeBenchCalibration());
        const uint8_t* const buffer = u8g2_GetBufferPtr(&display);
        return std::string(buffer, buffer + 1024);
    };
    TEST_ASSERT_TRUE(frame(SignalStatus::kNoPulses) == frame(SignalStatus::kValid));
    TEST_ASSERT_FALSE(frame(SignalStatus::kNoSignal) == frame(SignalStatus::kValid));
}

void test_new_fault_opens_an_alert_that_any_button_closes() {
    UiController ui = booted();
    SignalFaults faults{};
    ui.onEvent(UiEvent::kRightLong, 3000U);  // Display off.
    faults.injector = true;
    ui.setFaults(faults);
    TEST_ASSERT_TRUE(ui.view().alert && ui.view().displayOn);
    ui.onEvent(UiEvent::kRightShort, 3100U);
    TEST_ASSERT_FALSE(ui.view().alert);
    TEST_ASSERT_TRUE(ui.view().screen == Screen::kMain);
    ui.setFaults(faults);
    TEST_ASSERT_FALSE(ui.view().alert);  // Already acknowledged.
    faults.fuel = true;
    ui.setFaults(faults);
    TEST_ASSERT_TRUE(ui.view().alert);
    ui.setFaults({});
    TEST_ASSERT_FALSE(ui.view().alert);
}

void test_menu_reaches_settings_and_back() {
    UiController ui = booted();
    ui.onEvent(UiEvent::kBoth, 3000U);
    ui.onEvent(UiEvent::kLeftShort, 3000U);  // Wraps to "Ajustes".
    ui.onEvent(UiEvent::kBoth, 3000U);
    TEST_ASSERT_TRUE(ui.view().screen == Screen::kSettings);
    ui.onEvent(UiEvent::kRightShort, 3000U);
    ui.onEvent(UiEvent::kBoth, 3000U);
    TEST_ASSERT_TRUE(ui.view().screen == Screen::kDisplaySettings);
    ui.onEvent(UiEvent::kRightShort, 3000U);
    TEST_ASSERT_TRUE(ui.view().brightness == Brightness::kHigh);
    ui.onEvent(UiEvent::kLeftLong, 3000U);
    ui.onEvent(UiEvent::kLeftLong, 3000U);
    ui.onEvent(UiEvent::kLeftLong, 3000U);
    TEST_ASSERT_TRUE(ui.view().screen == Screen::kMain);
    TEST_ASSERT_FALSE(ui.view().confirmReset);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_all_screens_fit);
    RUN_TEST(test_no_data_and_extremes_fit);
    RUN_TEST(test_splash_does_not_block_and_ends);
    RUN_TEST(test_carousel_wraps_both_ways);
    RUN_TEST(test_reset_needs_confirmation);
    RUN_TEST(test_display_off_wakes_without_acting);
    RUN_TEST(test_summary_keeps_the_trip_unless_right_is_pressed);
    RUN_TEST(test_diagnostics_is_clean_when_stopped_at_a_light);
    RUN_TEST(test_new_fault_opens_an_alert_that_any_button_closes);
    RUN_TEST(test_menu_reaches_settings_and_back);
    return UNITY_END();
}
