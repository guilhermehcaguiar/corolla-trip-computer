#include <cstdio>

#include "config/BoardPins.h"
#include "config/BuildInfo.h"
#include "config/LogTags.h"
#include "console/CommandParser.h"
#include "console/UsbConsole.h"
#include "driver/gpio.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "scenarios/ScenarioPlayer.h"
#include "signals/PulseGenerator.h"

// Bench simulator. It only generates signals; every calculation belongs to the S3.

using namespace corolla;

namespace {

constexpr unsigned kTickMs = 50U;

void printHelp() {
    std::printf(
        "rpm <0-8000> | speed <0-220 km/h> | inj <0-20 ms> | ill on|off\n"
        "scenario idle|city|highway|acceleration|deceleration|light|heavy|manual\n"
        "cut speed|rpm|inj      simulate a broken wire\n"
        "restore speed|rpm|inj  reconnect it\n"
        "ref                    10 Hz SPD, 20 Hz RPM, 10 Hz / 2 ms INJ\n"
        "status | help\n");
}

float frequencyHz(const sim::PulseTrain& train) {
    return train.periodUs == 0U ? 0.0F : 1000000.0F / static_cast<float>(train.periodUs);
}

}  // namespace

extern "C" void app_main(void) {
    ESP_LOGI(LogTag::kSystem, "%s v%u.%u.%u boot OK", BuildInfo::kFirmwareName, BuildInfo::kMajor,
             BuildInfo::kMinor, BuildInfo::kPatch);

    static sim::PulseGenerator speed(pins::kSpeed);
    static sim::PulseGenerator rpm(pins::kRpm);
    static sim::PulseGenerator injector(pins::kInjector, bench::kInjectorActiveLow);
    static sim::UsbConsole console;
    static sim::ScenarioPlayer player;

    const gpio_num_t illumination = static_cast<gpio_num_t>(pins::kIllumination);
    gpio_set_level(illumination, 0U);
    gpio_config_t config{};
    config.pin_bit_mask = 1ULL << pins::kIllumination;
    config.mode = GPIO_MODE_OUTPUT;
    ESP_ERROR_CHECK(gpio_config(&config));

    speed.begin();
    rpm.begin();
    injector.begin();
    console.begin();
    printHelp();

    // Plausible consumption from power-on; "ref" is only meant for checking signals.
    player.start(sim::SimScenario::kHighway, 0U);
    float speedKph = 0.0F;
    uint32_t lastMs = 0U;

    for (;;) {
        const char* const line = console.poll(kTickMs);
        const uint32_t nowMs = static_cast<uint32_t>(esp_timer_get_time() / 1000);
        const sim::CommandResult result =
            line == nullptr ? sim::CommandResult::kIgnored : sim::runCommand(line, player, nowMs);

        sim::SimState state = player.state(nowMs);
        speedKph = sim::limitBraking(speedKph, state.speedKph, nowMs - lastMs);
        state.speedKph = speedKph;
        lastMs = nowMs;
        const sim::PulseTrain speedTrain =
            player.silenced().speed ? sim::PulseTrain{} : sim::speedTrain(state);
        const sim::PulseTrain rpmTrain =
            player.silenced().rpm ? sim::PulseTrain{} : sim::rpmTrain(state);
        const sim::PulseTrain injectorTrain =
            player.silenced().injector ? sim::PulseTrain{} : sim::injectorTrain(state);
        speed.set(speedTrain);
        rpm.set(rpmTrain);
        injector.set(injectorTrain);
        injector.setUnplugged(player.silenced().injector);
        gpio_set_level(illumination, state.illuminationOn ? 1U : 0U);

        if (result == sim::CommandResult::kHelp) {
            printHelp();
        } else if (result == sim::CommandResult::kError) {
            std::printf("comando invalido; digite help\n");
        } else if (result != sim::CommandResult::kIgnored) {
            std::printf("[%s] SPD %.2f Hz (%.1f km/h) | RPM %.2f Hz (%.0f rpm) | "
                        "INJ %.2f Hz, %.2f ms | ILL %s\n",
                        sim::scenarioName(player.scenario()),
                        static_cast<double>(frequencyHz(speedTrain)),
                        static_cast<double>(state.speedKph),
                        static_cast<double>(frequencyHz(rpmTrain)), static_cast<double>(state.rpm),
                        static_cast<double>(frequencyHz(injectorTrain)),
                        static_cast<double>(injectorTrain.highUs) / 1000.0,
                        state.illuminationOn ? "on" : "off");
        }
    }
}
