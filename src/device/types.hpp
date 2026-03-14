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

// Power supply channel status
struct SupplyChannelStatus {
    std::string name;
    std::string label;
    double voltage_set = 0.0;
    double voltage_actual = 0.0;
    double current_actual = 0.0;
};

} // namespace digilentui
