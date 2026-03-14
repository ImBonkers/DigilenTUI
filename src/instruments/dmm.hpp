#pragma once

#include "device/device.hpp"
#include "device/types.hpp"
#include <atomic>
#include <functional>
#include <mutex>
#include <thread>

namespace digilentui {

struct DmmReadings {
    double dcVoltage = 0.0;
    double acVoltage = 0.0;
    double vpp = 0.0;
    double vmin = 0.0;
    double vmax = 0.0;
    double frequency = 0.0;
};

class Dmm {
public:
    explicit Dmm(DeviceManager& dev);
    ~Dmm();

    DmmReadings measure();  // Single-shot

    void startContinuous();
    void stopContinuous();
    bool isRunning() const { return running_; }

    DmmReadings getReadings();
    void setOnDataReady(std::function<void()> cb) { onDataReady_ = cb; }

private:
    void measureLoop();

    DeviceManager& dev_;
    std::atomic<bool> running_{false};
    std::thread thread_;
    std::mutex dataMutex_;
    DmmReadings readings_;
    std::function<void()> onDataReady_;
};

} // namespace digilentui
