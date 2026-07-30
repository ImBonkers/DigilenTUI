#pragma once

#include "device/device.hpp"
#include "device/types.hpp"
#include <vector>

namespace digilentui {

// Programmable supplies (V+/V-) via the AnalogIO subsystem.
//
// Node indices are NOT fixed by the API: each AnalogIO channel advertises its
// own nodes, and their meaning comes from FDwfAnalogIOChannelNodeInfo. On the
// AD3 the supply rails happen to be 0=Enable, 1=Voltage, 2=Current, but that
// layout differs across devices, so we discover it instead of hardcoding it.
//
// Values are staged locally and pushed by apply(), which ends in a single
// FDwfAnalogIOConfigure — required because the device is opened with
// auto-configure disabled (see DeviceManager::open).
class PowerSupply {
public:
    explicit PowerSupply(DeviceManager& dev);
    ~PowerSupply();

    // --- Topology ---
    int channelCount() const { return static_cast<int>(caps_.size()); }
    const SupplyCaps& caps(int channel) const;
    bool hasPowerLimit() const { return powerChannel_ >= 0; }
    double powerLimitMin() const { return powerMin_; }
    double powerLimitMax() const { return powerMax_; }

    // --- Master output switch ---
    void enable(bool on);
    bool isEnabled() const { return enabled_; }

    // --- Per-rail settings (staged; call apply() to push) ---
    void setChannelEnabled(int channel, bool on);
    bool channelEnabled(int channel) const;

    void setVoltage(int channel, double voltage);
    double getVoltage(int channel) const;

    void setCurrentLimit(int channel, double amps);
    double getCurrentLimit(int channel) const;

    void setPowerLimit(double watts);
    double getPowerLimit() const { return powerLimit_; }

    // Push all staged values to the device.
    void apply();

    // --- Readback ---
    void refresh();
    std::vector<SupplyChannelStatus> getStatus() const { return status_; }
    SystemMonitor systemMonitor() const { return monitor_; }

    double readActualVoltage(int channel);
    double readActualCurrent(int channel);

private:
    void discoverTopology();
    bool validChannel(int channel) const;

    // What we intend to push, kept separate from what the device reports so a
    // refresh() can never silently discard a staged change.
    struct Setpoint {
        bool   enabled = false;
        double voltage = 0.0;
        double currentLimit = 0.0;
    };

    DeviceManager& dev_;
    bool enabled_ = false;

    // Supply rails. index_[i] maps our channel i to the device's AnalogIO
    // channel index (they coincide on the AD3, but need not in general).
    std::vector<int>                 index_;
    std::vector<SupplyCaps>          caps_;
    std::vector<Setpoint>            desired_;
    std::vector<SupplyChannelStatus> status_;

    // Total power limit — a separate AnalogIO channel on the AD3.
    int    powerChannel_ = -1;
    int    powerNode_    = -1;
    double powerMin_     = 0.0;
    double powerMax_     = 0.0;
    double powerLimit_   = 0.0;

    // System Monitor channel and the nodes we read from it.
    int monitorChannel_ = -1;
    int nodeVusb_ = -1, nodeIusb_ = -1;
    int nodeVaux_ = -1, nodeIaux_ = -1;
    int nodeTemp_ = -1;

    SystemMonitor monitor_;
};

} // namespace digilentui
