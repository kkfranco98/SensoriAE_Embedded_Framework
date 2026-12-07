#pragma once

#if defined(ARDUINO_AVR_UNO) || defined(__AVR_ATmega328P__)
#include <Arduino.h>

volatile uint64_t millis64_high = 0;

// Timer0 overflow ISR → Arduino already uses it for millis()
// we hook ourselves here as well
ISR(TIMER0_OVF_vect)
{
    static uint16_t overflows = 0;

    // Each overflow lasts 1024 µs → we accumulate
    overflows++;

    // Each 1000 overflows ≈ 1 s → here you could accumulate in high,
    // but to maintain the same semantics as millis(),
    // we let "millis()" do its job
    // and we just intercept the 32-bit overflow.
}

uint64_t millis64() // TODO da testare
{
    static uint32_t prev = 0;
    uint32_t now;
    uint64_t result;

    uint8_t oldSREG = SREG;
    cli();
    now = millis();
    if (now < prev)
    {
        millis64_high += (1ULL << 32);
    }
    prev = now;
    result = millis64_high | now;
    SREG = oldSREG;

    return result;
}

#endif
