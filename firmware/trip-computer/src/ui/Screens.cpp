#include "ui/Screens.h"

#include <cstdio>
#include <cstring>

#include "config/BuildInfo.h"
#include "ui/Icons.h"
#include "ui/SplashBitmaps.h"
extern "C" {
#include "clib/u8g2.h"
}

namespace corolla {
namespace {

constexpr int kWidth = 128;
constexpr int kHeight = 64;
constexpr int kRow1 = 29;
constexpr int kRow2 = 44;

const uint8_t* const kText = u8g2_font_helvR08_tf;
const uint8_t* const kTitle = u8g2_font_helvB08_tf;
const uint8_t* const kValue = u8g2_font_helvB10_tf;
const uint8_t* const kBig = u8g2_font_helvB14_tf;
const uint8_t* const kSmall = u8g2_font_5x7_tf;
const uint8_t* const kTiny = u8g2_font_4x6_tf;

using Text = char[24];

class Canvas {
public:
    explicit Canvas(u8g2_t* u8g2) : u8g2_(u8g2) {
        u8g2_ClearBuffer(u8g2_);
        u8g2_SetDrawColor(u8g2_, 1);
        u8g2_SetFontMode(u8g2_, 1);
    }

    int width(const uint8_t* font, const char* text) {
        u8g2_SetFont(u8g2_, font);
        return static_cast<int>(u8g2_GetUTF8Width(u8g2_, text));
    }
    int left(const uint8_t* font, int x, int baseline, const char* text) {
        const int w = width(font, text);
        if (x < 0 || x + w > kWidth || baseline < 0 || baseline > kHeight) {
            fits_ = false;
        }
        u8g2_DrawUTF8(u8g2_, static_cast<u8g2_uint_t>(x < 0 ? 0 : x),
                      static_cast<u8g2_uint_t>(baseline), text);
        return x + w;
    }
    void right(const uint8_t* font, int x, int baseline, const char* text) {
        left(font, x - width(font, text), baseline, text);
    }
    void center(const uint8_t* font, int x, int baseline, const char* text) {
        left(font, x - width(font, text) / 2, baseline, text);
    }
    void icon(const icons::Icon& icon, int x, int y) {
        for (int row = 0; row < icon.height; ++row) {
            for (int column = 0; icon.rows[row][column] != '\0'; ++column) {
                if (icon.rows[row][column] == '#') {
                    u8g2_DrawPixel(u8g2_, static_cast<u8g2_uint_t>(x + column),
                                   static_cast<u8g2_uint_t>(y + row));
                }
            }
        }
    }
    void hline(int x, int y, int w) { box(x, y, w, 1); }
    void vline(int x, int y, int h) { box(x, y, 1, h); }
    void box(int x, int y, int w, int h) {
        if (w > 0 && h > 0) {
            u8g2_DrawBox(u8g2_, static_cast<u8g2_uint_t>(x), static_cast<u8g2_uint_t>(y),
                         static_cast<u8g2_uint_t>(w), static_cast<u8g2_uint_t>(h));
        }
    }
    void frame(int x, int y, int w, int h) {
        u8g2_DrawFrame(u8g2_, static_cast<u8g2_uint_t>(x), static_cast<u8g2_uint_t>(y),
                       static_cast<u8g2_uint_t>(w), static_cast<u8g2_uint_t>(h));
    }
    void bitmap(int width, int height, int y, const uint8_t* data) {
        u8g2_DrawXBM(u8g2_, static_cast<u8g2_uint_t>((kWidth - width) / 2),
                     static_cast<u8g2_uint_t>(y),
                     static_cast<u8g2_uint_t>(width), static_cast<u8g2_uint_t>(height), data);
    }
    void color(uint8_t value) { u8g2_SetDrawColor(u8g2_, value); }
    bool fits() const { return fits_; }

private:
    u8g2_t* u8g2_;
    bool fits_ = true;
};

// Formats a value, or "--" when it is not valid. One decimal below `wholeFrom`.
void format(Text& out, bool valid, float value, float wholeFrom = 1000.0F) {
    if (!valid) {
        std::snprintf(out, sizeof(out), "--");
    } else if (value >= wholeFrom) {
        std::snprintf(out, sizeof(out), "%.0f", static_cast<double>(value > 9999.0F ? 9999.0F : value));
    } else {
        std::snprintf(out, sizeof(out), "%.1f", static_cast<double>(value));
    }
}

void formatDuration(Text& out, uint32_t seconds) {
    uint32_t minutes = seconds / 60U;
    if (minutes > 99U * 60U + 59U) {
        minutes = 99U * 60U + 59U;
    }
    std::snprintf(out, sizeof(out), "%02u:%02u", static_cast<unsigned>(minutes / 60U),
                  static_cast<unsigned>(minutes % 60U));
}

bool known(SignalStatus status) {
    return status == SignalStatus::kValid || status == SignalStatus::kNoPulses;
}

void header(Canvas& canvas, const icons::Icon& icon, const char* title) {
    canvas.icon(icon, 4, 2);
    canvas.left(kTitle, 20, 11, title);
    canvas.hline(0, 15, kWidth);
}

void row(Canvas& canvas, int baseline, const char* label, const char* value, const char* unit) {
    canvas.left(kText, 2, baseline, label);
    int x = kWidth - 2;
    if (unit[0] != '\0') {
        canvas.right(kSmall, x, baseline, unit);
        x -= canvas.width(kSmall, unit) + 3;
    }
    canvas.right(kValue, x, baseline, value);
}

void pageDots(Canvas& canvas, Screen screen) {
    const int current = static_cast<int>(screen);
    int x = (kWidth - (kCarouselCount - 1) * 8) / 2;
    for (int i = 0; i < kCarouselCount; ++i, x += 8) {
        if (i == current) {
            canvas.box(x - 1, 56, 4, 4);
        } else {
            canvas.box(x, 57, 2, 2);
        }
    }
}

void drawBoot(Canvas& canvas, const UiView& view) {
    if (view.boot == BootStage::kDots) {
        const int filled = 1 + static_cast<int>(view.bootMs * 8U / UiController::kDotsEndMs);
        for (int i = 0; i < 8; ++i) {
            const int x = 29 + i * 10;
            if (i < filled) {
                canvas.box(x - 2, 30, 5, 5);
            } else {
                canvas.box(x, 32, 2, 2);
            }
        }
    } else if (view.boot == BootStage::kLogo) {
        canvas.bitmap(splash::kToyotaMarkWidth, splash::kToyotaMarkHeight,
                      (kHeight - splash::kToyotaMarkHeight) / 2, splash::kToyotaMark);
    } else {
        canvas.bitmap(splash::kCorollaMarkWidth, splash::kCorollaMarkHeight, 14,
                      splash::kCorollaMark);
    }
}

void drawMain(Canvas& canvas, const DashboardState& state) {
    Text text;
    // Stays after the alert is closed, until the signal returns.
    canvas.left(kSmall, 0, 9, state.system.faults.any() ? "! FALHA" : "BANCADA");
    canvas.icon(icons::kCar, 48, 2);
    format(text, known(state.vehicle.speedStatus), state.vehicle.speedKph, 0.0F);
    canvas.right(kSmall, kWidth, 9, "km/h");
    canvas.right(kTitle, kWidth - 23, 10, text);
    canvas.hline(0, 13, kWidth);

    canvas.icon(icons::kPump, 0, 22);
    format(text, state.trip.estimatedRangeValid, state.trip.estimatedRangeKm, 0.0F);
    canvas.right(kBig, 51, 34, text);
    canvas.right(kSmall, 63, 34, "km");
    canvas.vline(66, 19, 18);
    format(text, state.trip.averageConsumptionValid, state.trip.averageConsumptionKmL);
    canvas.right(kBig, 105, 34, text);
    canvas.right(kSmall, kWidth, 34, "km/L");

    canvas.hline(0, 43, kWidth);
    canvas.icon(icons::kRoad, 0, 50);
    format(text, true, state.trip.distanceKm);
    const int x = canvas.left(kValue, 16, 59, text);
    canvas.left(kSmall, x + 3, 59, "km");
    formatDuration(text, state.trip.elapsedSeconds);
    canvas.right(kValue, kWidth, 59, text);
}

void drawConsumption(Canvas& canvas, const TripState& trip) {
    Text text;
    header(canvas, icons::kBars, "Consumo");
    format(text, trip.instantConsumptionValid, trip.instantConsumptionKmL);
    row(canvas, kRow1, "Instantâneo", text, "km/L");
    format(text, trip.averageConsumptionValid, trip.averageConsumptionKmL);
    row(canvas, kRow2, "Médio", text, "km/L");
}

void drawTrip(Canvas& canvas, const TripState& trip) {
    Text text;
    header(canvas, icons::kRoad, "Viagem");
    format(text, true, trip.averageSpeedKph, 0.0F);
    canvas.right(kSmall, kWidth - 2, 10, "km/h");
    canvas.right(kText, kWidth - 25, 11, text);
    format(text, true, trip.distanceKm);
    row(canvas, kRow1, "Distância", text, "km");
    formatDuration(text, trip.elapsedSeconds);
    row(canvas, kRow2, "Tempo", text, "h");
}

void drawFuel(Canvas& canvas, const DashboardState& state) {
    Text text;
    const bool valid = state.vehicle.fuelStatus == SignalStatus::kValid;
    header(canvas, icons::kPump, "Abastecimento");
    format(text, valid, state.vehicle.fuelLiters);
    row(canvas, kRow1, "No tanque", text, "L");
    format(text, state.trip.estimatedRangeValid, state.trip.estimatedRangeKm, 0.0F);
    row(canvas, kRow2, "Autonomia", text, "km");
}

void sensorRow(Canvas& canvas, int baseline, const char* label, const char* value,
               const char* unit, float ratio) {
    canvas.left(kText, 2, baseline, label);
    canvas.right(kSmall, kWidth - 2, baseline, unit);
    canvas.right(kTitle, kWidth - 5 - canvas.width(kSmall, unit), baseline, value);
    const float clamped = ratio < 0.0F ? 0.0F : (ratio > 1.0F ? 1.0F : ratio);
    canvas.hline(40, baseline - 1, 38);
    canvas.box(40, baseline - 5, static_cast<int>(clamped * 38.0F + 0.5F), 4);
}

void drawSensors(Canvas& canvas, const VehicleState& vehicle) {
    Text text;
    header(canvas, icons::kGauge, "Sensores");
    format(text, vehicle.rpmStatus == SignalStatus::kValid, static_cast<float>(vehicle.rpm), 0.0F);
    sensorRow(canvas, 27, "Motor", text, "rpm", static_cast<float>(vehicle.rpm) / 7000.0F);
    format(text, known(vehicle.injectorStatus), vehicle.injectorPulseMs);
    sensorRow(canvas, 39, "Injetor", text, "ms", vehicle.injectorPulseMs / 15.0F);
    format(text, vehicle.fuelStatus == SignalStatus::kValid, vehicle.fuelPercent, 0.0F);
    sensorRow(canvas, 51, "Tanque", text, "%", vehicle.fuelPercent / 100.0F);
}

const char* describe(SignalStatus status) {
    switch (status) {
        case SignalStatus::kNoSignal:
            return "sem sinal";
        case SignalStatus::kOutOfRange:
            return "fora da faixa";
        case SignalStatus::kNoPulses:
        case SignalStatus::kValid:
            break;
    }
    return "ok";
}

void drawDiagnostics(Canvas& canvas, const VehicleState& vehicle) {
    header(canvas, icons::kEngine, "Diagnóstico");
    struct Entry {
        const char* name;
        SignalStatus status;
    };
    const Entry entries[] = {{"Velocidade", vehicle.speedStatus},
                             {"Rotação", vehicle.rpmStatus},
                             {"Injetor", vehicle.injectorStatus},
                             {"Boia", vehicle.fuelStatus}};
    int baseline = 25;
    for (const Entry& entry : entries) {
        // Without pulses the car is stopped or in fuel cut; a loose wire is "no signal".
        if (!known(entry.status)) {
            canvas.left(kText, 2, baseline, entry.name);
            canvas.right(kText, kWidth - 2, baseline, describe(entry.status));
            baseline += 10;
        }
    }
    if (baseline == 25) {
        // Only what this unit can verify: its own inputs, not the engine ECU.
        canvas.icon(icons::kCheck, 56, 19);
        canvas.center(kText, 64, 49, "Entradas ok");
    }
}

void drawMenu(Canvas& canvas, const UiView& view) {
    header(canvas, icons::kGrid, "Menu");
    const icons::Icon* const entryIcons[] = {&icons::kGauge, &icons::kRoad, &icons::kWrench,
                                             &icons::kGear};
    static constexpr const char* kNames[] = {"Painel", "Viagem", "Manut.", "Ajustes"};
    for (int i = 0; i < UiController::kMenuCount; ++i) {
        const int x = i * 32;
        const bool selected = i == view.menuIndex;
        if (selected) {
            canvas.box(x, 20, 32, 34);
            canvas.color(0);
        }
        canvas.icon(*entryIcons[i], x + 10, 26);
        canvas.center(kTiny, x + 16, 49, kNames[i]);
        canvas.color(1);
        if (i > 0 && !selected && i - 1 != view.menuIndex) {
            canvas.vline(x, 24, 26);
        }
    }
}

void drawSettings(Canvas& canvas, const UiView& view) {
    header(canvas, icons::kGear, "Ajustes");
    static constexpr const char* kNames[] = {"Calibração", "Tela", "Sistema"};
    for (int i = 0; i < UiController::kSettingsCount; ++i) {
        const int top = 18 + i * 14;
        if (i == view.settingsIndex) {
            canvas.box(0, top, 118, 13);
            canvas.color(0);
            canvas.left(kText, 3, top + 10, ">");
        }
        canvas.left(kText, 13, top + 10, kNames[i]);
        canvas.color(1);
    }
    canvas.vline(124, 18, 41);
    canvas.box(123, 18 + view.settingsIndex * 14, 3, 13);
}

void drawMaintenance(Canvas& canvas) {
    header(canvas, icons::kWrench, "Manutenção");
    row(canvas, kRow1, "Próxima troca", "--", "km");
    canvas.left(kText, 2, kRow2, "Intervalo não definido");
}

void drawCalibration(Canvas& canvas, const domain::CalibrationConfig& calibration) {
    Text text;
    header(canvas, icons::kGear, "Calibração");
    canvas.left(kText, 2, 27, "Perfil de bancada");
    std::snprintf(text, sizeof(text), "%u p/km", static_cast<unsigned>(calibration.speed.pulsesPerKm));
    canvas.left(kText, 2, 39, text);
    std::snprintf(text, sizeof(text), "%u p/volta",
                  static_cast<unsigned>(calibration.rpm.pulsesPerRevolution));
    canvas.right(kText, kWidth - 2, 39, text);
    canvas.left(kText, 2, 51, "Não usar no carro");
}

void drawDisplaySettings(Canvas& canvas, const UiView& view) {
    static constexpr const char* kNames[] = {"Automático", "Alto", "Baixo"};
    header(canvas, icons::kGear, "Tela");
    canvas.left(kText, 2, kRow1, "Brilho");
    canvas.right(kTitle, kWidth - 2, kRow1, kNames[static_cast<uint8_t>(view.brightness)]);
    canvas.left(kText, 2, 51, "Botões trocam o brilho");
}

void drawSystem(Canvas& canvas, const SystemState& system) {
    Text text;
    header(canvas, icons::kGear, "Sistema");
    std::snprintf(text, sizeof(text), "v%u.%u.%u", BuildInfo::kMajor, BuildInfo::kMinor,
                  BuildInfo::kPatch);
    row(canvas, 27, "Versão", text, "");
    formatDuration(text, system.uptimeSeconds);
    row(canvas, 40, "Ligado há", text, "h");
    std::snprintf(text, sizeof(text), "%ld", static_cast<long>(system.freeHeapBytes / 1024));
    row(canvas, 53, "Memória livre", text, "kB");
}

void drawAlert(Canvas& canvas, const SignalFaults& faults) {
    canvas.box(0, 0, kWidth, 15);
    canvas.color(0);
    canvas.center(kTitle, 64, 12, "! FALHA DE SINAL !");
    canvas.color(1);
    struct Entry {
        const char* name;
        bool lost;
    };
    const Entry entries[] = {{"Velocidade", faults.speed},
                             {"Rotação", faults.rpm},
                             {"Injetor", faults.injector},
                             {"Boia", faults.fuel}};
    int count = 0;
    for (const Entry& entry : entries) {
        count += entry.lost ? 1 : 0;
    }
    int shown = 0;
    for (const Entry& entry : entries) {
        if (!entry.lost) {
            continue;
        }
        if (count == 1) {
            canvas.center(kBig, 64, 39, entry.name);
        } else {
            canvas.left(kTitle, shown % 2 == 0 ? 2 : 68, 29 + shown / 2 * 14, entry.name);
        }
        ++shown;
    }
    canvas.center(kText, 64, 60, "Fio solto? Verifique");
}

void drawTripSummary(Canvas& canvas, const TripState& trip) {
    Text text;
    header(canvas, icons::kRoad, "Última viagem");
    format(text, true, trip.distanceKm);
    canvas.left(kSmall, canvas.left(kValue, 2, 30, text) + 3, 30, "km");
    formatDuration(text, trip.elapsedSeconds);
    canvas.right(kSmall, kWidth - 2, 30, "h");
    canvas.right(kValue, kWidth - 10, 30, text);
    format(text, trip.averageConsumptionValid, trip.averageConsumptionKmL);
    canvas.left(kSmall, canvas.left(kValue, 2, 45, text) + 3, 45, "km/L");
    format(text, true, trip.averageSpeedKph, 0.0F);
    canvas.right(kSmall, kWidth - 2, 45, "km/h");
    canvas.right(kValue, kWidth - 25, 45, text);
    canvas.hline(0, 49, kWidth);
    canvas.left(kText, 2, 61, "< Continuar");
    canvas.right(kText, kWidth - 2, 61, "Zerar >");
}

void drawConfirm(Canvas& canvas) {
    canvas.frame(4, 8, 120, 48);
    canvas.center(kTitle, 64, 24, "Zerar a viagem?");
    canvas.left(kText, 12, 46, "< Não");
    canvas.right(kText, 116, 46, "Sim >");
}

}  // namespace

bool renderScreen(u8g2_struct* u8g2, const DashboardState& state, const UiView& view,
                  const domain::CalibrationConfig& calibration) {
    Canvas canvas(u8g2);
    if (view.boot != BootStage::kDone) {
        drawBoot(canvas, view);
        if (view.boot == BootStage::kModel) {
            Text version;
            std::snprintf(version, sizeof(version), "v%u.%u.%u", BuildInfo::kMajor,
                          BuildInfo::kMinor, BuildInfo::kPatch);
            canvas.center(kText, 64, 44, "Computador de Bordo");
            canvas.center(kSmall, 64, 58, version);
        }
        return canvas.fits();
    }
    if (view.alert) {
        drawAlert(canvas, state.system.faults);
        return canvas.fits();
    }
    if (view.tripSummary) {
        drawTripSummary(canvas, state.trip);
        return canvas.fits();
    }
    if (view.confirmReset) {
        drawConfirm(canvas);
        return canvas.fits();
    }
    switch (view.screen) {
        case Screen::kMain:
            drawMain(canvas, state);
            break;
        case Screen::kConsumption:
            drawConsumption(canvas, state.trip);
            break;
        case Screen::kTrip:
            drawTrip(canvas, state.trip);
            break;
        case Screen::kFuel:
            drawFuel(canvas, state);
            break;
        case Screen::kSensors:
            drawSensors(canvas, state.vehicle);
            break;
        case Screen::kDiagnostics:
            drawDiagnostics(canvas, state.vehicle);
            break;
        case Screen::kMenu:
            drawMenu(canvas, view);
            break;
        case Screen::kSettings:
            drawSettings(canvas, view);
            break;
        case Screen::kMaintenance:
            drawMaintenance(canvas);
            break;
        case Screen::kCalibrationInfo:
            drawCalibration(canvas, calibration);
            break;
        case Screen::kDisplaySettings:
            drawDisplaySettings(canvas, view);
            break;
        case Screen::kSystemInfo:
            drawSystem(canvas, state.system);
            break;
    }
    if (static_cast<uint8_t>(view.screen) >= 1U &&
        static_cast<uint8_t>(view.screen) < kCarouselCount) {
        pageDots(canvas, view.screen);
        if (state.system.faults.any()) {
            canvas.left(kTiny, 2, 62, "! falha");
        }
    }
    return canvas.fits();
}

}  // namespace corolla
