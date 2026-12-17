#include <Arduino.h>
#include <STM32TimerInterrupt.h>


#define PIN_CHANNEL_1           A0
#define PIN_CHANNEL_2           A1
#define PIN_CHANNEL_3           A2
#define PIN_CHANNEL_4           A3

// Digital control pins
#define PIN_CHANNEL_SELECT      D4   // Button: cycle active channel count
#define PIN_ENABLE_CHANNEL_1    D5   // Output: active when CH1 enabled
#define PIN_ENABLE_CHANNEL_2    D6   // Output: active when CH2 enabled
#define PIN_ENABLE_CHANNEL_3    D7   // Output: active when CH3 enabled
#define PIN_ENABLE_CHANNEL_4    D8   // Output: active when CH4 enabled
#define PIN_TOGGLE_LOGGING      PC13 // Button: start/stop data logging

#define SAMPLE_INTERVAL_US      62.5  // Sampling interval: 62.5 µs (16 kHz)
#define SAMPLES_TO_AVERAGE      16    // Moving average filter depth
#define ADC_MIDPOINT            512   // 10-bit ADC center for bipolar scaling

STM32Timer SampleTimer(TIM6);

volatile bool is_sample_ready = false;      // Flag: new sample available from ISR
volatile bool is_logging_enabled = false;   // Flag: data logging active
volatile uint8_t active_channel_count = 1;  // Number of active channels (1-4)
volatile uint32_t sample_timestamp_us = 0;  // Timestamp in microseconds

uint16_t read_channel_averaged(uint8_t pin) {
    uint32_t sum = 0;
    for (int i = 0; i < SAMPLES_TO_AVERAGE; i++) {
        sum += analogRead(pin);
    }
    return sum / SAMPLES_TO_AVERAGE;
}

void sample_timer_isr() {
    is_sample_ready = true;
    sample_timestamp_us = micros();  // Capture precise timestamp at sample trigger
}


void setup() {
    // Initialize serial communication for data transmission to PC
    Serial.begin(921600);

    // Configure analog input pins (data acquisition channels)
    pinMode(PIN_CHANNEL_1, INPUT_ANALOG);
    pinMode(PIN_CHANNEL_2, INPUT_ANALOG);
    pinMode(PIN_CHANNEL_3, INPUT_ANALOG);
    pinMode(PIN_CHANNEL_4, INPUT_ANALOG);

    // Configure digital input pins (user buttons)
    pinMode(PIN_TOGGLE_LOGGING, INPUT_PULLUP);
    pinMode(PIN_CHANNEL_SELECT, INPUT_PULLUP);

    // Configure digital output pins (channel enable indicators)
    pinMode(PIN_ENABLE_CHANNEL_1, OUTPUT);
    pinMode(PIN_ENABLE_CHANNEL_2, OUTPUT);
    pinMode(PIN_ENABLE_CHANNEL_3, OUTPUT);
    pinMode(PIN_ENABLE_CHANNEL_4, OUTPUT);

    // Initialize all channel indicators as inactive
    digitalWrite(PIN_ENABLE_CHANNEL_1, LOW);
    digitalWrite(PIN_ENABLE_CHANNEL_2, LOW);
    digitalWrite(PIN_ENABLE_CHANNEL_3, LOW);
    digitalWrite(PIN_ENABLE_CHANNEL_4, LOW);

    // Start sampling timer at 16 kHz (62.5 µs per sample)
    SampleTimer.attachInterruptInterval(SAMPLE_INTERVAL_US, sample_timer_isr);
}

void loop() {
    // --- TOGGLE LOGGING BUTTON ---
    // Debounced button to enable/disable data logging
    static bool prev_logging_button_state = HIGH;
    bool curr_logging_button_state = digitalRead(PIN_TOGGLE_LOGGING);
    if (prev_logging_button_state == HIGH && curr_logging_button_state == LOW) {
        is_logging_enabled = !is_logging_enabled;
        delay(10);  // Simple debounce
    }
    prev_logging_button_state = curr_logging_button_state;

    // --- CHANNEL SELECT BUTTON ---
    // Debounced button to cycle through 1, 2, 3, or 4 active channels
    static bool prev_channel_button_state = HIGH;
    bool curr_channel_button_state = digitalRead(PIN_CHANNEL_SELECT);
    if (prev_channel_button_state == HIGH && curr_channel_button_state == LOW) {
        active_channel_count++;
        if (active_channel_count > 4) {
            active_channel_count = 1;  // Wrap around
        }
        delay(10);  // Simple debounce
    }
    prev_channel_button_state = curr_channel_button_state;

    // --- SAMPLE ACQUISITION ---
    // Process new sample if timer interrupt signaled one and logging is enabled
    if (is_sample_ready && is_logging_enabled) {
        is_sample_ready = false;

        // Set channel enable outputs based on active channel count
        bool ch1_enabled = (active_channel_count >= 1);
        bool ch2_enabled = (active_channel_count >= 2);
        bool ch3_enabled = (active_channel_count >= 3);
        bool ch4_enabled = (active_channel_count >= 4);

        digitalWrite(PIN_ENABLE_CHANNEL_1, ch1_enabled ? HIGH : LOW);
        digitalWrite(PIN_ENABLE_CHANNEL_2, ch2_enabled ? HIGH : LOW);
        digitalWrite(PIN_ENABLE_CHANNEL_3, ch3_enabled ? HIGH : LOW);
        digitalWrite(PIN_ENABLE_CHANNEL_4, ch4_enabled ? HIGH : LOW);

        // Read all ADC values with moving average to reduce noise
        int16_t adc_ch1 = (int16_t)read_channel_averaged(PIN_CHANNEL_1);
        int16_t adc_ch2 = (int16_t)read_channel_averaged(PIN_CHANNEL_2);
        int16_t adc_ch3 = (int16_t)read_channel_averaged(PIN_CHANNEL_3);
        int16_t adc_ch4 = (int16_t)read_channel_averaged(PIN_CHANNEL_4);

        // Stream ADC values as CSV with timestamp: "ch1,ch2,...,timestamp_us"
        Serial.print(adc_ch1);
        if (ch2_enabled) {
            Serial.print(",");
            Serial.print(adc_ch2);
        }
        if (ch3_enabled) {
            Serial.print(",");
            Serial.print(adc_ch3);
        }
        if (ch4_enabled) {
            Serial.print(",");
            Serial.print(adc_ch4);
        }
        // Always include timestamp at end for synchronization
        Serial.print(",");
        Serial.println(sample_timestamp_us);
    }
}

