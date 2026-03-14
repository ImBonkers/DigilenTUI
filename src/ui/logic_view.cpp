#include "ui/logic_view.hpp"
#include "app.hpp"
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/dom/canvas.hpp>
#include <cstdint>

namespace digilentui::ui {

ftxui::Component createLogicView(App& app) {
    using namespace ftxui;

    struct State {
        bool running = false;
        int channelCount = 8;
        std::vector<uint16_t> data;
        float sampleRateKHz = 10.0f; // 10 kHz default — captures ~0.4s with 4096 samples
    };
    auto state = std::make_shared<State>();

    auto runBtn = Button(" Capture ", [&app, state] {
        state->running = !state->running;
        if (app.logic()) {
            if (state->running) {
                LogicConfig cfg;
                cfg.sampleRate = state->sampleRateKHz * 1e3;
                cfg.channelCount = state->channelCount;
                app.logic()->configure(cfg);
                app.logic()->setOnDataReady([&app] {
                    app.screen().Post(Event::Custom);
                });
                app.logic()->startCapture();
            } else {
                app.logic()->stopCapture();
            }
        }
    });

    auto rateSlider = Slider("Rate (kHz):", &state->sampleRateKHz, 1.0f, 1000.0f, 1.0f);
    auto controls = Container::Vertical({rateSlider, runBtn});

    return Renderer(controls, [=, &app] {
        if (app.logic() && state->running) {
            app.logic()->getData(state->data);
        }

        int numCh = state->channelCount;
        int canvasW = 200;
        int chHeight = 6;
        int canvasH = numCh * chHeight + 4;
        auto c = Canvas(canvasW, canvasH);

        if (!state->data.empty()) {
            for (int ch = 0; ch < numCh; ++ch) {
                int baseY = ch * chHeight + 2;
                Color col = (ch % 2 == 0) ? Color::Cyan : Color::Yellow;

                // Channel label area — draw signal
                for (int x = 1; x < canvasW && x < static_cast<int>(state->data.size()); ++x) {
                    int idx0 = (x - 1) * state->data.size() / canvasW;
                    int idx1 = x * state->data.size() / canvasW;
                    if (idx0 >= static_cast<int>(state->data.size())) idx0 = state->data.size() - 1;
                    if (idx1 >= static_cast<int>(state->data.size())) idx1 = state->data.size() - 1;

                    bool val0 = (state->data[idx0] >> ch) & 1;
                    bool val1 = (state->data[idx1] >> ch) & 1;
                    int y0 = baseY + (val0 ? 0 : chHeight - 2);
                    int y1 = baseY + (val1 ? 0 : chHeight - 2);

                    c.DrawPointLine(x - 1, y0, x, y1, col);
                }
            }
        }

        // Channel labels
        Elements channelLabels;
        for (int ch = 0; ch < numCh; ++ch) {
            channelLabels.push_back(
                text("D" + std::to_string(ch)) |
                    color(ch % 2 == 0 ? Color::Cyan : Color::Yellow) |
                    size(HEIGHT, EQUAL, 1)
            );
            // spacing between channel labels to match canvas
            if (ch < numCh - 1) channelLabels.push_back(text("") | size(HEIGHT, EQUAL, 1));
        }

        double captureTime = state->data.size() / (state->sampleRateKHz * 1e3);
        auto controlPanel = vbox({
            text(" Logic Analyzer") | bold,
            separator(),
            rateSlider->Render(),
            text(" " + std::to_string(static_cast<int>(state->sampleRateKHz)) + " kHz") | dim,
            separator(),
            hbox({text(" "), runBtn->Render()}),
            text(state->running ? " CAPTURING" : " STOPPED") |
                color(state->running ? Color::Green : Color::Red),
            separator(),
            text(" Channels: " + std::to_string(numCh)),
            text(" Samples: " + std::to_string(state->data.size())),
        });

        return hbox({
            hbox({
                vbox(channelLabels) | size(WIDTH, EQUAL, 4),
                canvas(std::move(c)) | flex,
            }) | flex | border,
            controlPanel | size(WIDTH, EQUAL, 28) | border,
        });
    });
}

} // namespace digilentui::ui
