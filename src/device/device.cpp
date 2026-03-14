#include "device/device.hpp"

namespace digilentui {

DeviceManager::DeviceManager() = default;

DeviceManager::~DeviceManager() {
    close();
}

bool DeviceManager::enumerate() {
    devices_.clear();
    int count = 0;
    if (!FDwfEnum(enumfilterAll, &count)) return false;

    for (int i = 0; i < count; ++i) {
        DeviceInfo info;
        info.index = i;

        char name[32] = {};
        FDwfEnumDeviceName(i, name);
        info.name = name;

        char sn[32] = {};
        FDwfEnumSN(i, sn);
        info.serial = sn;

        FDwfEnumDeviceType(i, &info.deviceId, &info.deviceRevision);

        BOOL isUsed = FALSE;
        FDwfEnumDeviceIsOpened(i, &isUsed);
        info.isOpen = (isUsed != FALSE);

        devices_.push_back(std::move(info));
    }
    return true;
}

bool DeviceManager::open(int index) {
    close();
    HDWF h = hdwfNone;
    if (!FDwfDeviceOpen(index, &h) || h == hdwfNone) return false;

    hdwf_ = h;
    // Manual configure only — avoids 15+ auto-reconfigures per cycle
    FDwfDeviceAutoConfigureSet(hdwf_, FALSE);

    // Copy device info
    if (index >= 0 && index < static_cast<int>(devices_.size())) {
        current_ = devices_[index];
    }
    current_.isOpen = true;
    return true;
}

void DeviceManager::close() {
    if (hdwf_ != hdwfNone) {
        FDwfDeviceClose(hdwf_);
        hdwf_ = hdwfNone;
    }
    current_ = {};
}

std::string DeviceManager::lastError() const {
    char msg[512] = {};
    FDwfGetLastErrorMsg(msg);
    return msg;
}

} // namespace digilentui
