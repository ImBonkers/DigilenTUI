#pragma once

#include <string>
#include <vector>

namespace digilentui {

// Trigger slope/edge
enum class TriggerSlope { Rise, Fall, Either };

// Trigger source
enum class TriggerSource { None, AnalogIn, External };

// Waveform shape for the generator
enum class WaveShape { DC, Sine, Square, Triangle, RampUp, RampDown, Noise };

// Acquisition mode
enum class AcqMode { Single, ScanShift, ScanScreen, Record };

// Instrument state
enum class InstrumentState { Ready, Config, Prefill, Armed, Wait, Triggered, Done, Running, Unknown };

// Device info gathered during enumeration
struct DeviceInfo {
    int         index = -1;
    std::string name;
    std::string serial;
    int         deviceId = 0;
    int         deviceRevision = 0;
    bool        isOpen = false;
};

// Oscilloscope measurement results
struct ScopeMeasurements {
    double vpp   = 0.0;
    double vmin   = 0.0;
    double vmax   = 0.0;
    double vavg   = 0.0;
    double vrms   = 0.0;
    double freq   = 0.0;
};

// Which AnalogIO nodes a supply rail exposes, and their limits.
// Discovered at runtime — node indices are not the same on every device.
struct SupplyCaps {
    int    enableNode  = -1;
    int    voltageNode = -1;
    int    currentNode = -1;
    double voltageMin  = 0.0;
    double voltageMax  = 0.0;
    double currentMin  = 0.0;
    double currentMax  = 0.0;
    bool   voltageReadback = false; // voltage node reports a measured value
    bool   currentReadback = false; // current node reports a measured value
};

// Power supply channel status
struct SupplyChannelStatus {
    std::string name;
    std::string label;
    bool   enabled = false;
    double voltage_set = 0.0;
    double voltage_actual = 0.0;
    double current_limit = 0.0;
    double current_actual = 0.0;
};

// Read-only housekeeping rails (USB/AUX input, temperature).
// On the AD3 this is the only place current draw can actually be measured.
struct SystemMonitor {
    bool   valid = false;
    double vusb = 0.0, iusb = 0.0;
    double vaux = 0.0, iaux = 0.0;
    double tempC = 0.0;
};

} // namespace digilentui
