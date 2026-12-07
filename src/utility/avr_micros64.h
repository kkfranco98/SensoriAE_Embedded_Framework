#pragma once

#if defined(ARDUINO_AVR_UNO) || defined(__AVR_ATmega328P__)
#include <Arduino.h>

extern volatile unsigned long timer0_overflow_count;

static volatile uint64_t micros64_high = 0;
static volatile uint32_t prev_overflow = 0;

uint64_t micros64() // TODO da testare
{
    uint64_t result;
    uint32_t overflows;
    uint32_t now;

    uint8_t oldSREG = SREG;
    cli();

    overflows = timer0_overflow_count; // contatore di overflow gestito dal core
    now = micros();                    // micros() standard

    // se Arduino ha fatto overflow del contatore a 32 bit
    if (overflows < prev_overflow)
    {
        micros64_high += (1ULL << 32);
    }
    prev_overflow = overflows;

    result = micros64_high | now;

    SREG = oldSREG;
    return result;
}

#endif
