#include "instruments/dmm.hpp"
#include <chrono>
#include <cmath>
#include <thread>
#include <vector>
#include <algorithm>
#include <numeric>

namespace digilentui {

Dmm::Dmm(DeviceManager& dev) : dev_(dev) {}

Dmm::~Dmm() {
    stopContinuous();
}

DmmReadings Dmm::measure() {
    DmmReadings r;
    if (!dev_.isOpen()) return r;

    HDWF h = dev_.handle();

    FDwfAnalogInChannelEnableSet(h, 0, TRUE);
    FDwfAnalogInChannelRangeSet(h, 0, 50.0); // Wide range for unknown signal
    FDwfAnalogInAcquisitionModeSet(h, acqmodeSingle);
    FDwfAnalogInFrequencySet(h, 1e6);
    FDwfAnalogInBufferSizeSet(h, 4096);
    FDwfAnalogInTriggerSourceSet(h, trigsrcNone);
    FDwfAnalogInConfigure(h, TRUE, TRUE);

    // Wait for acquisition
    DwfState sts = DwfStateReady;
    int timeout_ms = 0;
    while (timeout_ms < 1000) {
        FDwfAnalogInStatus(h, TRUE, &sts);
        if (sts == DwfStateDone) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        ++timeout_ms;
    }

    int validSamples = 0;
    FDwfAnalogInStatusSamplesValid(h, &validSamples);
    if (validSamples <= 0) return r;

    std::vector<double> data(validSamples);
    FDwfAnalogInStatusData(h, 0, data.data(), validSamples);

    // Compute all readings from one buffer
    r.vmin = *std::min_element(data.begin(), data.end());
    r.vmax = *std::max_element(data.begin(), data.end());
    r.vpp = r.vmax - r.vmin;
    r.dcVoltage = std::accumulate(data.begin(), data.end(), 0.0) / validSamples;

    double sumSq = 0.0;
    for (double v : data) {
        double ac = v - r.dcVoltage;
        sumSq += ac * ac;
    }
    r.acVoltage = std::sqrt(sumSq / validSamples);

    // Frequency via zero-crossing
    int crossings = 0;
    for (int i = 1; i < validSamples; ++i) {
        if ((data[i - 1] < r.dcVoltage && data[i] >= r.dcVoltage) ||
            (data[i - 1] >= r.dcVoltage && data[i] < r.dcVoltage)) {
            ++crossings;
        }
    }
    if (crossings >= 2) {
        r.frequency = (crossings / 2.0) * 1e6 / validSamples;
    }

    return r;
}

void Dmm::startContinuous() {
    if (running_ || !dev_.isOpen()) return;
    running_ = true;
    thread_ = std::thread(&Dmm::measureLoop, this);
}

void Dmm::stopContinuous() {
    running_ = false;
    if (thread_.joinable()) thread_.join();
}

DmmReadings Dmm::getReadings() {
    std::lock_guard<std::mutex> lock(dataMutex_);
    return readings_;
}

void Dmm::measureLoop() {
    while (running_) {
        auto r = measure();
        {
            std::lock_guard<std::mutex> lock(dataMutex_);
            readings_ = r;
        }
        if (onDataReady_) onDataReady_();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

} // namespace digilentui
