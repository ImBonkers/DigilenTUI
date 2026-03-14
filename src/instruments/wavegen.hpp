#pragma once

#include "device/device.hpp"
#include "device/types.hpp"

namespace digilentui {

struct WavegenChannelConfig {
    bool enabled = false;
    WaveShape shape = WaveShape::Sine;
    double frequency = 1000.0;
    double amplitude = 1.0;
    double offset = 0.0;
    double symmetry = 50.0;  // duty cycle for square
};

class WaveformGenerator {
public:
    explicit WaveformGenerator(DeviceManager& dev);
    ~WaveformGenerator();

    void configure(int channel, const WavegenChannelConfig& cfg);
    const WavegenChannelConfig& channelConfig(int ch) const { return config_[ch]; }

    void enable(int channel, bool on);
    void reset(int channel);
    void resetAll();

    int channelCount() const { return channelCount_; }

private:
    FUNC toFunc(WaveShape s) const;

    DeviceManager& dev_;
    int channelCount_ = 2;
    WavegenChannelConfig config_[2];
};

} // namespace digilentui
