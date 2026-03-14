// SPI Loopback — Sends data via SPI master, expects MOSI looped to MISO.
// Connect AD3 logic analyzer to MOSI (pin 16/MOSI), MISO (pin 14/MISO),
// SCK (pin 15/SCK), and SS (pin 10) to capture SPI transactions.
//
// Arduino Micro SPI pins:
//   MOSI = 16, MISO = 14, SCK = 15, SS = 10

#include <SPI.h>

const int SS_PIN = 10;

void setup() {
    Serial.begin(115200);
    delay(1000);

    pinMode(SS_PIN, OUTPUT);
    digitalWrite(SS_PIN, HIGH);

    SPI.begin();
    SPI.setClockDivider(SPI_CLOCK_DIV64); // 250 kHz — easy to capture

    Serial.println("SPI Loopback — Connect MOSI to MISO for loopback");
    Serial.println("Capture MOSI(16), MISO(14), SCK(15), SS(10) with AD3");
}

void loop() {
    // Send a recognizable pattern
    uint8_t txData[] = {0xDE, 0xAD, 0xBE, 0xEF, 0x01, 0x23, 0x45, 0x67};
    uint8_t rxData[sizeof(txData)];

    digitalWrite(SS_PIN, LOW);
    for (size_t i = 0; i < sizeof(txData); i++) {
        rxData[i] = SPI.transfer(txData[i]);
    }
    digitalWrite(SS_PIN, HIGH);

    // Verify loopback
    bool ok = true;
    for (size_t i = 0; i < sizeof(txData); i++) {
        if (rxData[i] != txData[i]) {
            ok = false;
            break;
        }
    }

    Serial.print("TX: ");
    for (size_t i = 0; i < sizeof(txData); i++) {
        if (txData[i] < 0x10) Serial.print("0");
        Serial.print(txData[i], HEX);
        Serial.print(" ");
    }
    Serial.print(" RX: ");
    for (size_t i = 0; i < sizeof(rxData); i++) {
        if (rxData[i] < 0x10) Serial.print("0");
        Serial.print(rxData[i], HEX);
        Serial.print(" ");
    }
    Serial.println(ok ? " [OK]" : " [FAIL - connect MOSI to MISO]");

    delay(1000);
}
