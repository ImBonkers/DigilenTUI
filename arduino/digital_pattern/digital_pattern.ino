// Digital Pattern — Outputs various digital patterns on pins 2-9.
// Connect AD3 logic analyzer DIO0-DIO7 to pins 2-9 for capture.
//
// Patterns:
//   1. Binary counter (1 Hz increment)
//   2. Walking ones
//   3. Alternating 0xAA / 0x55

const int FIRST_PIN = 2;
const int NUM_PINS = 8;

enum Pattern { COUNTER, WALKING_ONES, ALTERNATING, NUM_PATTERNS };

Pattern currentPattern = COUNTER;
unsigned long lastSwitch = 0;
const unsigned long PATTERN_DURATION = 10000; // 10s per pattern

void setOutputByte(uint8_t val) {
    for (int i = 0; i < NUM_PINS; i++) {
        digitalWrite(FIRST_PIN + i, (val >> i) & 1);
    }
}

void setup() {
    for (int i = 0; i < NUM_PINS; i++) {
        pinMode(FIRST_PIN + i, OUTPUT);
    }

    Serial.begin(115200);
    delay(1000);
    Serial.println("Digital Pattern Generator — pins 2-9");
    Serial.println("Connect AD3 DIO0-7 to pins 2-9");
    Serial.println("Cycles through: Counter, Walking 1s, Alternating");
}

void loop() {
    unsigned long now = millis();

    // Switch pattern every PATTERN_DURATION ms
    if (now - lastSwitch > PATTERN_DURATION) {
        lastSwitch = now;
        currentPattern = (Pattern)((currentPattern + 1) % NUM_PATTERNS);
        Serial.print("Pattern: ");
        Serial.println(currentPattern == COUNTER ? "Counter" :
                       currentPattern == WALKING_ONES ? "Walking 1s" : "Alternating");
    }

    static uint8_t counter = 0;
    static int walkPos = 0;
    static bool altState = false;

    switch (currentPattern) {
        case COUNTER:
            setOutputByte(counter++);
            delay(100);
            break;

        case WALKING_ONES:
            setOutputByte(1 << walkPos);
            walkPos = (walkPos + 1) % NUM_PINS;
            delay(200);
            break;

        case ALTERNATING:
            setOutputByte(altState ? 0xAA : 0x55);
            altState = !altState;
            delay(500);
            break;

        default:
            break;
    }
}
