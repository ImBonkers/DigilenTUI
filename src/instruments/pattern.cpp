#include "instruments/pattern.hpp"

namespace digilentui {

PatternGenerator::PatternGenerator(DeviceManager& dev)
    : dev_(dev), config_(16) {
    if (dev_.isOpen()) {
        FDwfDigitalOutCount(dev_.handle(), &channelCount_);
        config_.resize(channelCount_);
    }
}

PatternGenerator::~PatternGenerator() {
    reset();
}

void PatternGenerator::configure(int channel, const PatternChannelConfig& cfg) {
    if (channel < 0 || channel >= channelCount_ || !dev_.isOpen()) return;
    config_[channel] = cfg;

    HDWF h = dev_.handle();
    double internalClock = 0;
    FDwfDigitalOutInternalClockInfo(h, &internalClock);

    FDwfDigitalOutEnableSet(h, channel, cfg.enabled ? TRUE : FALSE);

    if (cfg.frequency > 0 && internalClock > 0) {
        unsigned int divider = static_cast<unsigned int>(internalClock / cfg.frequency / 2.0);
        if (divider < 1) divider = 1;
        FDwfDigitalOutDividerSet(h, channel, divider);

        // Duty cycle via high/low counter
        unsigned int total = static_cast<unsigned int>(internalClock / cfg.frequency);
        unsigned int high = static_cast<unsigned int>(total * cfg.dutyCycle / 100.0);
        unsigned int low = total - high;
        if (high < 1) high = 1;
        if (low < 1) low = 1;
        FDwfDigitalOutCounterSet(h, channel, low, high);
    }
}

void PatternGenerator::start() {
    if (!dev_.isOpen()) return;
    FDwfDigitalOutConfigure(dev_.handle(), TRUE);
}

void PatternGenerator::stop() {
    if (!dev_.isOpen()) return;
    FDwfDigitalOutConfigure(dev_.handle(), FALSE);
}

void PatternGenerator::reset() {
    if (!dev_.isOpen()) return;
    FDwfDigitalOutReset(dev_.handle());
    for (auto& c : config_) c = {};
}

} // namespace digilentui
