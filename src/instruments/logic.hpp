#pragma once

#include "device/device.hpp"
#include "device/types.hpp"
#include <atomic>
#include <cstdint>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

namespace digilentui {

struct LogicConfig {
    double sampleRate = 1e6;
    int    bufferSize = 16384;
    int    channelCount = 16;
};

class LogicAnalyzer {
public:
    explicit LogicAnalyzer(DeviceManager& dev);
    ~LogicAnalyzer();

    void configure(const LogicConfig& cfg);
    const LogicConfig& config() const { return config_; }

    void startCapture();
    void stopCapture();
    bool isRunning() const { return running_; }

    using Buffer = std::vector<uint16_t>;
    void getData(Buffer& data);

    void setOnDataReady(std::function<void()> cb) { onDataReady_ = cb; }

private:
    void captureLoop();

    DeviceManager& dev_;
    LogicConfig config_;
    std::atomic<bool> running_{false};
    std::thread thread_;

    std::mutex dataMutex_;
    Buffer data_;
    std::function<void()> onDataReady_;
};

} // namespace digilentui
