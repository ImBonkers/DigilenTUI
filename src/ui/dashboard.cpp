#include "ui/dashboard.hpp"
#include "app.hpp"
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>

namespace diligent::ui {

ftxui::Component createDashboard(App& app) {
    using namespace ftxui;

    return Renderer([&app] {
        auto& dev = app.device();

        Elements deviceRows;
        if (dev.devices().empty()) {
            deviceRows.push_back(text("  No devices found. Check USB connection.") | color(Color::Red));
        } else {
            for (auto& d : dev.devices()) {
                auto row = hbox({
                    text("  " + std::to_string(d.index) + ". ") | bold,
                    text(d.name) | color(Color::Cyan),
                    text("  SN: " + d.serial) | dim,
                    text(d.isOpen ? "  [OPEN]" : "  [AVAILABLE]") |
                        color(d.isOpen ? Color::Green : Color::Yellow),
                });
                deviceRows.push_back(row);
            }
        }

        Elements infoRows;
        if (dev.isOpen()) {
            auto& cur = dev.currentDevice();
            infoRows.push_back(hbox({text("  Name:     ") | bold, text(cur.name)}));
            infoRows.push_back(hbox({text("  Serial:   ") | bold, text(cur.serial)}));
            infoRows.push_back(hbox({text("  Device ID:") | bold, text(" " + std::to_string(cur.deviceId))}));
            infoRows.push_back(hbox({text("  Revision: ") | bold, text(" " + std::to_string(cur.deviceRevision))}));
#ifdef DWF_MOCK
            infoRows.push_back(hbox({text("  Backend:  ") | bold, text(" Mock (no hardware)") | color(Color::Yellow)}));
#else
            infoRows.push_back(hbox({text("  Backend:  ") | bold, text(" WaveForms SDK") | color(Color::Green)}));
#endif
        } else {
            infoRows.push_back(text("  No device connected") | color(Color::Red));
        }

        auto logo = vbox({
            text(R"(  ____  _ _ _                 _   _____ _   _ ___ )") | color(Color::Cyan),
            text(R"( |  _ \(_) (_) __ _  ___ _ __| |_|_   _| | | |_ _|)") | color(Color::Cyan),
            text(R"( | | | | | | |/ _` |/ _ \ '_ \  _| | | | | | || | )") | color(Color::Cyan),
            text(R"( | |_| | | | | (_| |  __/ | | | |_ | | | |_| || | )") | color(Color::Cyan),
            text(R"( |____/|_|_|_|\__, |\___|_| |_|\__||_|  \___/|___|)") | color(Color::Cyan),
            text(R"(              |___/                                )") | color(Color::Cyan),
        });

        auto instruments = vbox({
            text("  Available Instruments:") | bold,
            text(""),
            text("  [1] Oscilloscope    - 2ch Analog Input, 30MHz BW"),
            text("  [2] Waveform Gen    - 2ch Analog Output, 12MHz"),
            text("  [3] Logic Analyzer  - 16ch Digital Input, 100MHz"),
            text("  [4] Pattern Gen     - 16ch Digital Output, 100MHz"),
            text("  [5] Power Supply    - V+/V- programmable supply"),
            text("  [6] DMM             - Voltage/Current/Resistance"),
            text("  [7] Static I/O      - 16ch GPIO read/write"),
        });

        auto shortcuts = vbox({
            text("  Keyboard Shortcuts:") | bold,
            text(""),
            text("  Up/Down     Navigate menu"),
            text("  Enter       Select instrument"),
            text("  Tab         Next instrument"),
            text("  q           Quit"),
        });

        return vbox({
            logo,
            text(""),
            window(text(" Devices "), vbox(deviceRows)),
            window(text(" Connected Device "), vbox(infoRows)),
            hbox({
                window(text(" Instruments "), instruments) | flex,
                window(text(" Shortcuts "), shortcuts),
            }),
        });
    });
}

} // namespace diligent::ui
