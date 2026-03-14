#pragma once

#include "device/device.hpp"
#include "device/types.hpp"
#include <vector>

namespace digilentui {

struct PatternChannelConfig {
    bool enabled = false;
    double frequency = 1000.0;
    double dutyCycle = 50.0;
};

class PatternGenerator {
public:
    explicit PatternGenerator(DeviceManager& dev);
    ~PatternGenerator();

    void configure(int channel, const PatternChannelConfig& cfg);
    const PatternChannelConfig& channelConfig(int ch) const { return config_[ch]; }

    void start();
    void stop();
    void reset();

    int channelCount() const { return channelCount_; }

private:
    DeviceManager& dev_;
    int channelCount_ = 16;
    std::vector<PatternChannelConfig> config_;
};

} // namespace digilentui
