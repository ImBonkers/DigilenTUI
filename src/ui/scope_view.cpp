#include "ui/scope_view.hpp"
#include "app.hpp"
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/dom/canvas.hpp>
#include <algorithm>
#include <cmath>
#include <sstream>
#include <iomanip>

namespace digilentui::ui {

static std::string fmtV(double v) {
    std::ostringstream ss;
    if (std::abs(v) < 0.001) ss << std::fixed << std::setprecision(1) << v * 1e6 << " uV";
    else if (std::abs(v) < 1.0) ss << std::fixed << std::setprecision(2) << v * 1e3 << " mV";
    else ss << std::fixed << std::setprecision(3) << v << " V";
    return ss.str();
}

static std::string fmtHz(double f) {
    std::ostringstream ss;
    if (f >= 1e6) ss << std::fixed << std::setprecision(2) << f / 1e6 << " MHz";
    else if (f >= 1e3) ss << std::fixed << std::setprecision(2) << f / 1e3 << " kHz";
    else ss << std::fixed << std::setprecision(1) << f << " Hz";
    return ss.str();
}

ftxui::Component createScopeView(App& app) {
    using namespace ftxui;

    struct State {
        bool running = false;
        bool ch1Enabled = true;
        bool ch2Enabled = true;
        float triggerLevel = 2.5f;  // 2.5V — good default for 0-5V signals
        int triggerSlope = 0;
        int timebaseIdx = 9;  // 1ms default — good for ~500Hz signals
        int ch1RangeIdx = 3;  // 5V default
        int ch2RangeIdx = 3;
        std::vector<double> ch1, ch2;
        ScopeMeasurements meas1, meas2;

        std::vector<std::string> slopeLabels = {"Rise", "Fall", "Either"};
        std::vector<std::string> rangeLabels = {"0.5V", "1V", "2V", "5V", "10V", "25V"};
        std::vector<double> rangeValues = {0.5, 1.0, 2.0, 5.0, 10.0, 25.0};
        std::vector<std::string> timebaseLabels = {"1us", "2us", "5us", "10us", "20us", "50us", "100us", "200us", "500us", "1ms", "2ms", "5ms"};
        std::vector<double> sampleRates = {100e6, 50e6, 20e6, 10e6, 5e6, 2e6, 1e6, 500e3, 200e3, 100e3, 50e3, 20e3};
    };
    auto state = std::make_shared<State>();

    auto ch1Toggle   = Checkbox("CH1", &state->ch1Enabled);
    auto ch2Toggle   = Checkbox("CH2", &state->ch2Enabled);
    auto trigSlider   = Slider("Trig:", &state->triggerLevel, -5.0f, 5.0f, 0.1f);
    auto slopeMenu    = Dropdown(&state->slopeLabels, &state->triggerSlope);
    auto ch1Range     = Dropdown(&state->rangeLabels, &state->ch1RangeIdx);
    auto ch2Range     = Dropdown(&state->rangeLabels, &state->ch2RangeIdx);
    auto timebase     = Dropdown(&state->timebaseLabels, &state->timebaseIdx);

    // Build a ScopeConfig from current UI state
    auto buildConfig = [state] {
        ScopeConfig cfg;
        cfg.sampleRate = state->sampleRates[state->timebaseIdx];
        cfg.channelEnabled[0] = state->ch1Enabled;
        cfg.channelEnabled[1] = state->ch2Enabled;
        cfg.channelRange[0] = state->rangeValues[state->ch1RangeIdx];
        cfg.channelRange[1] = state->rangeValues[state->ch2RangeIdx];
        cfg.triggerLevel = state->triggerLevel;
        cfg.triggerSlope = static_cast<TriggerSlope>(state->triggerSlope);
        return cfg;
    };

    auto runBtn = Button(" Run ", [&app, state, buildConfig] {
        state->running = !state->running;
        if (app.scope()) {
            app.scope()->stopAcquisition();
            if (state->running) {
                app.scope()->configure(buildConfig());
                app.scope()->setOnDataReady([&app] {
                    app.screen().Post(Event::Custom);
                });
                app.scope()->startAcquisition();
            }
        }
    });

    auto controls = Container::Vertical({
        ch1Toggle, ch2Toggle,
        trigSlider, slopeMenu,
        ch1Range, ch2Range,
        timebase, runBtn,
    });

    // Track previous settings to detect changes
    struct SettingsSnapshot {
        bool ch1, ch2;
        float trig;
        int slope, tb, r1, r2;
        bool operator!=(const SettingsSnapshot& o) const {
            return ch1!=o.ch1 || ch2!=o.ch2 || trig!=o.trig ||
                   slope!=o.slope || tb!=o.tb || r1!=o.r1 || r2!=o.r2;
        }
    };
    auto lastSettings = std::make_shared<SettingsSnapshot>(SettingsSnapshot{
        state->ch1Enabled, state->ch2Enabled, state->triggerLevel,
        state->triggerSlope, state->timebaseIdx, state->ch1RangeIdx, state->ch2RangeIdx
    });

    return Renderer(controls, [=, &app, buildConfig] {
        // Live-update: queue reconfigure when settings change while running
        if (state->running && app.scope()) {
            SettingsSnapshot cur{
                state->ch1Enabled, state->ch2Enabled, state->triggerLevel,
                state->triggerSlope, state->timebaseIdx, state->ch1RangeIdx, state->ch2RangeIdx
            };
            if (cur != *lastSettings) {
                app.scope()->reconfigure(buildConfig());
                *lastSettings = cur;
            }
            app.scope()->getData(state->ch1, state->ch2);
            state->meas1 = app.scope()->getMeasurements(0);
            state->meas2 = app.scope()->getMeasurements(1);
        }

        int canvasW = 200;
        int canvasH = 80;
        double range1 = state->rangeValues[state->ch1RangeIdx];
        double range2 = state->rangeValues[state->ch2RangeIdx];
        int midY = canvasH / 2;

        auto c = Canvas(canvasW, canvasH);

        // Horizontal grid lines (8 divisions) — dotted
        for (int div = 0; div <= 8; ++div) {
            int y = div * canvasH / 8;
            if (y >= canvasH) y = canvasH - 1;
            for (int x = 0; x < canvasW; x += 4) {
                c.DrawPoint(x, y, false, Color::GrayDark);
            }
        }

        // Vertical grid lines (10 divisions) — dotted
        for (int div = 0; div <= 10; ++div) {
            int x = div * canvasW / 10;
            if (x >= canvasW) x = canvasW - 1;
            for (int y = 0; y < canvasH; y += 4) {
                c.DrawPoint(x, y, false, Color::GrayDark);
            }
        }

        // Center line (0V) — brighter, denser dots
        for (int x = 0; x < canvasW; x += 2) {
            c.DrawPoint(x, midY, false, Color::GrayLight);
        }

        // Draw waveforms
        auto drawWave = [&](const std::vector<double>& data, double range, Color col) {
            if (data.empty()) return;
            for (int x = 1; x < canvasW; ++x) {
                size_t idx0 = static_cast<size_t>((x - 1) * (long)data.size() / canvasW);
                size_t idx1 = static_cast<size_t>(x * (long)data.size() / canvasW);
                if (idx0 >= data.size()) idx0 = data.size() - 1;
                if (idx1 >= data.size()) idx1 = data.size() - 1;
                int y0 = midY - static_cast<int>(data[idx0] / range * midY);
                int y1 = midY - static_cast<int>(data[idx1] / range * midY);
                y0 = std::clamp(y0, 0, canvasH - 1);
                y1 = std::clamp(y1, 0, canvasH - 1);
                c.DrawPointLine(x - 1, y0, x, y1, col);
            }
        };

        if (state->ch1Enabled) drawWave(state->ch1, range1, Color::Yellow);
        if (state->ch2Enabled) drawWave(state->ch2, range2, Color::Cyan);

        // Trigger level marker — dashed red line
        {
            int ty = midY - static_cast<int>(state->triggerLevel / range1 * midY);
            ty = std::clamp(ty, 0, canvasH - 1);
            for (int x = 0; x < canvasW; x += 6) {
                c.DrawPoint(x, ty, false, Color::Red);
            }
        }

        // Build voltage scale labels (left side of canvas)
        auto voltLabel = [](double v) -> std::string {
            if (v == 0.0) return "  0V";
            std::ostringstream ss;
            if (std::abs(v) >= 1.0) ss << std::fixed << std::setprecision(1) << std::showpos << v << "V";
            else ss << std::fixed << std::setprecision(0) << std::showpos << v * 1000 << "mV";
            return ss.str();
        };

        // Voltage labels for 5 positions: +range, +range/2, 0, -range/2, -range
        Elements scaleLabels;
        int labelCount = 5;
        for (int i = 0; i < labelCount; ++i) {
            double v = range1 * (1.0 - 2.0 * i / (labelCount - 1));
            auto lbl = text(voltLabel(v)) | dim | size(WIDTH, EQUAL, 7);
            if (i == labelCount / 2) lbl = text(voltLabel(v)) | bold | size(WIDTH, EQUAL, 7);
            scaleLabels.push_back(lbl);
            if (i < labelCount - 1) scaleLabels.push_back(filler());
        }

        auto meas = [](const std::string& label, const ScopeMeasurements& m, Color col) {
            return vbox({
                text(" " + label) | bold | color(col),
                hbox({text("  Vpp:  "), text(fmtV(m.vpp))}),
                hbox({text("  Vmax: "), text(fmtV(m.vmax))}),
                hbox({text("  Vmin: "), text(fmtV(m.vmin))}),
                hbox({text("  Vavg: "), text(fmtV(m.vavg))}),
                hbox({text("  Vrms: "), text(fmtV(m.vrms))}),
                hbox({text("  Freq: "), text(fmtHz(m.freq))}),
            });
        };

        auto controlPanel = vbox({
            text(" Oscilloscope") | bold,
            separator(),
            hbox({text(" "), ch1Toggle->Render(), text("  "), ch2Toggle->Render()}),
            separator(),
            text(" Trigger:") | bold,
            trigSlider->Render(),
            text(" " + fmtV(state->triggerLevel)) | color(Color::Red),
            hbox({text(" Slope: "), slopeMenu->Render()}),
            separator(),
            hbox({text(" CH1 Range: "), ch1Range->Render()}),
            hbox({text(" CH2 Range: "), ch2Range->Render()}),
            hbox({text(" Timebase:  "), timebase->Render()}),
            separator(),
            hbox({text(" "), runBtn->Render()}) | center,
            text(state->running ? " RUNNING" : " STOPPED") |
                color(state->running ? Color::Green : Color::Red),
        });

        auto measurements = vbox({
            meas("CH1", state->meas1, Color::Yellow),
            separator(),
            meas("CH2", state->meas2, Color::Cyan),
        });

        return hbox({
            vbox({
                hbox({
                    vbox(scaleLabels) | size(WIDTH, EQUAL, 7),
                    canvas(std::move(c)) | flex,
                }) | flex | border,
                measurements | border,
            }) | flex,
            vbox({controlPanel}) | size(WIDTH, EQUAL, 28) | border,
        });
    });
}

} // namespace digilentui::ui
