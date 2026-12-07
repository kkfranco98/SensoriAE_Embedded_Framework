#pragma once

#ifdef SENSORIAE_RELEASE_MODE
#define NO_DEBUG_MESSAGES
#define NO_WARNING_MESSAGES
#define NO_PANIC_MESSAGES
#define SENSORIAE_ERROR_NO_SERIAL
#endif

#ifdef NO_PANIC_MESSAGES
#define SensoriAE_PANIC(msg) \
    do                       \
    {                        \
        (void)0;             \
        for (;;)             \
        {                    \
        }                    \
    } while (0)
#else
#define SensoriAE_PANIC(msg)                                             \
    do                                                                   \
    {                                                                    \
        const uint32_t _panic_period_ms = 2000;                          \
        uint32_t _last_panic_print = 0;                                  \
                                                                         \
        for (;;)                                                         \
        {                                                                \
            uint32_t _now = SensoriAE::Time::Micros_Timer::get_millis(); \
            if (_now - _last_panic_print >= _panic_period_ms)            \
            {                                                            \
                _last_panic_print = _now;                                \
                Serial.println();                                        \
                Serial.print("❌❌❌ SENSORIAE PANIC ❌❌❌ ");          \
                Serial.print(__FILE__);                                  \
                Serial.print(":");                                       \
                Serial.println(__LINE__);                                \
                Serial.print("❌ ");                                     \
                Serial.println(msg);                                     \
                Serial.println("❌ Program halted");                     \
            }                                                            \
        }                                                                \
    } while (0)
#endif

#ifndef NO_ERROR_MESSAGES
#ifdef SENSORIAE_ERROR_NO_SERIAL
#define SensoriAE_ERR(msg) \
    do                     \
    {                      \
        (void)0;           \
        while (true)       \
        {                  \
        }                  \
    } while (0)
#else
#define SensoriAE_ERR(msg)                                                                       \
    do                                                                                           \
    {                                                                                            \
        while (!Serial)                                                                          \
            ;                                                                                    \
        Serial.print("❌ SensoriAE_ERROR: ");                                                    \
        Serial.print(__FILE__);                                                                  \
        Serial.print(":");                                                                       \
        Serial.print(__LINE__);                                                                  \
        Serial.println(" :");                                                                    \
        Serial.print("❌ ");                                                                     \
        Serial.print(msg);                                                                       \
        Serial.println(" - ❌ This is an error, the program will now stop ,fix your code! ❌ "); \
        while (true)                                                                             \
        {                                                                                        \
        }                                                                                        \
    } while (0)
#endif
#else
#define SensoriAE_ERR(msg) \
    do                     \
    {                      \
        (void)0;           \
    } while (0)
#endif

//* -------------------------------------------------------
#ifndef NO_WARNING_MESSAGES
#define SensoriAE_WARN(msg)                    \
    do                                         \
    {                                          \
        Serial.print("⚠️ SensoriAE_WARNING: "); \
        Serial.println(msg);                   \
    } while (0)
#else
#define SensoriAE_WARN(msg) \
    do                      \
    {                       \
        (void)0;            \
    } while (0)
#endif

//* -------------------------------------------------------
#ifndef NO_DEBUG_MESSAGES
#define SensoriAE_DBG(msg)                 \
    do                                     \
    {                                      \
        Serial.print("🐛SensoriAE_DBG: "); \
        Serial.println(msg);               \
    } while (0)
#else
#define SensoriAE_DBG(msg) \
    do                     \
    {                      \
        (void)0;           \
    } while (0)
#endif

//* -------------------------------------------------------
//* terminal colors

#define RESET "\033[0m"
#define BOLD "\033[1m"
#define UNDERLINE "\033[4m"

#define BLACK "\033[30m"
#define RED "\033[31m"
#define GREEN "\033[32m"
#define YELLOW "\033[33m"
#define BLUE "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN "\033[36m"
#define WHITE "\033[37m"

#define BRIGHT_BLACK "\033[90m"
#define BRIGHT_RED "\033[91m"
#define BRIGHT_GREEN "\033[92m"
#define BRIGHT_YELLOW "\033[93m"
#define BRIGHT_BLUE "\033[94m"
#define BRIGHT_MAGENTA "\033[95m"
#define BRIGHT_CYAN "\033[96m"
#define BRIGHT_WHITE "\033[97m"
