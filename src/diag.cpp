// Quick diagnostic — reads AD3 scope and prints raw values
#include "device/dwf_compat.hpp"
#include <cstdio>
#include <cmath>
#include <thread>
#include <chrono>
#include <vector>

int main() {
    // Enumerate
    int deviceCount = 0;
    FDwfEnum(enumfilterAll, &deviceCount);
    printf("Devices found: %d\n", deviceCount);
    if (deviceCount == 0) return 1;

    char name[32] = {};
    FDwfEnumDeviceName(0, name);
    printf("Device 0: %s\n", name);

    // Open
    HDWF hdwf = hdwfNone;
    if (!FDwfDeviceOpen(0, &hdwf) || hdwf == hdwfNone) {
        char err[512];
        FDwfGetLastErrorMsg(err);
        printf("Open failed: %s\n", err);
        return 1;
    }
    printf("Opened device (handle=%d)\n", hdwf);

    // Query capabilities
    int channelCount = 0;
    FDwfAnalogInChannelCount(hdwf, &channelCount);
    printf("Analog In channels: %d\n", channelCount);

    int bufMin = 0, bufMax = 0;
    FDwfAnalogInBufferSizeInfo(hdwf, &bufMin, &bufMax);
    printf("Buffer size: min=%d, max=%d\n", bufMin, bufMax);

    // Configure CH1
    printf("\nConfiguring...\n");
    FDwfAnalogInChannelEnableSet(hdwf, 0, TRUE);
    FDwfAnalogInChannelRangeSet(hdwf, 0, 5.0);  // Try 5V range
    FDwfAnalogInChannelOffsetSet(hdwf, 0, 0.0);
    FDwfAnalogInFrequencySet(hdwf, 100000.0);  // 100 kHz sample rate
    FDwfAnalogInBufferSizeSet(hdwf, 4096);
    FDwfAnalogInAcquisitionModeSet(hdwf, acqmodeSingle);

    // No trigger (auto)
    FDwfAnalogInTriggerSourceSet(hdwf, trigsrcNone);
    FDwfAnalogInTriggerAutoTimeoutSet(hdwf, 1.0);

    // Read back actual settings
    double actualFreq = 0, actualRange = 0;
    int actualBuf = 0;
    FDwfAnalogInFrequencyGet(hdwf, &actualFreq);
    FDwfAnalogInChannelRangeGet(hdwf, 0, &actualRange);
    FDwfAnalogInBufferSizeGet(hdwf, &actualBuf);
    printf("Actual: freq=%.0f Hz, range=%.3f V, buffer=%d\n", actualFreq, actualRange, actualBuf);

    // Start acquisition
    printf("\nStarting acquisition...\n");
    FDwfAnalogInConfigure(hdwf, TRUE, TRUE);

    // Wait for completion
    DwfState sts = DwfStateReady;
    int timeout = 0;
    while (timeout < 3000) {
        FDwfAnalogInStatus(hdwf, TRUE, &sts);
        if (sts == DwfStateDone) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        timeout++;
    }
    printf("Status: %d (Done=%d), waited %d ms\n", (int)sts, (int)DwfStateDone, timeout);

    // Read data
    int validSamples = 0;
    FDwfAnalogInStatusSamplesValid(hdwf, &validSamples);
    printf("Valid samples: %d\n", validSamples);

    if (validSamples > 0) {
        std::vector<double> data(validSamples);
        FDwfAnalogInStatusData(hdwf, 0, data.data(), validSamples);

        double vmin = data[0], vmax = data[0], sum = 0;
        for (double v : data) {
            if (v < vmin) vmin = v;
            if (v > vmax) vmax = v;
            sum += v;
        }
        double vavg = sum / validSamples;

        printf("\nResults:\n");
        printf("  Vmin:  %.4f V\n", vmin);
        printf("  Vmax:  %.4f V\n", vmax);
        printf("  Vpp:   %.4f V\n", vmax - vmin);
        printf("  Vavg:  %.4f V\n", vavg);

        // Print first 20 samples
        printf("\nFirst 20 samples:\n");
        for (int i = 0; i < 20 && i < validSamples; i++) {
            printf("  [%d] %.4f V\n", i, data[i]);
        }
    }

    FDwfDeviceClose(hdwf);
    printf("\nDone.\n");
    return 0;
}
