#include "instruments/static_io.hpp"

namespace digilentui {

StaticIO::StaticIO(DeviceManager& dev) : dev_(dev) {}

StaticIO::~StaticIO() {
    if (dev_.isOpen()) {
        FDwfDigitalIOReset(dev_.handle());
    }
}

void StaticIO::setOutputEnable(uint32_t mask) {
    outputEnable_ = mask;
    if (!dev_.isOpen()) return;
    FDwfDigitalIOOutputEnableSet(dev_.handle(), mask);
    FDwfDigitalIOConfigure(dev_.handle());
}

uint32_t StaticIO::getOutputEnable() {
    if (dev_.isOpen()) {
        unsigned int v = 0;
        FDwfDigitalIOOutputEnableGet(dev_.handle(), &v);
        outputEnable_ = v;
    }
    return outputEnable_;
}

void StaticIO::setOutputs(uint32_t values) {
    outputValues_ = values;
    if (!dev_.isOpen()) return;
    FDwfDigitalIOOutputSet(dev_.handle(), values);
    FDwfDigitalIOConfigure(dev_.handle());
}

uint32_t StaticIO::getOutputs() {
    if (dev_.isOpen()) {
        unsigned int v = 0;
        FDwfDigitalIOOutputGet(dev_.handle(), &v);
        outputValues_ = v;
    }
    return outputValues_;
}

uint32_t StaticIO::readInputs() {
    if (!dev_.isOpen()) return 0;
    FDwfDigitalIOStatus(dev_.handle());
    unsigned int v = 0;
    FDwfDigitalIOInputStatus(dev_.handle(), &v);
    return v;
}

void StaticIO::setPin(int pin, bool high) {
    if (pin < 0 || pin >= pinCount()) return;
    if (high) outputValues_ |= (1u << pin);
    else      outputValues_ &= ~(1u << pin);
    setOutputs(outputValues_);
}

void StaticIO::setPinDirection(int pin, bool output) {
    if (pin < 0 || pin >= pinCount()) return;
    if (output) outputEnable_ |= (1u << pin);
    else        outputEnable_ &= ~(1u << pin);
    setOutputEnable(outputEnable_);
}

} // namespace digilentui
