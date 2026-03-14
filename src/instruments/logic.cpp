#include "instruments/logic.hpp"

namespace digilentui {

LogicAnalyzer::LogicAnalyzer(DeviceManager& dev) : dev_(dev) {}

LogicAnalyzer::~LogicAnalyzer() {
    stopCapture();
}

void LogicAnalyzer::configure(const LogicConfig& cfg) {
    config_ = cfg;
    if (!dev_.isOpen()) return;

    HDWF h = dev_.handle();
    double internalClock = 0;
    FDwfDigitalInInternalClockInfo(h, &internalClock);

    unsigned int divider = 1;
    if (cfg.sampleRate > 0 && internalClock > 0) {
        divider = static_cast<unsigned int>(internalClock / cfg.sampleRate);
        if (divider < 1) divider = 1;
    }

    FDwfDigitalInDividerSet(h, divider);
    FDwfDigitalInSampleFormatSet(h, 16); // 16-bit samples
    FDwfDigitalInBufferSizeSet(h, cfg.bufferSize);
    FDwfDigitalInAcquisitionModeSet(h, acqmodeSingle);
    FDwfDigitalInTriggerSourceSet(h, trigsrcNone);
}

void LogicAnalyzer::startCapture() {
    if (running_ || !dev_.isOpen()) return;
    running_ = true;
    thread_ = std::thread(&LogicAnalyzer::captureLoop, this);
}

void LogicAnalyzer::stopCapture() {
    running_ = false;
    if (thread_.joinable()) thread_.join();
}

void LogicAnalyzer::getData(Buffer& data) {
    std::lock_guard<std::mutex> lock(dataMutex_);
    data = data_;
}

void LogicAnalyzer::captureLoop() {
    HDWF h = dev_.handle();

    while (running_) {
        FDwfDigitalInConfigure(h, FALSE, TRUE);

        DwfState sts = DwfStateReady;
        int timeout_ms = 0;
        while (running_) {
            FDwfDigitalInStatus(h, TRUE, &sts);
            if (sts == DwfStateDone) break;
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            if (++timeout_ms > 2000) break;
        }
        if (!running_) break;

        int validSamples = 0;
        FDwfDigitalInStatusSamplesValid(h, &validSamples);
        if (validSamples <= 0) validSamples = config_.bufferSize;

        Buffer buf(validSamples);
        FDwfDigitalInStatusData(h, buf.data(), validSamples * 2);

        {
            std::lock_guard<std::mutex> lock(dataMutex_);
            data_ = std::move(buf);
        }

        if (onDataReady_) onDataReady_();

        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}

} // namespace digilentui
