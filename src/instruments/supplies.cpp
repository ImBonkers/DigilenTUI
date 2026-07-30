#include "instruments/supplies.hpp"
#include <algorithm>
#include <cstring>

namespace digilentui {

namespace {

// A node is settable if it advertises a non-degenerate set range.
bool isSettable(HDWF h, int ch, int node) {
    double lo = 0, hi = 0;
    int steps = 0;
    if (!FDwfAnalogIOChannelNodeSetInfo(h, ch, node, &lo, &hi, &steps)) return false;
    return steps > 0 && hi > lo;
}

// Likewise for the status (measurement) side of a node. The AD3 exposes a
// Current node on each rail that accepts a limit but reports nothing back,
// so these two capabilities have to be probed separately.
bool isReadable(HDWF h, int ch, int node) {
    double lo = 0, hi = 0;
    int steps = 0;
    if (!FDwfAnalogIOChannelNodeStatusInfo(h, ch, node, &lo, &hi, &steps)) return false;
    return steps > 0 && hi > lo;
}

bool nameIs(const char* name, const char* want) {
    return std::strcmp(name, want) == 0;
}

double clampRange(double v, double lo, double hi) {
    if (hi <= lo) return v; // range unknown — leave the value alone
    return std::clamp(v, lo, hi);
}

} // namespace

PowerSupply::PowerSupply(DeviceManager& dev) : dev_(dev) {
    if (!dev_.isOpen()) return;

    discoverTopology();
    refresh();

    // Seed the setpoints from whatever the device already holds. A device that
    // has never been configured reports 0 V / 0 A, which is below the rail
    // minimum and would bring the rail up dead, so fall back to full scale.
    desired_.resize(caps_.size());
    for (size_t i = 0; i < caps_.size(); ++i) {
        const auto& c = caps_[i];
        auto&       d = desired_[i];
        const auto& st = status_[i];

        d.enabled = st.enabled;
        d.voltage = (st.voltage_set >= c.voltageMin && st.voltage_set <= c.voltageMax)
                        ? st.voltage_set
                        : (c.voltageMax > 0.0 ? c.voltageMax : c.voltageMin);
        d.currentLimit = st.current_limit > 0.0 ? st.current_limit : c.currentMax;
    }
}

PowerSupply::~PowerSupply() {
    if (dev_.isOpen()) {
        enable(false);
    }
}

void PowerSupply::discoverTopology() {
    HDWF h = dev_.handle();

    int channels = 0;
    if (!FDwfAnalogIOChannelCount(h, &channels)) return;

    for (int ch = 0; ch < channels; ++ch) {
        int nodes = 0;
        if (!FDwfAnalogIOChannelInfo(h, ch, &nodes)) continue;

        char chName[32] = {}, chLabel[16] = {};
        FDwfAnalogIOChannelName(h, ch, chName, chLabel);

        SupplyCaps caps;
        int powerNode = -1;
        int steps = 0;

        for (int n = 0; n < nodes; ++n) {
            ANALOGIO type = 0;
            if (!FDwfAnalogIOChannelNodeInfo(h, ch, n, &type)) continue;

            char nodeName[32] = {}, nodeUnits[16] = {};
            FDwfAnalogIOChannelNodeName(h, ch, n, nodeName, nodeUnits);

            const bool settable = isSettable(h, ch, n);
            const bool readable = isReadable(h, ch, n);

            switch (type) {
                case analogioEnable:
                    if (settable && caps.enableNode < 0) caps.enableNode = n;
                    break;

                case analogioVoltage:
                    if (settable && caps.voltageNode < 0) {
                        caps.voltageNode = n;
                        FDwfAnalogIOChannelNodeSetInfo(h, ch, n, &caps.voltageMin,
                                                       &caps.voltageMax, &steps);
                        caps.voltageReadback = readable;
                    }
                    break;

                case analogioCurrent:
                    if (settable && caps.currentNode < 0) {
                        caps.currentNode = n;
                        FDwfAnalogIOChannelNodeSetInfo(h, ch, n, &caps.currentMin,
                                                       &caps.currentMax, &steps);
                        caps.currentReadback = readable;
                    }
                    break;

                case analogioPower:
                    if (settable && powerNode < 0) powerNode = n;
                    break;

                default:
                    break;
            }

            // The System Monitor rails are matched by name: the SDK reports
            // VCC1/VCC2 as analogioCurrent even though their units are volts,
            // so the type field can't be trusted on that channel.
            if (readable && !settable) {
                if      (nameIs(nodeName, "VUSB")) { monitorChannel_ = ch; nodeVusb_ = n; }
                else if (nameIs(nodeName, "IUSB")) { monitorChannel_ = ch; nodeIusb_ = n; }
                else if (nameIs(nodeName, "VAUX")) { monitorChannel_ = ch; nodeVaux_ = n; }
                else if (nameIs(nodeName, "IAUX")) { monitorChannel_ = ch; nodeIaux_ = n; }
                else if (nameIs(nodeName, "Temp")) { monitorChannel_ = ch; nodeTemp_ = n; }
            }
        }

        // A programmable rail is one we can actually set a voltage on.
        if (caps.voltageNode >= 0) {
            index_.push_back(ch);
            caps_.push_back(caps);

            SupplyChannelStatus st;
            st.name  = chName;
            st.label = chLabel;
            status_.push_back(st);
        } else if (powerNode >= 0 && powerChannel_ < 0) {
            // Total power budget lives on its own channel (AD3: "Power Supply").
            powerChannel_ = ch;
            powerNode_    = powerNode;
            FDwfAnalogIOChannelNodeSetInfo(h, ch, powerNode, &powerMin_, &powerMax_, &steps);
            FDwfAnalogIOChannelNodeGet(h, ch, powerNode, &powerLimit_);
            // A fresh device reports a 0 W budget; start at full scale instead.
            if (powerLimit_ <= 0.0) powerLimit_ = powerMax_;
        }
    }
}

bool PowerSupply::validChannel(int channel) const {
    return channel >= 0 && channel < static_cast<int>(caps_.size());
}

const SupplyCaps& PowerSupply::caps(int channel) const {
    static const SupplyCaps kNone{};
    return validChannel(channel) ? caps_[channel] : kNone;
}

void PowerSupply::setChannelEnabled(int channel, bool on) {
    if (!validChannel(channel)) return;
    desired_[channel].enabled = on;
}

bool PowerSupply::channelEnabled(int channel) const {
    return validChannel(channel) ? desired_[channel].enabled : false;
}

void PowerSupply::setVoltage(int channel, double voltage) {
    if (!validChannel(channel)) return;
    const auto& c = caps_[channel];
    desired_[channel].voltage = clampRange(voltage, c.voltageMin, c.voltageMax);
}

double PowerSupply::getVoltage(int channel) const {
    return validChannel(channel) ? desired_[channel].voltage : 0.0;
}

void PowerSupply::setCurrentLimit(int channel, double amps) {
    if (!validChannel(channel)) return;
    const auto& c = caps_[channel];
    desired_[channel].currentLimit = clampRange(amps, c.currentMin, c.currentMax);
}

double PowerSupply::getCurrentLimit(int channel) const {
    return validChannel(channel) ? desired_[channel].currentLimit : 0.0;
}

void PowerSupply::setPowerLimit(double watts) {
    powerLimit_ = clampRange(watts, powerMin_, powerMax_);
}

void PowerSupply::enable(bool on) {
    enabled_ = on;
    apply();
}

void PowerSupply::apply() {
    if (!dev_.isOpen()) return;
    HDWF h = dev_.handle();

    for (size_t i = 0; i < caps_.size(); ++i) {
        const auto& c  = caps_[i];
        const auto& d  = desired_[i];
        const int   ch = index_[i];

        if (c.voltageNode >= 0)
            FDwfAnalogIOChannelNodeSet(h, ch, c.voltageNode, d.voltage);
        if (c.currentNode >= 0)
            FDwfAnalogIOChannelNodeSet(h, ch, c.currentNode, d.currentLimit);
        // Enable last: the rail should only come up once V and I are staged.
        if (c.enableNode >= 0)
            FDwfAnalogIOChannelNodeSet(h, ch, c.enableNode, d.enabled ? 1.0 : 0.0);
    }

    if (powerChannel_ >= 0 && powerNode_ >= 0)
        FDwfAnalogIOChannelNodeSet(h, powerChannel_, powerNode_, powerLimit_);

    FDwfAnalogIOEnableSet(h, enabled_ ? TRUE : FALSE);
    FDwfAnalogIOConfigure(h);
}

void PowerSupply::refresh() {
    if (!dev_.isOpen()) return;
    HDWF h = dev_.handle();
    FDwfAnalogIOStatus(h);

    BOOL master = FALSE;
    if (FDwfAnalogIOEnableGet(h, &master)) enabled_ = (master != FALSE);

    for (size_t i = 0; i < caps_.size(); ++i) {
        const auto& c  = caps_[i];
        auto&       st = status_[i];
        const int   ch = index_[i];

        double v = 0;
        if (c.enableNode >= 0 && FDwfAnalogIOChannelNodeGet(h, ch, c.enableNode, &v))
            st.enabled = (v != 0.0);
        if (c.voltageNode >= 0)
            FDwfAnalogIOChannelNodeGet(h, ch, c.voltageNode, &st.voltage_set);
        if (c.currentNode >= 0)
            FDwfAnalogIOChannelNodeGet(h, ch, c.currentNode, &st.current_limit);

        if (c.voltageReadback)
            FDwfAnalogIOChannelNodeStatus(h, ch, c.voltageNode, &st.voltage_actual);
        if (c.currentReadback)
            FDwfAnalogIOChannelNodeStatus(h, ch, c.currentNode, &st.current_actual);
    }

    // powerLimit_ is a setpoint, not a reading — refresh must not clobber it.

    if (monitorChannel_ >= 0) {
        monitor_.valid = true;
        auto read = [&](int node, double& out) {
            if (node >= 0) FDwfAnalogIOChannelNodeStatus(h, monitorChannel_, node, &out);
        };
        read(nodeVusb_, monitor_.vusb);
        read(nodeIusb_, monitor_.iusb);
        read(nodeVaux_, monitor_.vaux);
        read(nodeIaux_, monitor_.iaux);
        read(nodeTemp_, monitor_.tempC);
    }
}

double PowerSupply::readActualVoltage(int channel) {
    if (!validChannel(channel) || !dev_.isOpen()) return 0.0;
    const auto& c = caps_[channel];
    if (!c.voltageReadback) return 0.0;
    FDwfAnalogIOStatus(dev_.handle());
    double v = 0;
    FDwfAnalogIOChannelNodeStatus(dev_.handle(), index_[channel], c.voltageNode, &v);
    return v;
}

double PowerSupply::readActualCurrent(int channel) {
    if (!validChannel(channel) || !dev_.isOpen()) return 0.0;
    const auto& c = caps_[channel];
    if (!c.currentReadback) return 0.0;
    FDwfAnalogIOStatus(dev_.handle());
    double i = 0;
    FDwfAnalogIOChannelNodeStatus(dev_.handle(), index_[channel], c.currentNode, &i);
    return i;
}

} // namespace digilentui
