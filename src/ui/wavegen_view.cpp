#include "ui/wavegen_view.hpp"
#include "app.hpp"
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/dom/canvas.hpp>
#include <cmath>
#include <sstream>
#include <iomanip>

namespace digilentui::ui {

ftxui::Component createWavegenView(App& app) {
    using namespace ftxui;

    struct State {
        int selectedChannel = 0;
        int waveShape[2] = {1, 1};
        float frequency[2] = {1000.0f, 1000.0f};
        float amplitude[2] = {1.0f, 1.0f};
        float offset[2] = {0.0f, 0.0f};
        float symmetry[2] = {50.0f, 50.0f};
        bool enabled[2] = {false, false};

        std::vector<std::string> channelLabels = {"W1", "W2"};
        std::vector<std::string> shapeLabels = {"DC", "Sine", "Square", "Triangle", "Ramp Up", "Ramp Down", "Noise"};
    };
    auto state = std::make_shared<State>();

    auto channelSel = Toggle(&state->channelLabels, &state->selectedChannel);

    auto makeChannelControls = [&](int ch) {
        auto shapeMenu = Dropdown(&state->shapeLabels, &state->waveShape[ch]);
        auto freqSlider = Slider("Freq:", &state->frequency[ch], 0.1f, 12000000.0f, 100.0f);
        auto ampSlider = Slider("Amp: ", &state->amplitude[ch], 0.0f, 5.0f, 0.01f);
        auto offSlider = Slider("Off: ", &state->offset[ch], -5.0f, 5.0f, 0.01f);
        auto symSlider = Slider("Duty:", &state->symmetry[ch], 0.0f, 100.0f, 1.0f);

        auto enableBtn = Button(" Enable ", [&app, state, ch] {
            state->enabled[ch] = !state->enabled[ch];
            if (app.wavegen()) {
                WavegenChannelConfig cfg;
                cfg.enabled = state->enabled[ch];
                cfg.shape = static_cast<WaveShape>(state->waveShape[ch]);
                cfg.frequency = state->frequency[ch];
                cfg.amplitude = state->amplitude[ch];
                cfg.offset = state->offset[ch];
                cfg.symmetry = state->symmetry[ch];
                app.wavegen()->configure(ch, cfg);
                app.wavegen()->enable(ch, state->enabled[ch]);
            }
        });

        auto applyBtn = Button(" Apply ", [&app, state, ch] {
            if (app.wavegen()) {
                WavegenChannelConfig cfg;
                cfg.enabled = state->enabled[ch];
                cfg.shape = static_cast<WaveShape>(state->waveShape[ch]);
                cfg.frequency = state->frequency[ch];
                cfg.amplitude = state->amplitude[ch];
                cfg.offset = state->offset[ch];
                cfg.symmetry = state->symmetry[ch];
                app.wavegen()->configure(ch, cfg);
                if (cfg.enabled) app.wavegen()->enable(ch, true);
            }
        });

        return Container::Vertical({shapeMenu, freqSlider, ampSlider, offSlider, symSlider, enableBtn, applyBtn});
    };

    auto ch1Controls = makeChannelControls(0);
    auto ch2Controls = makeChannelControls(1);
    auto channelTab = Container::Tab({ch1Controls, ch2Controls}, &state->selectedChannel);

    auto all = Container::Vertical({channelSel, channelTab});

    return Renderer(all, [=, &app] {
        int ch = state->selectedChannel;
        std::ostringstream freqStr, ampStr, offStr;
        freqStr << std::fixed << std::setprecision(1) << state->frequency[ch] << " Hz";
        ampStr << std::fixed << std::setprecision(3) << state->amplitude[ch] << " V";
        offStr << std::fixed << std::setprecision(3) << state->offset[ch] << " V";

        auto status = vbox({
            text(" Channel " + state->channelLabels[ch] + " Status") | bold,
            separator(),
            hbox({text("  Shape:     "), text(state->shapeLabels[state->waveShape[ch]]) | bold}),
            hbox({text("  Frequency: "), text(freqStr.str())}),
            hbox({text("  Amplitude: "), text(ampStr.str())}),
            hbox({text("  Offset:    "), text(offStr.str())}),
            hbox({text("  Symmetry:  "), text(std::to_string(static_cast<int>(state->symmetry[ch])) + "%")}),
            hbox({text("  Output:    "), text(state->enabled[ch] ? "ON" : "OFF") |
                color(state->enabled[ch] ? Color::Green : Color::Red) | bold}),
        });

        // Canvas waveform preview — 3 cycles of the selected shape
        int pw = 120, ph = 40;
        auto pc = Canvas(pw, ph);
        int midY = ph / 2;

        // Horizontal guides: top (+A), center (0), bottom (-A)
        for (int x = 0; x < pw; x += 4) {
            pc.DrawPoint(x, 1, false, Color::GrayDark);       // +Amplitude
            pc.DrawPoint(x, ph - 2, false, Color::GrayDark);  // -Amplitude
        }
        // Center line (0V) — brighter
        for (int x = 0; x < pw; x += 2)
            pc.DrawPoint(x, midY, false, Color::GrayLight);
        // Vertical guides: cycle boundaries
        for (int cyc = 0; cyc <= 3; ++cyc) {
            int x = cyc * pw / 3;
            if (x >= pw) x = pw - 1;
            for (int y = 0; y < ph; y += 4)
                pc.DrawPoint(x, y, false, Color::GrayDark);
        }

        auto waveVal = [&](double t) -> double {
            // t is 0..1 within one cycle
            double duty = state->symmetry[ch] / 100.0;
            switch (state->waveShape[ch]) {
                case 0: return 0.0; // DC
                case 1: return std::sin(2.0 * M_PI * t); // Sine
                case 2: return (t < duty) ? 1.0 : -1.0; // Square
                case 3: // Triangle
                    if (t < 0.25) return t * 4.0;
                    if (t < 0.75) return 2.0 - t * 4.0;
                    return t * 4.0 - 4.0;
                case 4: return 2.0 * t - 1.0; // Ramp Up
                case 5: return 1.0 - 2.0 * t; // Ramp Down
                case 6: return (double)(rand() % 200 - 100) / 100.0; // Noise
                default: return 0.0;
            }
        };

        // Compute display range to fit amplitude + offset
        double amp = state->amplitude[ch];
        double off = state->offset[ch];
        double vTop = off + amp;
        double vBot = off - amp;
        // Expand range symmetrically to fit the full waveform
        double displayMax = std::max(std::abs(vTop), std::abs(vBot));
        if (displayMax < 0.01) displayMax = 1.0; // avoid div by zero for DC 0V

        int cycles = 3;
        Color waveCol = (ch == 0) ? Color::Yellow : Color::Cyan;
        for (int x = 1; x < pw; ++x) {
            double t0 = std::fmod((double)(x - 1) / pw * cycles, 1.0);
            double t1 = std::fmod((double)x / pw * cycles, 1.0);
            // waveVal returns -1..+1, scale by amplitude and add offset
            double v0 = waveVal(t0) * amp + off;
            double v1 = waveVal(t1) * amp + off;
            int y0 = midY - static_cast<int>(v0 / displayMax * (midY - 2));
            int y1 = midY - static_cast<int>(v1 / displayMax * (midY - 2));
            y0 = std::clamp(y0, 0, ph - 1);
            y1 = std::clamp(y1, 0, ph - 1);
            pc.DrawPointLine(x - 1, y0, x, y1, waveCol);
        }

        // Offset line — show where 0V-relative offset sits
        if (std::abs(off) > 0.001) {
            int offY = midY - static_cast<int>(off / displayMax * (midY - 2));
            offY = std::clamp(offY, 0, ph - 1);
            for (int x = 0; x < pw; x += 6)
                pc.DrawPoint(x, offY, false, Color::Magenta);
        }

        auto fmtLabel = [](double v) {
            std::ostringstream ss;
            ss << std::fixed << std::setprecision(2) << std::showpos << v << "V";
            return ss.str();
        };

        auto preview = vbox({
            text(" Preview: " + state->shapeLabels[state->waveShape[ch]]) | bold,
            separator(),
            hbox({
                vbox({
                    text(fmtLabel(displayMax)) | dim,
                    filler(),
                    text("  0V ") | bold,
                    filler(),
                    text(fmtLabel(-displayMax)) | dim,
                }) | size(WIDTH, EQUAL, 6),
                canvas(std::move(pc)) | flex,
            }),
        });

        return vbox({
            text(" Waveform Generator") | bold,
            separator(),
            channelSel->Render() | center,
            separator(),
            hbox({
                vbox({
                    text(" Controls") | bold,
                    separator(),
                    channelTab->Render(),
                }) | border | size(WIDTH, EQUAL, 40),
                vbox({
                    status | border,
                    preview | border,
                }) | flex,
            }) | flex,
        });
    });
}

} // namespace digilentui::ui
