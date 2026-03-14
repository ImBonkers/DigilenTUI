#pragma once

#include "device/device.hpp"
#include <cstdint>

namespace digilentui {

class StaticIO {
public:
    explicit StaticIO(DeviceManager& dev);
    ~StaticIO();

    // Configure pin direction: bit=1 → output, bit=0 → input
    void setOutputEnable(uint32_t mask);
    uint32_t getOutputEnable();

    // Set output values
    void setOutputs(uint32_t values);
    uint32_t getOutputs();

    // Read current input state
    uint32_t readInputs();

    // Set a single pin
    void setPin(int pin, bool high);
    void setPinDirection(int pin, bool output);

    int pinCount() const { return 16; }

private:
    DeviceManager& dev_;
    uint32_t outputEnable_ = 0;
    uint32_t outputValues_ = 0;
};

} // namespace digilentui
