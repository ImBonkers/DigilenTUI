#include "ui/supplies_view.hpp"
#include "app.hpp"
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <cmath>
#include <sstream>
#include <iomanip>

namespace digilentui::ui {

namespace {

std::string fmtV(double v) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(3) << v << " V";
    return ss.str();
}

std::string fmtI(double a) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(0) << a * 1e3 << " mA";
    return ss.str();
}

std::string fmtW(double w) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(1) << w << " W";
    return ss.str();
}

std::string fmtC(double c) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(1) << c << " C";
    return ss.str();
}

} // namespace

ftxui::Component createSuppliesView(App& app) {
    using namespace ftxui;

    // The AD3/AD2/ADP families all expose two programmable rails; the layout
    // below is built for that, so cap what we render.
    constexpr int kMaxRails = 2;

    struct State {
        bool  masterEnable = false;
        int   railCount = 0;
        bool  hasPowerLimit = false;

        bool  railEnabled[kMaxRails] = {true, true};
        float vSet[kMaxRails]  = {5.0f, -5.0f};
        float iSet[kMaxRails]  = {1.0f, 1.0f};

        // Slider bounds, taken from the device where possible.
        float vMin[kMaxRails] = {0.5f, -5.0f};
        float vMax[kMaxRails] = {5.0f, -0.5f};
        float iMin[kMaxRails] = {0.0f, 0.0f};
        float iMax[kMaxRails] = {1.0f, 1.0f};

        float pLimit = 15.2f;
        float pMin = 0.0f;
        float pMax = 15.2f;

        std::vector<SupplyChannelStatus> status;
        SystemMonitor monitor;
        bool currentReadback[kMaxRails] = {false, false};
    };
    auto state = std::make_shared<State>();

    // Seed bounds and defaults from the device topology.
    if (auto* ps = app.supplies()) {
        state->railCount     = std::min(ps->channelCount(), kMaxRails);
        state->hasPowerLimit = ps->hasPowerLimit();

        for (int i = 0; i < state->railCount; ++i) {
            const auto& c = ps->caps(i);
            if (c.voltageMax > c.voltageMin) {
                state->vMin[i] = static_cast<float>(c.voltageMin);
                state->vMax[i] = static_cast<float>(c.voltageMax);
            }
            if (c.currentMax > c.currentMin) {
                state->iMin[i] = static_cast<float>(c.currentMin);
                state->iMax[i] = static_cast<float>(c.currentMax);
            }
            state->currentReadback[i] = c.currentReadback;

            // Start the sliders on the instrument's setpoints, which it already
            // seeded from the device (or from full scale on a fresh one).
            state->railEnabled[i] = ps->channelEnabled(i);
            state->vSet[i] = static_cast<float>(ps->getVoltage(i));
            state->iSet[i] = static_cast<float>(ps->getCurrentLimit(i));
        }

        if (state->hasPowerLimit) {
            state->pMin   = static_cast<float>(ps->powerLimitMin());
            state->pMax   = static_cast<float>(ps->powerLimitMax());
            state->pLimit = static_cast<float>(ps->getPowerLimit());
        }
        state->masterEnable = ps->isEnabled();
        state->status       = ps->getStatus();
        state->monitor      = ps->systemMonitor();
    }

    // Copy the UI's pending values into the instrument, ready to be pushed.
    auto stage = [&app, state] {
        auto* ps = app.supplies();
        if (!ps) return;
        for (int i = 0; i < state->railCount; ++i) {
            ps->setChannelEnabled(i, state->railEnabled[i]);
            ps->setVoltage(i, state->vSet[i]);
            ps->setCurrentLimit(i, state->iSet[i]);
        }
        if (state->hasPowerLimit) ps->setPowerLimit(state->pLimit);
    };

    auto enableBtn = Button(" Enable ", [&app, state, stage] {
        state->masterEnable = !state->masterEnable;
        if (auto* ps = app.supplies()) {
            stage();                       // bring the rails up at the shown settings
            ps->enable(state->masterEnable);
        }
    });

    auto applyBtn = Button(" Apply ", [&app, state, stage] {
        if (auto* ps = app.supplies()) {
            stage();
            ps->apply();
        }
    });

    auto refreshBtn = Button(" Refresh ", [&app, state] {
        if (auto* ps = app.supplies()) {
            ps->refresh();
            state->status  = ps->getStatus();
            state->monitor = ps->systemMonitor();
        }
    });

    // Per-rail controls.
    Components railControls;
    std::vector<Component> railEnableBox(kMaxRails), vSlider(kMaxRails), iSlider(kMaxRails);
    for (int i = 0; i < state->railCount; ++i) {
        const std::string label = state->status.size() > static_cast<size_t>(i)
                                      ? state->status[i].label
                                      : std::to_string(i);
        railEnableBox[i] = Checkbox(label + " on", &state->railEnabled[i]);
        vSlider[i] = Slider(label + " V:", &state->vSet[i],
                            state->vMin[i], state->vMax[i], 0.01f);
        iSlider[i] = Slider(label + " I:", &state->iSet[i],
                            state->iMin[i], state->iMax[i], 0.01f);
        railControls.push_back(railEnableBox[i]);
        railControls.push_back(vSlider[i]);
        railControls.push_back(iSlider[i]);
    }

    auto powerSlider = Slider("Limit:", &state->pLimit, state->pMin, state->pMax, 0.1f);

    Components all = {enableBtn, applyBtn, refreshBtn};
    for (auto& c : railControls) all.push_back(c);
    if (state->hasPowerLimit) all.push_back(powerSlider);
    auto controls = Container::Vertical(all);

    return Renderer(controls, [=, &app] {
        // Keep the readback live; FDwfAnalogIOStatus is the only USB round trip.
        if (auto* ps = app.supplies()) {
            ps->refresh();
            state->status  = ps->getStatus();
            state->monitor = ps->systemMonitor();
            state->masterEnable = ps->isEnabled();
        }

        auto railBox = [&](int i, Color col) {
            const bool haveStatus = state->status.size() > static_cast<size_t>(i);
            const auto st = haveStatus ? state->status[i] : SupplyChannelStatus{};
            const bool live = state->masterEnable && st.enabled;

            // Surface settings that have been changed but not pushed yet.
            const bool vPending = std::abs(st.voltage_set - state->vSet[i]) > 0.005;
            const bool iPending = std::abs(st.current_limit - state->iSet[i]) > 0.005;

            Elements rows{
                text(" " + (haveStatus ? st.name : std::string("Rail ") + std::to_string(i)))
                    | bold | color(col),
                separator(),
                hbox({text("  Rail:    "), text(st.enabled ? "ON " : "OFF") |
                    color(st.enabled ? Color::Green : Color::GrayDark) | bold}),
                hbox({text("  Voltage: "), text(fmtV(st.voltage_set)), text(" → "),
                      text(fmtV(st.voltage_actual)) | bold |
                          color(live ? Color::Green : Color::GrayLight)}),
            };
            if (vPending) {
                rows.push_back(hbox({text("           "),
                    text("apply for " + fmtV(state->vSet[i])) | color(Color::Yellow)}));
            }
            rows.push_back(separator());
            rows.push_back(hbox({text("  I limit: "),
                text(fmtI(st.current_limit)) | color(Color::Yellow)}));
            if (iPending) {
                rows.push_back(hbox({text("           "),
                    text("apply for " + fmtI(state->iSet[i])) | color(Color::Yellow)}));
            }
            if (state->currentReadback[i]) {
                rows.push_back(hbox({text("  I draw:  "), text(fmtI(st.current_actual))}));
            } else {
                // The AD3 accepts a per-rail limit but reports no per-rail
                // current; total draw shows up on the System Monitor instead.
                rows.push_back(hbox({text("  I draw:  "), text("n/a — see USB/AUX") | dim}));
            }

            // Each rail's controls live in its own box rather than a shared
            // column, so the view still fits an 80-column terminal.
            rows.push_back(separator());
            rows.push_back(railEnableBox[i]->Render());
            rows.push_back(vSlider[i]->Render());
            rows.push_back(iSlider[i]->Render());

            return vbox(rows) | border | flex;
        };

        Elements boxes;
        for (int i = 0; i < state->railCount; ++i) {
            boxes.push_back(railBox(i, i == 0 ? Color::Red : Color::Blue));
        }
        if (boxes.empty()) {
            boxes.push_back(text(" No programmable supply rails found") |
                            color(Color::Red) | border | flex);
        }

        Elements header{
            text(" Power Supply") | bold,
            text("  Master: ") | bold,
            text(state->masterEnable ? "ENABLED" : "DISABLED") |
                color(state->masterEnable ? Color::Green : Color::Red) | bold,
            text(" "),
            enableBtn->Render(), text(" "),
            applyBtn->Render(), text(" "),
            refreshBtn->Render(),
            filler(),
        };
        if (state->monitor.valid) {
            const auto& m = state->monitor;
            header.push_back(text("USB " + fmtV(m.vusb) + " " + fmtI(m.iusb) +
                                  "   AUX " + fmtV(m.vaux) + " " + fmtI(m.iaux) +
                                  "   " + fmtC(m.tempC) + " ") | dim);
        }

        Elements body{
            hbox(header),
            separator(),
            hbox(boxes) | flex,
        };
        if (state->hasPowerLimit) {
            body.push_back(hbox({
                text(" Total budget ") | bold,
                text(fmtW(state->pLimit)) | dim,
                text(" "),
                powerSlider->Render() | flex,
            }));
        }

        return vbox(body);
    });
}

} // namespace digilentui::ui
