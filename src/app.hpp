#pragma once

#include "device/device.hpp"
#include "instruments/oscilloscope.hpp"
#include "instruments/wavegen.hpp"
#include "instruments/logic.hpp"
#include "instruments/pattern.hpp"
#include "instruments/supplies.hpp"
#include "instruments/dmm.hpp"
#include "instruments/static_io.hpp"
#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <memory>
#include <string>

namespace digilentui {

class App {
public:
    App();
    ~App();

    ftxui::Component createUI();
    ftxui::ScreenInteractive& screen() { return screen_; }

    DeviceManager& device() { return device_; }
    bool connectDevice(int index = 0);
    void disconnectDevice();

    // Instruments — created after device connection
    Oscilloscope*       scope()    { return scope_.get(); }
    WaveformGenerator*  wavegen()  { return wavegen_.get(); }
    LogicAnalyzer*      logic()    { return logic_.get(); }
    PatternGenerator*   pattern()  { return pattern_.get(); }
    PowerSupply*        supplies() { return supplies_.get(); }
    Dmm*                dmm()      { return dmm_.get(); }
    StaticIO*           staticIO() { return staticIO_.get(); }

    std::string statusMessage;

private:
    void createInstruments();
    void destroyInstruments();

    ftxui::ScreenInteractive screen_ = ftxui::ScreenInteractive::Fullscreen();
    DeviceManager device_;

    std::unique_ptr<Oscilloscope> scope_;
    std::unique_ptr<WaveformGenerator> wavegen_;
    std::unique_ptr<LogicAnalyzer> logic_;
    std::unique_ptr<PatternGenerator> pattern_;
    std::unique_ptr<PowerSupply> supplies_;
    std::unique_ptr<Dmm> dmm_;
    std::unique_ptr<StaticIO> staticIO_;

    int selectedTab_ = 0;
    std::vector<std::string> tabNames_ = {
        "Dashboard", "Oscilloscope", "Wavegen", "Logic",
        "Pattern", "Supplies", "DMM", "Static I/O"
    };
};

} // namespace digilentui
