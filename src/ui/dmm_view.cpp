#include "ui/dmm_view.hpp"
#include "app.hpp"
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <sstream>
#include <iomanip>
#include <cmath>

namespace digilentui::ui {

static std::string fmtVal(double v, const std::string& unit) {
    std::ostringstream ss;
    if (std::abs(v) < 0.001)
        ss << std::fixed << std::setprecision(1) << v * 1e6 << " u" << unit;
    else if (std::abs(v) < 1.0)
        ss << std::fixed << std::setprecision(2) << v * 1e3 << " m" << unit;
    else
        ss << std::fixed << std::setprecision(4) << v << " " << unit;
    return ss.str();
}

static std::string fmtHz(double f) {
    std::ostringstream ss;
    if (f >= 1e6) ss << std::fixed << std::setprecision(2) << f / 1e6 << " MHz";
    else if (f >= 1e3) ss << std::fixed << std::setprecision(2) << f / 1e3 << " kHz";
    else if (f > 0) ss << std::fixed << std::setprecision(1) << f << " Hz";
    else ss << "---";
    return ss.str();
}

ftxui::Component createDmmView(App& app) {
    using namespace ftxui;

    struct State {
        DmmReadings readings;
        bool running = false;
    };
    auto state = std::make_shared<State>();

    auto runBtn = Button(" Run ", [&app, state] {
        state->running = !state->running;
        if (app.dmm()) {
            if (state->running) {
                app.dmm()->setOnDataReady([&app] {
                    app.screen().Post(Event::Custom);
                });
                app.dmm()->startContinuous();
            } else {
                app.dmm()->stopContinuous();
            }
        }
    });

    auto controls = Container::Vertical({runBtn});

    return Renderer(controls, [=, &app] {
        if (state->running && app.dmm()) {
            state->readings = app.dmm()->getReadings();
        }
        auto& r = state->readings;

        auto row = [](const std::string& label, const std::string& value, Color col) {
            return hbox({
                text("  " + label) | size(WIDTH, EQUAL, 16),
                text(value) | bold | color(col),
            });
        };

        auto readingsBox = vbox({
            text(""),
            text("    " + fmtVal(r.dcVoltage, "V")) | bold | color(Color::Green) | size(HEIGHT, EQUAL, 2),
            text(""),
            separator(),
            row("AC (RMS):",  fmtVal(r.acVoltage, "V"), Color::Yellow),
            row("Vpp:",       fmtVal(r.vpp, "V"),       Color::Yellow),
            row("Vmax:",      fmtVal(r.vmax, "V"),      Color::White),
            row("Vmin:",      fmtVal(r.vmin, "V"),      Color::White),
            separator(),
            row("Frequency:", fmtHz(r.frequency),        Color::Cyan),
        }) | border | flex;

        return vbox({
            text(" Digital Multimeter") | bold,
            separator(),
            readingsBox | flex,
            separator(),
            hbox({text(" "), runBtn->Render()}) | center,
            text(state->running ? " RUNNING" : " STOPPED") |
                color(state->running ? Color::Green : Color::Red),
        });
    });
}

} // namespace digilentui::ui
