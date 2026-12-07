#pragma once

#include <Arduino.h>

#include "utility/avr_micros64.h"
#include "utility/DBG.h"

namespace SensoriAE::Time
{
      class Micros_Timer
      {
      public:
            static Micros_Timer &instance()
            {
                  static Micros_Timer instance; // inizializzato solo la prima volta, thread-safe in C++11
                  return instance;
            }

            static uint64_t get_millis() { return instance().get_millis_impl(); }
            static uint64_t get_micros() { return instance().get_micros_impl(); }

      private:
            // Costruttore e distruttore privati
            Micros_Timer() {}
            ~Micros_Timer() {}

            Micros_Timer(const Micros_Timer &) = delete;
            Micros_Timer &operator=(const Micros_Timer &) = delete;

            uint64_t get_micros_impl()
            {

#ifdef USER_DEFINED_GET_MICROS
// #pragma message("\n" BRIGHT_BLUE "📌🕑 SensoriAE DGB: Using USER_DEFINED_GET_MICROS" RESET)
                  return USER_DEFINED_GET_MICROS_FUNCTION();

#else
// Arduino Uno / Nano (ATmega328P)
#if defined(ARDUINO_AVR_UNO) || defined(__AVR_ATmega328P__)
                  return micros64(); // TODO da testare

// Arduino Mega (ATmega2560)
#elif defined(ARDUINO_AVR_MEGA) || defined(__AVR_ATmega2560__)
                  return micros64(); // TODO da testare

// ESP32
#elif defined(ESP32)
// #pragma message("\n" BRIGHT_BLUE "📌 SensoriAE DGB: Using ESP32 esp_timer_get_time() instead of micros()" RESET) //TODO da sistemare
                  return esp_timer_get_time();

// Generic fallback (any other Arduino board)
#else
#pragma message("\n" BRIGHT_MAGENTA "📌 ⚠️ SensoriAE WARNING: Using fallback on micros()" RESET)
                  return static_cast<uint64_t>(micros());
#endif
#endif
            }

            //*---------------------------------------------------------------------------
            uint64_t get_millis_impl()
            {
#ifdef USER_DEFINED_GET_MILLIS
// #pragma message("\n" BRIGHT_BLUE "📌🕑 SensoriAE DGB: Using USER_DEFINED_GET_MILLIS")
                  return USER_DEFINED_GET_MILLIS_FUNCTION();

#else

// Arduino Uno / Nano (ATmega328P)
#if defined(ARDUINO_AVR_UNO) || defined(__AVR_ATmega328P__)
#pragma message("using ARDUINO_AVR_UNO || __AVR_ATmega328P__ millis64")
                  return millis64(); // TODO da testare

// Arduino Mega (ATmega2560)
#elif defined(ARDUINO_AVR_MEGA) || defined(__AVR_ATmega2560__)
                  return millis64(); // TODO da testare

// ESP32
#elif defined(ESP32)
// #pragma message("\n" BRIGHT_BLUE "📌 SensoriAE DGB: Using ESP32 esp_timer_get_time()/1e3 instead of millis()" RESET) //TODO da sistemare
                  return esp_timer_get_time() / 1000;

// Generic fallback (any other Arduino board)
#else
#pragma message("\n" BRIGHT_MAGENTA "📌 ⚠️ SensoriAE WARNING: Using fallback on millis()" RESET)
                  return static_cast<uint64_t>(millis());
#endif
#endif
            }
      };

}
