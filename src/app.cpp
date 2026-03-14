#include "app.hpp"
#include "ui/dashboard.hpp"
#include "ui/scope_view.hpp"
#include "ui/wavegen_view.hpp"
#include "ui/logic_view.hpp"
#include "ui/pattern_view.hpp"
#include "ui/supplies_view.hpp"
#include "ui/dmm_view.hpp"
#include "ui/static_io_view.hpp"
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>

namespace digilentui {

App::App() {
    device_.enumerate();
    if (!device_.devices().empty()) {
        connectDevice(0);
    }
}

App::~App() {
    destroyInstruments();
    disconnectDevice();
}

bool App::connectDevice(int index) {
    destroyInstruments();
    if (device_.open(index)) {
        createInstruments();
        statusMessage = "Connected: " + device_.currentDevice().name;
        return true;
    }
    statusMessage = "Failed to open device: " + device_.lastError();
    return false;
}

void App::disconnectDevice() {
    destroyInstruments();
    device_.close();
    statusMessage = "Disconnected";
}

void App::createInstruments() {
    scope_    = std::make_unique<Oscilloscope>(device_);
    wavegen_  = std::make_unique<WaveformGenerator>(device_);
    logic_    = std::make_unique<LogicAnalyzer>(device_);
    pattern_  = std::make_unique<PatternGenerator>(device_);
    supplies_ = std::make_unique<PowerSupply>(device_);
    dmm_      = std::make_unique<Dmm>(device_);
    staticIO_ = std::make_unique<StaticIO>(device_);
}

void App::destroyInstruments() {
    if (scope_) scope_->stopAcquisition();
    if (logic_) logic_->stopCapture();
    if (dmm_) dmm_->stopContinuous();

    scope_.reset();
    wavegen_.reset();
    logic_.reset();
    pattern_.reset();
    supplies_.reset();
    dmm_.reset();
    staticIO_.reset();
}

ftxui::Component App::createUI() {
    using namespace ftxui;

    auto menuOpt = MenuOption::Vertical();
    menuOpt.entries_option.transform = [this](EntryState es) {
        // Color active instruments green
        auto label = text(es.label);
        bool active = false;
        if (es.label == "Oscilloscope" && scope_ && scope_->isRunning()) active = true;
        if (es.label == "Wavegen" && wavegen_) {
            if (wavegen_->channelConfig(0).enabled || wavegen_->channelConfig(1).enabled)
                active = true;
        }
        if (es.label == "Logic" && logic_ && logic_->isRunning()) active = true;
        if (es.label == "Supplies" && supplies_ && supplies_->isEnabled()) active = true;
        if (es.label == "DMM" && dmm_ && dmm_->isRunning()) active = true;

        if (active) label = label | color(Color::Green) | bold;
        if (es.focused) label = label | inverted;
        return label;
    };
    auto menu = Menu(&tabNames_, &selectedTab_, menuOpt);

    auto dashboardView  = ui::createDashboard(*this);
    auto scopeView      = ui::createScopeView(*this);
    auto wavegenView    = ui::createWavegenView(*this);
    auto logicView      = ui::createLogicView(*this);
    auto patternView    = ui::createPatternView(*this);
    auto suppliesView   = ui::createSuppliesView(*this);
    auto dmmView        = ui::createDmmView(*this);
    auto staticIOView   = ui::createStaticIOView(*this);

    auto tabContent = Container::Tab({
        dashboardView,
        scopeView,
        wavegenView,
        logicView,
        patternView,
        suppliesView,
        dmmView,
        staticIOView,
    }, &selectedTab_);

    auto main = Container::Horizontal({
        menu,
        tabContent,
    });

    auto renderer = Renderer(main, [=, this] {
        auto menuElement = menu->Render() | vscroll_indicator | frame |
                           size(WIDTH, EQUAL, 16) | border;

        auto content = tabContent->Render() | flex | border;

        auto statusBar = hbox({
            text(" DigilenTUI") | bold | color(Color::Cyan),
            text(" | "),
            text(device_.isOpen()
                ? device_.currentDevice().name + " [" + device_.currentDevice().serial + "]"
                : "No device") | color(device_.isOpen() ? Color::Green : Color::Red),
            filler(),
            text(statusMessage + " ") | dim,
        }) | color(Color::White);

        return vbox({
            hbox({menuElement, content}) | flex,
            separator(),
            statusBar,
        });
    });

    // Catch 'q' to quit
    return CatchEvent(renderer, [this](Event event) {
        if (event == Event::Character('q')) {
            screen_.Exit();
            return true;
        }
        return false;
    });
}

} // namespace digilentui
