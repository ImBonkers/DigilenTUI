#pragma once

#include "types.hpp"
#include "device/dwf_compat.hpp"
#include <string>
#include <vector>

namespace digilentui {

class DeviceManager {
public:
    DeviceManager();
    ~DeviceManager();

    // Enumerate connected devices
    bool enumerate();
    const std::vector<DeviceInfo>& devices() const { return devices_; }

    // Open/close
    bool open(int index = 0);
    void close();
    bool isOpen() const { return hdwf_ != hdwfNone; }
    HDWF handle() const { return hdwf_; }

    // Info about currently opened device
    const DeviceInfo& currentDevice() const { return current_; }

    // Last error
    std::string lastError() const;

private:
    HDWF hdwf_ = hdwfNone;
    std::vector<DeviceInfo> devices_;
    DeviceInfo current_;
};

} // namespace digilentui
