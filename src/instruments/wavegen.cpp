#include "instruments/wavegen.hpp"

namespace digilentui {

WaveformGenerator::WaveformGenerator(DeviceManager& dev) : dev_(dev) {
    if (dev_.isOpen()) {
        FDwfAnalogOutCount(dev_.handle(), &channelCount_);
        if (channelCount_ > 2) channelCount_ = 2;
    }
}

WaveformGenerator::~WaveformGenerator() {
    resetAll();
}

FUNC WaveformGenerator::toFunc(WaveShape s) const {
    switch (s) {
        case WaveShape::DC:       return funcDC;
        case WaveShape::Sine:     return funcSine;
        case WaveShape::Square:   return funcSquare;
        case WaveShape::Triangle: return funcTriangle;
        case WaveShape::RampUp:   return funcRampUp;
        case WaveShape::RampDown: return funcRampDown;
        case WaveShape::Noise:    return funcNoise;
    }
    return funcSine;
}

void WaveformGenerator::configure(int channel, const WavegenChannelConfig& cfg) {
    if (channel < 0 || channel >= channelCount_ || !dev_.isOpen()) return;
    config_[channel] = cfg;

    HDWF h = dev_.handle();
    FDwfAnalogOutNodeEnableSet(h, channel, AnalogOutNodeCarrier, cfg.enabled ? TRUE : FALSE);
    FDwfAnalogOutNodeFunctionSet(h, channel, AnalogOutNodeCarrier, toFunc(cfg.shape));
    FDwfAnalogOutNodeFrequencySet(h, channel, AnalogOutNodeCarrier, cfg.frequency);
    FDwfAnalogOutNodeAmplitudeSet(h, channel, AnalogOutNodeCarrier, cfg.amplitude);
    FDwfAnalogOutNodeOffsetSet(h, channel, AnalogOutNodeCarrier, cfg.offset);
    FDwfAnalogOutNodeSymmetrySet(h, channel, AnalogOutNodeCarrier, cfg.symmetry);
}

void WaveformGenerator::enable(int channel, bool on) {
    if (channel < 0 || channel >= channelCount_ || !dev_.isOpen()) return;
    config_[channel].enabled = on;
    FDwfAnalogOutConfigure(dev_.handle(), channel, on ? TRUE : FALSE);
}

void WaveformGenerator::reset(int channel) {
    if (channel < 0 || channel >= channelCount_ || !dev_.isOpen()) return;
    FDwfAnalogOutReset(dev_.handle(), channel);
    config_[channel] = {};
}

void WaveformGenerator::resetAll() {
    for (int i = 0; i < channelCount_; ++i) reset(i);
}

} // namespace digilentui
