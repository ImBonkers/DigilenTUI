// Mock DWF header — minimal subset of the WaveForms SDK API
// Used when building without the real libdwf installed.
#pragma once

#include <cstdint>

// Handle types
typedef int HDWF;
typedef int BOOL;

#define TRUE  1
#define FALSE 0

// Special handle values
constexpr HDWF hdwfNone = 0;

// Device enumeration filter
typedef int ENUMFILTER;
constexpr ENUMFILTER enumfilterAll = 0;

// Trigger source
typedef int TRIGSRC;
constexpr TRIGSRC trigsrcNone             = 0;
constexpr TRIGSRC trigsrcDetectorAnalogIn = 1;
constexpr TRIGSRC trigsrcExternal1        = 2;

// Trigger type / condition — match real SDK naming
typedef int TRIGTYPE;
constexpr TRIGTYPE trigtypeEdge  = 0;
constexpr TRIGTYPE trigtypePulse = 1;
typedef TRIGTYPE DwfTriggerType;
constexpr DwfTriggerType DwfTriggerTypeEdge  = trigtypeEdge;
constexpr DwfTriggerType DwfTriggerTypePulse = trigtypePulse;

typedef int DwfTriggerSlope;
constexpr DwfTriggerSlope DwfTriggerSlopeRise    = 0;
constexpr DwfTriggerSlope DwfTriggerSlopeFall    = 1;
constexpr DwfTriggerSlope DwfTriggerSlopeEither  = 2;

// Analog in filter
typedef int FILTER;
constexpr FILTER filterDecimate = 0;
constexpr FILTER filterAverage  = 1;
constexpr FILTER filterMinMax   = 2;

// Acquisition mode
typedef int ACQMODE;
constexpr ACQMODE acqmodeSingle    = 0;
constexpr ACQMODE acqmodeScanShift = 1;
constexpr ACQMODE acqmodeScanScreen= 2;
constexpr ACQMODE acqmodeRecord    = 3;

// DwfState — instrument state
typedef int DwfState;
constexpr DwfState DwfStateReady   = 0;
constexpr DwfState DwfStateConfig  = 4;
constexpr DwfState DwfStatePrefill = 5;
constexpr DwfState DwfStateArmed   = 1;
constexpr DwfState DwfStateWait    = 7;
constexpr DwfState DwfStateTriggered = 3;
constexpr DwfState DwfStateDone    = 2;
constexpr DwfState DwfStateRunning = 3;

// Analog out function shapes
typedef int FUNC;
constexpr FUNC funcDC       = 0;
constexpr FUNC funcSine     = 1;
constexpr FUNC funcSquare   = 2;
constexpr FUNC funcTriangle = 3;
constexpr FUNC funcRampUp   = 4;
constexpr FUNC funcRampDown = 5;
constexpr FUNC funcNoise    = 6;
constexpr FUNC funcCustom   = 30;
constexpr FUNC funcPlay     = 31;

// Analog out node
typedef int AnalogOutNode;
constexpr AnalogOutNode AnalogOutNodeCarrier    = 0;
constexpr AnalogOutNode AnalogOutNodeFM         = 1;
constexpr AnalogOutNode AnalogOutNodeAM         = 2;

// Digital in clock source
typedef int DwfDigitalInClockSource;
constexpr DwfDigitalInClockSource DwfDigitalInClockSourceInternal = 0;

// Digital in sample mode
typedef int DwfDigitalInSampleMode;
constexpr DwfDigitalInSampleMode DwfDigitalInSampleModeSimple = 0;

// ============================================================================
// Mock function implementations — all return success with fake data
// ============================================================================

// --- Error ---
inline BOOL FDwfGetLastError(int* pdwferc) { *pdwferc = 0; return TRUE; }
inline BOOL FDwfGetLastErrorMsg(char szError[512]) { szError[0] = '\0'; return TRUE; }

// --- Enumeration ---
inline BOOL FDwfEnum(ENUMFILTER enumfilter, int* pcDevice) { *pcDevice = 1; return TRUE; }
inline BOOL FDwfEnumDeviceName(int idxDevice, char szDeviceName[32]) {
    const char* n = "Analog Discovery 3 (Mock)";
    for (int i = 0; n[i]; ++i) szDeviceName[i] = n[i];
    szDeviceName[25] = '\0';
    return TRUE;
}
inline BOOL FDwfEnumSN(int idxDevice, char szSN[32]) {
    const char* s = "MOCK-SN-00001";
    for (int i = 0; s[i]; ++i) szSN[i] = s[i];
    szSN[13] = '\0';
    return TRUE;
}
inline BOOL FDwfEnumDeviceType(int idxDevice, int* pDeviceId, int* pDeviceRevision) {
    *pDeviceId = 3; *pDeviceRevision = 1; return TRUE;
}
inline BOOL FDwfEnumDeviceIsOpened(int idxDevice, BOOL* pfIsUsed) {
    *pfIsUsed = FALSE; return TRUE;
}

// --- Device ---
inline BOOL FDwfDeviceOpen(int idxDevice, HDWF* phdwf) { *phdwf = 1; return TRUE; }
inline BOOL FDwfDeviceClose(HDWF hdwf) { return TRUE; }
inline BOOL FDwfDeviceAutoConfigureSet(HDWF hdwf, BOOL fAutoConfigure) { return TRUE; }
inline BOOL FDwfDeviceTriggerPC(HDWF hdwf) { return TRUE; }

// --- Analog In (Oscilloscope) ---
inline BOOL FDwfAnalogInChannelCount(HDWF hdwf, int* pcChannel) { *pcChannel = 2; return TRUE; }
inline BOOL FDwfAnalogInBufferSizeInfo(HDWF hdwf, int* pnSizeMin, int* pnSizeMax) {
    *pnSizeMin = 1; *pnSizeMax = 8192; return TRUE;
}
inline BOOL FDwfAnalogInBufferSizeSet(HDWF hdwf, int nSize) { return TRUE; }
inline BOOL FDwfAnalogInBufferSizeGet(HDWF hdwf, int* pnSize) { *pnSize = 4096; return TRUE; }
inline BOOL FDwfAnalogInFrequencySet(HDWF hdwf, double hzFrequency) { return TRUE; }
inline BOOL FDwfAnalogInFrequencyGet(HDWF hdwf, double* phzFrequency) { *phzFrequency = 1e6; return TRUE; }
inline BOOL FDwfAnalogInChannelEnableSet(HDWF hdwf, int idxChannel, BOOL fEnable) { return TRUE; }
inline BOOL FDwfAnalogInChannelRangeSet(HDWF hdwf, int idxChannel, double voltsRange) { return TRUE; }
inline BOOL FDwfAnalogInChannelRangeGet(HDWF hdwf, int idxChannel, double* pvoltsRange) { *pvoltsRange = 5.0; return TRUE; }
inline BOOL FDwfAnalogInChannelOffsetSet(HDWF hdwf, int idxChannel, double voltOffset) { return TRUE; }
inline BOOL FDwfAnalogInChannelFilterSet(HDWF hdwf, int idxChannel, FILTER filter) { return TRUE; }
inline BOOL FDwfAnalogInAcquisitionModeSet(HDWF hdwf, ACQMODE acqmode) { return TRUE; }
inline BOOL FDwfAnalogInTriggerAutoTimeoutSet(HDWF hdwf, double secTimeout) { return TRUE; }
inline BOOL FDwfAnalogInTriggerSourceSet(HDWF hdwf, TRIGSRC trigsrc) { return TRUE; }
inline BOOL FDwfAnalogInTriggerTypeSet(HDWF hdwf, DwfTriggerType type) { return TRUE; }
inline BOOL FDwfAnalogInTriggerChannelSet(HDWF hdwf, int idxChannel) { return TRUE; }
inline BOOL FDwfAnalogInTriggerLevelSet(HDWF hdwf, double voltsLevel) { return TRUE; }
inline BOOL FDwfAnalogInTriggerConditionSet(HDWF hdwf, DwfTriggerSlope slope) { return TRUE; }
inline BOOL FDwfAnalogInTriggerHoldOffSet(HDWF hdwf, double secHoldOff) { return TRUE; }
inline BOOL FDwfAnalogInConfigure(HDWF hdwf, BOOL fReconfigure, BOOL fStart) { return TRUE; }
inline BOOL FDwfAnalogInStatus(HDWF hdwf, BOOL fReadData, DwfState* psts) {
    *psts = DwfStateDone; return TRUE;
}
inline BOOL FDwfAnalogInStatusSamplesValid(HDWF hdwf, int* pcSamplesValid) {
    *pcSamplesValid = 4096; return TRUE;
}
inline BOOL FDwfAnalogInStatusData(HDWF hdwf, int idxChannel, double* rgdVoltData, int cdData) {
    // Generate a sine wave for mock data
    for (int i = 0; i < cdData; ++i) {
        double t = (double)i / cdData;
        double freq = (idxChannel == 0) ? 3.0 : 5.0;
        double amp  = (idxChannel == 0) ? 1.5 : 1.0;
        rgdVoltData[i] = amp * __builtin_sin(2.0 * 3.14159265358979 * freq * t);
    }
    return TRUE;
}
inline BOOL FDwfAnalogInReset(HDWF hdwf) { return TRUE; }

// --- Analog Out (Waveform Generator) ---
inline BOOL FDwfAnalogOutCount(HDWF hdwf, int* pcChannel) { *pcChannel = 2; return TRUE; }
inline BOOL FDwfAnalogOutNodeEnableSet(HDWF hdwf, int idxChannel, AnalogOutNode node, BOOL fEnable) { return TRUE; }
inline BOOL FDwfAnalogOutNodeFunctionSet(HDWF hdwf, int idxChannel, AnalogOutNode node, FUNC func) { return TRUE; }
inline BOOL FDwfAnalogOutNodeFrequencySet(HDWF hdwf, int idxChannel, AnalogOutNode node, double hzFrequency) { return TRUE; }
inline BOOL FDwfAnalogOutNodeAmplitudeSet(HDWF hdwf, int idxChannel, AnalogOutNode node, double vAmplitude) { return TRUE; }
inline BOOL FDwfAnalogOutNodeOffsetSet(HDWF hdwf, int idxChannel, AnalogOutNode node, double vOffset) { return TRUE; }
inline BOOL FDwfAnalogOutNodeSymmetrySet(HDWF hdwf, int idxChannel, AnalogOutNode node, double percentageSymmetry) { return TRUE; }
inline BOOL FDwfAnalogOutConfigure(HDWF hdwf, int idxChannel, BOOL fStart) { return TRUE; }
inline BOOL FDwfAnalogOutReset(HDWF hdwf, int idxChannel) { return TRUE; }
inline BOOL FDwfAnalogOutNodeFrequencyGet(HDWF hdwf, int idxChannel, AnalogOutNode node, double* phzFrequency) { *phzFrequency = 1000.0; return TRUE; }
inline BOOL FDwfAnalogOutNodeAmplitudeGet(HDWF hdwf, int idxChannel, AnalogOutNode node, double* pvAmplitude) { *pvAmplitude = 1.0; return TRUE; }

// --- Digital In (Logic Analyzer) ---
inline BOOL FDwfDigitalInReset(HDWF hdwf) { return TRUE; }
inline BOOL FDwfDigitalInAcquisitionModeSet(HDWF hdwf, ACQMODE acqmode) { return TRUE; }
inline BOOL FDwfDigitalInDividerSet(HDWF hdwf, unsigned int div) { return TRUE; }
inline BOOL FDwfDigitalInSampleFormatSet(HDWF hdwf, int nBits) { return TRUE; }
inline BOOL FDwfDigitalInBufferSizeSet(HDWF hdwf, int nSize) { return TRUE; }
inline BOOL FDwfDigitalInBufferSizeGet(HDWF hdwf, int* pnSize) { *pnSize = 4096; return TRUE; }
inline BOOL FDwfDigitalInTriggerSourceSet(HDWF hdwf, TRIGSRC trigsrc) { return TRUE; }
inline BOOL FDwfDigitalInConfigure(HDWF hdwf, BOOL fReconfigure, BOOL fStart) { return TRUE; }
inline BOOL FDwfDigitalInStatus(HDWF hdwf, BOOL fReadData, DwfState* psts) {
    *psts = DwfStateDone; return TRUE;
}
inline BOOL FDwfDigitalInStatusSamplesValid(HDWF hdwf, int* pcSamplesValid) {
    *pcSamplesValid = 4096; return TRUE;
}
inline BOOL FDwfDigitalInStatusData(HDWF hdwf, uint16_t* rgData, int countOfDataBytes) {
    // Mock: generate alternating patterns per channel
    int nSamples = countOfDataBytes / 2;
    for (int i = 0; i < nSamples; ++i) {
        rgData[i] = 0;
        for (int ch = 0; ch < 16; ++ch) {
            int period = 8 << (ch % 4);
            if ((i / period) % 2) rgData[i] |= (1 << ch);
        }
    }
    return TRUE;
}
inline BOOL FDwfDigitalInInternalClockInfo(HDWF hdwf, double* phzFreq) {
    *phzFreq = 100e6; return TRUE;
}

// --- Digital Out (Pattern Generator) ---
inline BOOL FDwfDigitalOutReset(HDWF hdwf) { return TRUE; }
inline BOOL FDwfDigitalOutCount(HDWF hdwf, int* pcChannel) { *pcChannel = 16; return TRUE; }
inline BOOL FDwfDigitalOutEnableSet(HDWF hdwf, int idxChannel, BOOL fEnable) { return TRUE; }
inline BOOL FDwfDigitalOutDividerSet(HDWF hdwf, int idxChannel, unsigned int value) { return TRUE; }
inline BOOL FDwfDigitalOutCounterSet(HDWF hdwf, int idxChannel, unsigned int low, unsigned int high) { return TRUE; }
inline BOOL FDwfDigitalOutConfigure(HDWF hdwf, BOOL fStart) { return TRUE; }
inline BOOL FDwfDigitalOutRunSet(HDWF hdwf, double secRun) { return TRUE; }
inline BOOL FDwfDigitalOutRepeatSet(HDWF hdwf, unsigned int cRepeat) { return TRUE; }
inline BOOL FDwfDigitalOutInternalClockInfo(HDWF hdwf, double* phzFreq) {
    *phzFreq = 100e6; return TRUE;
}

// --- Analog IO (Power Supply / Voltmeter) ---
inline BOOL FDwfAnalogIOReset(HDWF hdwf) { return TRUE; }
inline BOOL FDwfAnalogIOChannelCount(HDWF hdwf, int* pnChannels) { *pnChannels = 2; return TRUE; }
inline BOOL FDwfAnalogIOChannelName(HDWF hdwf, int idxChannel, char szName[32], char szLabel[16]) {
    if (idxChannel == 0) {
        const char* n = "V+"; szName[0]='V'; szName[1]='+'; szName[2]=0;
        szLabel[0]='V'; szLabel[1]='+'; szLabel[2]=0;
    } else {
        const char* n = "V-"; szName[0]='V'; szName[1]='-'; szName[2]=0;
        szLabel[0]='V'; szLabel[1]='-'; szLabel[2]=0;
    }
    return TRUE;
}
inline BOOL FDwfAnalogIOChannelNodeCount(HDWF hdwf, int idxChannel, int* pnNodes) { *pnNodes = 2; return TRUE; }
inline BOOL FDwfAnalogIOEnableSet(HDWF hdwf, BOOL fMasterEnable) { return TRUE; }
inline BOOL FDwfAnalogIOEnableGet(HDWF hdwf, BOOL* pfMasterEnable) { *pfMasterEnable = TRUE; return TRUE; }
inline BOOL FDwfAnalogIOChannelNodeSet(HDWF hdwf, int idxChannel, int idxNode, double value) { return TRUE; }
inline BOOL FDwfAnalogIOChannelNodeGet(HDWF hdwf, int idxChannel, int idxNode, double* pvalue) {
    *pvalue = (idxChannel == 0) ? 5.0 : -5.0;
    return TRUE;
}
inline BOOL FDwfAnalogIOChannelNodeStatusInfo(HDWF hdwf, int idxChannel, int idxNode, double* pmin, double* pmax, int* pnSteps) {
    *pmin = 0.0; *pmax = 5.0; *pnSteps = 100; return TRUE;
}
inline BOOL FDwfAnalogIOChannelNodeInfo(HDWF hdwf, int idxChannel, int idxNode, int* pInfo) {
    *pInfo = 0; return TRUE;
}
inline BOOL FDwfAnalogIOStatus(HDWF hdwf) { return TRUE; }
inline BOOL FDwfAnalogIOChannelNodeStatus(HDWF hdwf, int idxChannel, int idxNode, double* pvalue) {
    if (idxNode == 0) *pvalue = (idxChannel == 0) ? 5.02 : -4.98;
    else *pvalue = 0.015;
    return TRUE;
}
inline BOOL FDwfAnalogIOConfigure(HDWF hdwf) { return TRUE; }

// --- Digital IO (Static I/O) ---
inline BOOL FDwfDigitalIOReset(HDWF hdwf) { return TRUE; }
inline BOOL FDwfDigitalIOOutputEnableSet(HDWF hdwf, unsigned int fsOutputEnable) { return TRUE; }
inline BOOL FDwfDigitalIOOutputEnableGet(HDWF hdwf, unsigned int* pfsOutputEnable) { *pfsOutputEnable = 0; return TRUE; }
inline BOOL FDwfDigitalIOOutputSet(HDWF hdwf, unsigned int fsOutput) { return TRUE; }
inline BOOL FDwfDigitalIOOutputGet(HDWF hdwf, unsigned int* pfsOutput) { *pfsOutput = 0; return TRUE; }
inline BOOL FDwfDigitalIOConfigure(HDWF hdwf) { return TRUE; }
inline BOOL FDwfDigitalIOStatus(HDWF hdwf) { return TRUE; }
inline BOOL FDwfDigitalIOInputStatus(HDWF hdwf, unsigned int* pfsInput) { *pfsInput = 0xA5A5; return TRUE; }

// --- DMM (if supported, AD3 has basic DMM via AnalogIn) ---
// We reuse AnalogIn for DMM functionality
