#include "ui/supplies_view.hpp"
#include "app.hpp"
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <sstream>
#include <iomanip>

namespace digilentui::ui {

ftxui::Component createSuppliesView(App& app) {
    using namespace ftxui;

    struct State {
        bool masterEnable = false;
        float vPosSet = 5.0f;
        float vNegSet = -5.0f;
        double vPosActual = 0.0;
        double vNegActual = 0.0;
        double iPosActual = 0.0;
        double iNegActual = 0.0;
    };
    auto state = std::make_shared<State>();

    auto enableBtn = Button(" Enable ", [&app, state] {
        state->masterEnable = !state->masterEnable;
        if (app.supplies()) {
            app.supplies()->enable(state->masterEnable);
        }
    });

    auto vPosSlider = Slider("V+ Set:", &state->vPosSet, 0.0f, 5.0f, 0.01f);
    auto vNegSlider = Slider("V- Set:", &state->vNegSet, -5.0f, 0.0f, 0.01f);

    auto applyBtn = Button(" Apply ", [&app, state] {
        if (app.supplies()) {
            app.supplies()->setVoltage(0, state->vPosSet);
            app.supplies()->setVoltage(1, state->vNegSet);
        }
    });

    auto refreshBtn = Button(" Refresh ", [&app, state] {
        if (app.supplies()) {
            app.supplies()->refresh();
            auto status = app.supplies()->getStatus();
            if (status.size() >= 2) {
                state->vPosActual = status[0].voltage_actual;
                state->vNegActual = status[1].voltage_actual;
                state->iPosActual = status[0].current_actual;
                state->iNegActual = status[1].current_actual;
            }
        }
    });

    auto controls = Container::Vertical({enableBtn, vPosSlider, vNegSlider, applyBtn, refreshBtn});

    return Renderer(controls, [=, &app] {
        auto fmtV = [](double v) {
            std::ostringstream ss;
            ss << std::fixed << std::setprecision(3) << v << " V";
            return ss.str();
        };
        auto fmtI = [](double i) {
            std::ostringstream ss;
            ss << std::fixed << std::setprecision(1) << i * 1e3 << " mA";
            return ss.str();
        };

        auto chBox = [&](const std::string& name, double vSet, double vActual, double iActual, Color col) {
            return vbox({
                text(" " + name) | bold | color(col),
                separator(),
                hbox({text("  Set:     "), text(fmtV(vSet))}),
                hbox({text("  Actual:  "), text(fmtV(vActual)) | bold}),
                hbox({text("  Current: "), text(fmtI(iActual))}),
            }) | border;
        };

        return vbox({
            text(" Power Supply") | bold,
            separator(),
            hbox({
                chBox("V+ Supply", state->vPosSet, state->vPosActual, state->iPosActual, Color::Red),
                chBox("V- Supply", state->vNegSet, state->vNegActual, state->iNegActual, Color::Blue),
            }),
            separator(),
            text(" Master: " + std::string(state->masterEnable ? "ENABLED" : "DISABLED")) |
                color(state->masterEnable ? Color::Green : Color::Red) | bold,
            separator(),
            hbox({text(" "), enableBtn->Render(), text("  "), applyBtn->Render(), text("  "), refreshBtn->Render()}),
            separator(),
            vPosSlider->Render(),
            vNegSlider->Render(),
        });
    });
}

} // namespace digilentui::ui
