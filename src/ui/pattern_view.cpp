#include "ui/pattern_view.hpp"
#include "app.hpp"
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>

namespace digilentui::ui {

ftxui::Component createPatternView(App& app) {
    using namespace ftxui;

    struct State {
        bool running = false;
        bool channelEnabled[16] = {};
        float frequency[16] = {};
        float dutyCycle[16] = {};
        int selectedChannel = 0;
        std::vector<std::string> channelNames;

        State() {
            for (int i = 0; i < 16; ++i) {
                frequency[i] = 1000.0f;
                dutyCycle[i] = 50.0f;
                channelNames.push_back("DIO " + std::to_string(i));
            }
        }
    };
    auto state = std::make_shared<State>();

    auto chMenu = Menu(&state->channelNames, &state->selectedChannel);

    auto startBtn = Button(state->running ? " Stop " : " Start ", [&app, state] {
        state->running = !state->running;
        if (app.pattern()) {
            if (state->running) {
                for (int i = 0; i < 16; ++i) {
                    PatternChannelConfig cfg;
                    cfg.enabled = state->channelEnabled[i];
                    cfg.frequency = state->frequency[i];
                    cfg.dutyCycle = state->dutyCycle[i];
                    app.pattern()->configure(i, cfg);
                }
                app.pattern()->start();
            } else {
                app.pattern()->stop();
            }
        }
    });

    // Controls are rendered based on selectedChannel
    auto all = Container::Vertical({chMenu, startBtn});

    return Renderer(all, [=, &app] {
        int ch = state->selectedChannel;

        Elements rows;
        for (int i = 0; i < 16; ++i) {
            auto row = hbox({
                text(state->channelEnabled[i] ? "[x] " : "[ ] ") |
                    color(state->channelEnabled[i] ? Color::Green : Color::GrayDark),
                text("DIO " + std::to_string(i)) |
                    (i == ch ? bold : nothing) |
                    (i == ch ? color(Color::White) : color(Color::GrayLight)),
                filler(),
                text(std::to_string(static_cast<int>(state->frequency[i])) + " Hz ") | dim,
            });
            rows.push_back(row);
        }

        auto channelList = vbox(rows) | vscroll_indicator | frame | size(HEIGHT, LESS_THAN, 18);

        auto detail = vbox({
            text(" DIO " + std::to_string(ch) + " Config") | bold,
            separator(),
            hbox({text("  Enabled:  "), text(state->channelEnabled[ch] ? "Yes" : "No") |
                color(state->channelEnabled[ch] ? Color::Green : Color::Red)}),
            hbox({text("  Freq:     "), text(std::to_string(static_cast<int>(state->frequency[ch])) + " Hz")}),
            hbox({text("  Duty:     "), text(std::to_string(static_cast<int>(state->dutyCycle[ch])) + "%")}),
        });

        return vbox({
            text(" Pattern Generator") | bold,
            separator(),
            hbox({
                vbox({
                    text(" Channels") | bold,
                    chMenu->Render() | vscroll_indicator | frame | size(HEIGHT, LESS_THAN, 18),
                }) | border | size(WIDTH, EQUAL, 30),
                vbox({
                    detail | border,
                    separator(),
                    hbox({text(" "), startBtn->Render()}) | center,
                    text(state->running ? " RUNNING" : " STOPPED") |
                        color(state->running ? Color::Green : Color::Red),
                }) | flex | border,
            }) | flex,
        });
    });
}

} // namespace digilentui::ui
