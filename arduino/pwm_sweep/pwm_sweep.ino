// PWM Sweep — Outputs a PWM signal sweeping duty cycle on pin 9.
// Connect AD3 scope CH1 to pin 9 to verify waveform capture.
//
// Pin 9 = Timer1 OC1A (16-bit capable on ATmega32U4)
// PWM frequency ~490 Hz (default), duty cycle ramps 0-100% over 5 seconds.

const int PWM_PIN = 9;

void setup() {
    pinMode(PWM_PIN, OUTPUT);
    Serial.begin(115200);
    // Don't block — ATmega32U4 waits forever for USB serial if no monitor
    Serial.println("PWM Sweep — pin 9, ~490 Hz");
}

void loop() {
    // Ramp up
    for (int duty = 0; duty <= 255; duty++) {
        analogWrite(PWM_PIN, duty);
        delay(20);
    }
    // Ramp down
    for (int duty = 255; duty >= 0; duty--) {
        analogWrite(PWM_PIN, duty);
        delay(20);
    }
}
