// Serial DAC — Accepts voltage commands over Serial, outputs via PWM.
// Use this to set a known voltage and verify with the AD3 DMM/scope.
//
// Commands over Serial (115200 baud):
//   "set 2.5"  — set output to ~2.5V (PWM duty = 2.5/5.0 * 255)
//   "ramp"     — continuous ramp 0V to 5V
//   "sine"     — continuous sine wave
//   "stop"     — stop continuous output, hold current value
//
// Pin 9 output. Add RC filter (1k + 1uF) for smoother analog.

const int OUT_PIN = 9;

enum Mode { HOLD, RAMP, SINE };
Mode currentMode = HOLD;
uint8_t holdValue = 0;
String inputBuffer = "";

void setup() {
    pinMode(OUT_PIN, OUTPUT);

    // Fast PWM on Timer1 (~62.5 kHz)
    TCCR1A = _BV(COM1A1) | _BV(WGM10);
    TCCR1B = _BV(WGM12) | _BV(CS10);
    OCR1A = 0;

    Serial.begin(115200);
    delay(1000);
    Serial.println("Serial DAC — pin 9");
    Serial.println("Commands: set <volts>, ramp, sine, stop");
    Serial.println("Add RC filter (1k + 1uF) for clean output");
    Serial.print("> ");
}

void processCommand(String cmd) {
    cmd.trim();
    cmd.toLowerCase();

    if (cmd.startsWith("set ")) {
        float volts = cmd.substring(4).toFloat();
        volts = constrain(volts, 0.0, 5.0);
        holdValue = (uint8_t)(volts / 5.0 * 255.0);
        OCR1A = holdValue;
        currentMode = HOLD;
        Serial.print("Set: ");
        Serial.print(volts, 3);
        Serial.print("V (PWM=");
        Serial.print(holdValue);
        Serial.println(")");
    } else if (cmd == "ramp") {
        currentMode = RAMP;
        Serial.println("Ramping 0-5V continuously");
    } else if (cmd == "sine") {
        currentMode = SINE;
        Serial.println("Sine wave output (~10 Hz)");
    } else if (cmd == "stop") {
        currentMode = HOLD;
        Serial.print("Stopped at PWM=");
        Serial.println(holdValue);
    } else {
        Serial.println("Unknown command. Use: set <V>, ramp, sine, stop");
    }
    Serial.print("> ");
}

static uint16_t phase = 0;

void loop() {
    // Handle serial input
    while (Serial.available()) {
        char c = Serial.read();
        if (c == '\n' || c == '\r') {
            if (inputBuffer.length() > 0) {
                processCommand(inputBuffer);
                inputBuffer = "";
            }
        } else {
            inputBuffer += c;
        }
    }

    // Continuous output modes
    switch (currentMode) {
        case RAMP: {
            static uint8_t rampVal = 0;
            OCR1A = rampVal++;
            delayMicroseconds(200); // ~1.3 Hz full ramp
            break;
        }
        case SINE: {
            float val = 127.5 + 127.5 * sin(2.0 * M_PI * phase / 1000.0);
            OCR1A = (uint8_t)val;
            phase++;
            if (phase >= 1000) phase = 0;
            delayMicroseconds(100); // ~10 Hz
            break;
        }
        case HOLD:
        default:
            break;
    }
}
