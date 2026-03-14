#pragma once

#include "device/device.hpp"
#include "device/types.hpp"
#include <atomic>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

namespace digilentui {

struct ScopeConfig {
    double sampleRate = 1e6;
    int    bufferSize = 4096;
    int    triggerChannel = 0;
    double triggerLevel = 0.0;
    TriggerSlope triggerSlope = TriggerSlope::Rise;
    TriggerSource triggerSource = TriggerSource::AnalogIn;
    double triggerHoldOff = 0.0;
    double autoTriggerTimeout = 0.001; // 1ms — near-instant auto-trigger fallback
    double channelRange[2] = {5.0, 5.0};
    double channelOffset[2] = {0.0, 0.0};
    bool   channelEnabled[2] = {true, true};
};

class Oscilloscope {
public:
    explicit Oscilloscope(DeviceManager& dev);
    ~Oscilloscope();

    void configure(const ScopeConfig& cfg);
    void reconfigure(const ScopeConfig& cfg); // Thread-safe: applies on next acquisition cycle
    const ScopeConfig& config() const { return config_; }

    void startAcquisition();
    void stopAcquisition();
    bool isRunning() const { return running_; }

    // Thread-safe access to captured data
    using Buffer = std::vector<double>;
    void getData(Buffer& ch1, Buffer& ch2);
    ScopeMeasurements getMeasurements(int channel);

    // Callback when new data is available
    void setOnDataReady(std::function<void()> cb) { onDataReady_ = cb; }

private:
    void acquisitionLoop();
    void applySettings(HDWF h);
    ScopeMeasurements computeMeasurements(const Buffer& data, double sampleRate);

    DeviceManager& dev_;
    ScopeConfig config_;
    std::atomic<bool> running_{false};
    std::atomic<bool> needsReconfigure_{false};
    std::mutex configMutex_;
    ScopeConfig pendingConfig_;
    std::thread thread_;

    std::mutex dataMutex_;
    Buffer ch1Data_, ch2Data_;
    std::function<void()> onDataReady_;
};

} // namespace digilentui
