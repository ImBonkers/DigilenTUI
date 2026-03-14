#include "instruments/oscilloscope.hpp"
#include <algorithm>
#include <cmath>
#include <numeric>

namespace digilentui {

Oscilloscope::Oscilloscope(DeviceManager& dev) : dev_(dev) {}

Oscilloscope::~Oscilloscope() {
    stopAcquisition();
}

void Oscilloscope::applySettings(HDWF h) {
    const auto& cfg = config_;
    FDwfAnalogInFrequencySet(h, cfg.sampleRate);
    FDwfAnalogInBufferSizeSet(h, cfg.bufferSize);

    for (int ch = 0; ch < 2; ++ch) {
        FDwfAnalogInChannelEnableSet(h, ch, cfg.channelEnabled[ch] ? TRUE : FALSE);
        FDwfAnalogInChannelRangeSet(h, ch, cfg.channelRange[ch] * 2.0);
        FDwfAnalogInChannelOffsetSet(h, ch, cfg.channelOffset[ch]);
        FDwfAnalogInChannelFilterSet(h, ch, filterDecimate);
    }

    if (cfg.triggerSource == TriggerSource::None) {
        FDwfAnalogInTriggerSourceSet(h, trigsrcNone);
    } else if (cfg.triggerSource == TriggerSource::AnalogIn) {
        FDwfAnalogInTriggerSourceSet(h, trigsrcDetectorAnalogIn);
    } else {
        FDwfAnalogInTriggerSourceSet(h, trigsrcExternal1);
    }
    FDwfAnalogInTriggerTypeSet(h, DwfTriggerTypeEdge);
    FDwfAnalogInTriggerChannelSet(h, cfg.triggerChannel);
    FDwfAnalogInTriggerLevelSet(h, cfg.triggerLevel);

    DwfTriggerSlope slope = DwfTriggerSlopeRise;
    if (cfg.triggerSlope == TriggerSlope::Fall) slope = DwfTriggerSlopeFall;
    else if (cfg.triggerSlope == TriggerSlope::Either) slope = DwfTriggerSlopeEither;
    FDwfAnalogInTriggerConditionSet(h, slope);
    FDwfAnalogInTriggerHoldOffSet(h, cfg.triggerHoldOff);
    FDwfAnalogInTriggerAutoTimeoutSet(h, cfg.autoTriggerTimeout);
}

void Oscilloscope::configure(const ScopeConfig& cfg) {
    config_ = cfg;
    if (!dev_.isOpen()) return;
    applySettings(dev_.handle());
    FDwfAnalogInConfigure(dev_.handle(), TRUE, FALSE);
}

void Oscilloscope::reconfigure(const ScopeConfig& cfg) {
    std::lock_guard<std::mutex> lock(configMutex_);
    pendingConfig_ = cfg;
    needsReconfigure_ = true;
}

void Oscilloscope::startAcquisition() {
    if (running_ || !dev_.isOpen()) return;
    running_ = true;
    thread_ = std::thread(&Oscilloscope::acquisitionLoop, this);
}

void Oscilloscope::stopAcquisition() {
    running_ = false;
    if (thread_.joinable()) thread_.join();
}

void Oscilloscope::getData(Buffer& ch1, Buffer& ch2) {
    std::lock_guard<std::mutex> lock(dataMutex_);
    ch1 = ch1Data_;
    ch2 = ch2Data_;
}

ScopeMeasurements Oscilloscope::getMeasurements(int channel) {
    std::lock_guard<std::mutex> lock(dataMutex_);
    const auto& data = (channel == 0) ? ch1Data_ : ch2Data_;
    return computeMeasurements(data, config_.sampleRate);
}

void Oscilloscope::acquisitionLoop() {
    HDWF h = dev_.handle();

    // Apply configuration and start first acquisition
    FDwfAnalogInConfigure(h, TRUE, TRUE);

    while (running_) {

        // Poll for completion
        DwfState sts = DwfStateReady;
        int timeout_ms = 0;
        while (running_) {
            FDwfAnalogInStatus(h, TRUE, &sts);
            if (sts == DwfStateDone) break;
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            if (++timeout_ms > 2000) break; // 2s timeout
        }
        if (!running_) break;

        int validSamples = 0;
        FDwfAnalogInStatusSamplesValid(h, &validSamples);
        if (validSamples <= 0) validSamples = config_.bufferSize;

        Buffer ch1(validSamples), ch2(validSamples);
        FDwfAnalogInStatusData(h, 0, ch1.data(), validSamples);
        FDwfAnalogInStatusData(h, 1, ch2.data(), validSamples);

        {
            std::lock_guard<std::mutex> lock(dataMutex_);
            ch1Data_ = std::move(ch1);
            ch2Data_ = std::move(ch2);
        }

        if (onDataReady_) onDataReady_();

        // Start next acquisition, applying any pending config changes
        if (running_) {
            bool reconfig = needsReconfigure_.exchange(false);
            if (reconfig) {
                std::lock_guard<std::mutex> lock(configMutex_);
                config_ = pendingConfig_;
                applySettings(h);
                FDwfAnalogInConfigure(h, TRUE, TRUE);
            } else {
                FDwfAnalogInConfigure(h, FALSE, TRUE);
            }
        }
    }
}

ScopeMeasurements Oscilloscope::computeMeasurements(const Buffer& data, double sampleRate) {
    ScopeMeasurements m;
    if (data.empty()) return m;

    m.vmin = *std::min_element(data.begin(), data.end());
    m.vmax = *std::max_element(data.begin(), data.end());
    m.vpp = m.vmax - m.vmin;
    m.vavg = std::accumulate(data.begin(), data.end(), 0.0) / data.size();

    double sumSq = 0.0;
    for (double v : data) sumSq += v * v;
    m.vrms = std::sqrt(sumSq / data.size());

    // Simple zero-crossing frequency estimation
    int crossings = 0;
    for (size_t i = 1; i < data.size(); ++i) {
        if ((data[i - 1] < m.vavg && data[i] >= m.vavg) ||
            (data[i - 1] >= m.vavg && data[i] < m.vavg)) {
            ++crossings;
        }
    }
    if (crossings >= 2) {
        m.freq = (crossings / 2.0) * sampleRate / data.size();
    }

    return m;
}

} // namespace digilentui
