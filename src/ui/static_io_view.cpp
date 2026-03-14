#include "ui/static_io_view.hpp"
#include "app.hpp"
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>

namespace digilentui::ui {

ftxui::Component createStaticIOView(App& app) {
    using namespace ftxui;

    struct State {
        bool direction[16] = {};  // false=input, true=output
        bool output[16] = {};
        uint32_t inputState = 0;
    };
    auto state = std::make_shared<State>();

    auto readBtn = Button(" Read ", [&app, state] {
        if (app.staticIO()) {
            state->inputState = app.staticIO()->readInputs();
        }
    });

    auto writeBtn = Button(" Write ", [&app, state] {
        if (app.staticIO()) {
            uint32_t dirMask = 0, outVal = 0;
            for (int i = 0; i < 16; ++i) {
                if (state->direction[i]) dirMask |= (1u << i);
                if (state->output[i]) outVal |= (1u << i);
            }
            app.staticIO()->setOutputEnable(dirMask);
            app.staticIO()->setOutputs(outVal);
        }
    });

    auto controls = Container::Vertical({readBtn, writeBtn});

    return Renderer(controls, [=, &app] {
        Elements rows;
        rows.push_back(hbox({
            text(" Pin ") | bold | size(WIDTH, EQUAL, 6),
            text(" Dir ") | bold | size(WIDTH, EQUAL, 8),
            text(" Output ") | bold | size(WIDTH, EQUAL, 10),
            text(" Input ") | bold | size(WIDTH, EQUAL, 8),
        }));
        rows.push_back(separator());

        for (int i = 0; i < 16; ++i) {
            bool inputBit = (state->inputState >> i) & 1;
            rows.push_back(hbox({
                text(" D" + std::to_string(i) + " ") | size(WIDTH, EQUAL, 6),
                text(state->direction[i] ? " OUT " : " IN  ") |
                    color(state->direction[i] ? Color::Yellow : Color::Cyan) |
                    size(WIDTH, EQUAL, 8),
                text(state->output[i] ? "   HIGH " : "   LOW  ") |
                    color(state->output[i] ? Color::Green : Color::GrayDark) |
                    size(WIDTH, EQUAL, 10),
                text(inputBit ? "  HIGH" : "  LOW ") |
                    color(inputBit ? Color::Green : Color::GrayDark) |
                    size(WIDTH, EQUAL, 8),
            }));
        }

        return vbox({
            text(" Static I/O - GPIO") | bold,
            separator(),
            hbox({text(" "), readBtn->Render(), text("  "), writeBtn->Render()}),
            separator(),
            vbox(rows) | vscroll_indicator | frame,
        });
    });
}

} // namespace digilentui::ui
