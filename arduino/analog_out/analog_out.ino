// Analog Output — Generates a software sine wave via fast PWM + RC filter.
// Connect a simple RC low-pass (1k + 100nF) on pin 9 to smooth the PWM,
// then probe the filtered output with the AD3 scope.
//
// Without the filter, this outputs a PWM with sine-modulated duty cycle
// which the scope should show clearly.

const int OUT_PIN = 9;
const int TABLE_SIZE = 256;

// Precomputed sine lookup (0-255)
uint8_t sineTable[TABLE_SIZE];

void setup() {
    pinMode(OUT_PIN, OUTPUT);

    // Set Timer1 to fast PWM, ~31.25 kHz (better for RC filtering)
    // COM1A1=1, WGM10=1 → 8-bit Fast PWM
    TCCR1A = _BV(COM1A1) | _BV(WGM10);
    TCCR1B = _BV(WGM12) | _BV(CS10); // No prescaler → 16MHz/256 = 62.5kHz

    // Build sine table
    for (int i = 0; i < TABLE_SIZE; i++) {
        sineTable[i] = (uint8_t)(127.5 + 127.5 * sin(2.0 * M_PI * i / TABLE_SIZE));
    }

    Serial.begin(115200);
    delay(1000);
    Serial.println("Sine wave via PWM on pin 9 (~100 Hz sine, 62.5 kHz PWM)");
    Serial.println("Optional: add 1k + 100nF RC filter for clean sine");
}

void loop() {
    // Output one cycle of the sine wave
    for (int i = 0; i < TABLE_SIZE; i++) {
        OCR1A = sineTable[i]; // Set PWM duty directly via register
        delayMicroseconds(39); // ~100 Hz output: 256 steps * 39us ≈ 10ms
    }
}
