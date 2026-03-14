#pragma once

#include "device/device.hpp"
#include "device/types.hpp"
#include <vector>

namespace digilentui {

class PowerSupply {
public:
    explicit PowerSupply(DeviceManager& dev);
    ~PowerSupply();

    void enable(bool on);
    bool isEnabled() const { return enabled_; }

    void setVoltage(int channel, double voltage);
    double getVoltage(int channel) const;
    double readActualVoltage(int channel);
    double readActualCurrent(int channel);

    int channelCount() const { return channelCount_; }

    void refresh(); // read status from device

    std::vector<SupplyChannelStatus> getStatus() const { return status_; }

private:
    DeviceManager& dev_;
    int channelCount_ = 2;
    bool enabled_ = false;
    std::vector<SupplyChannelStatus> status_;
};

} // namespace digilentui
