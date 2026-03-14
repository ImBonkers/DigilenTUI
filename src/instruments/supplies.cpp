#include "instruments/supplies.hpp"

namespace digilentui {

PowerSupply::PowerSupply(DeviceManager& dev) : dev_(dev) {
    if (dev_.isOpen()) {
        FDwfAnalogIOChannelCount(dev_.handle(), &channelCount_);
        status_.resize(channelCount_);

        for (int i = 0; i < channelCount_; ++i) {
            char name[32] = {}, label[16] = {};
            FDwfAnalogIOChannelName(dev_.handle(), i, name, label);
            status_[i].name = name;
            status_[i].label = label;
        }
    }
}

PowerSupply::~PowerSupply() {
    if (dev_.isOpen()) {
        enable(false);
    }
}

void PowerSupply::enable(bool on) {
    if (!dev_.isOpen()) return;
    enabled_ = on;
    FDwfAnalogIOEnableSet(dev_.handle(), on ? TRUE : FALSE);
    FDwfAnalogIOConfigure(dev_.handle());
}

void PowerSupply::setVoltage(int channel, double voltage) {
    if (channel < 0 || channel >= channelCount_ || !dev_.isOpen()) return;
    // Node 0 is typically voltage
    FDwfAnalogIOChannelNodeSet(dev_.handle(), channel, 0, voltage);
    FDwfAnalogIOConfigure(dev_.handle());
    status_[channel].voltage_set = voltage;
}

double PowerSupply::getVoltage(int channel) const {
    if (channel < 0 || channel >= channelCount_) return 0;
    return status_[channel].voltage_set;
}

double PowerSupply::readActualVoltage(int channel) {
    if (channel < 0 || channel >= channelCount_ || !dev_.isOpen()) return 0;
    FDwfAnalogIOStatus(dev_.handle());
    double v = 0;
    FDwfAnalogIOChannelNodeStatus(dev_.handle(), channel, 0, &v);
    return v;
}

double PowerSupply::readActualCurrent(int channel) {
    if (channel < 0 || channel >= channelCount_ || !dev_.isOpen()) return 0;
    FDwfAnalogIOStatus(dev_.handle());
    double i = 0;
    FDwfAnalogIOChannelNodeStatus(dev_.handle(), channel, 1, &i);
    return i;
}

void PowerSupply::refresh() {
    if (!dev_.isOpen()) return;
    FDwfAnalogIOStatus(dev_.handle());

    BOOL en = FALSE;
    FDwfAnalogIOEnableGet(dev_.handle(), &en);
    enabled_ = (en != FALSE);

    for (int i = 0; i < channelCount_; ++i) {
        FDwfAnalogIOChannelNodeGet(dev_.handle(), i, 0, &status_[i].voltage_set);
        FDwfAnalogIOChannelNodeStatus(dev_.handle(), i, 0, &status_[i].voltage_actual);
        FDwfAnalogIOChannelNodeStatus(dev_.handle(), i, 1, &status_[i].current_actual);
    }
}

} // namespace digilentui
