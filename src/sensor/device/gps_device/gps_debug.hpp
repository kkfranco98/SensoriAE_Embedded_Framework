#pragma once

#include "SensoriAE_configuration/SensoriAE_configuration.h"

#include <Arduino.h>
#include <cstddef>
#include <cstring>

#if defined(SENSORIAE_GPS_DEBUG) && SENSORIAE_GPS_DEBUG && !defined(SENSORIAE_RELEASE_MODE)
#define SENSORIAE_GPS_DEBUG_ENABLED 1
#else
#define SENSORIAE_GPS_DEBUG_ENABLED 0
#endif

#if SENSORIAE_GPS_DEBUG_ENABLED
#define SENSORIAE_GPS_DBG(...) Serial.printf(__VA_ARGS__)
#define SENSORIAE_GPS_DBG_PRINT(...) Serial.print(__VA_ARGS__)
#define SENSORIAE_GPS_DBG_PRINTLN(...) Serial.println(__VA_ARGS__)
#else
#define SENSORIAE_GPS_DBG(...) ((void)0)
#define SENSORIAE_GPS_DBG_PRINT(...) ((void)0)
#define SENSORIAE_GPS_DBG_PRINTLN(...) ((void)0)
#endif

namespace SensoriAE::Device::GPS_Debug
{
    inline void print_rx_char(char c)
    {
#if SENSORIAE_GPS_DEBUG_ENABLED
        constexpr size_t line_capacity = 128;
        static char line[line_capacity];
        static size_t len = 0;

        if (c == '\n')
        {
            line[len] = '\0';
            if (len > 0)
                SENSORIAE_GPS_DBG("[GPS <<] %s\n", line);
            len = 0;
            return;
        }

        if (c == '\r')
            return;

        if (len < line_capacity - 1)
        {
            line[len++] = c;
            return;
        }

        line[len] = '\0';
        SENSORIAE_GPS_DBG("[GPS <<] %s...<truncated>\n", line);
        len = 0;
#else
        (void)c;
#endif
    }

    inline void print_tx_command(const char *command)
    {
#if SENSORIAE_GPS_DEBUG_ENABLED
        if (command == nullptr)
            return;

        size_t len = std::strlen(command);
        while (len > 0 && (command[len - 1] == '\n' || command[len - 1] == '\r'))
            --len;

        if (len > 0)
            SENSORIAE_GPS_DBG("[GPS >>] %.*s\n", static_cast<int>(len), command);
#else
        (void)command;
#endif
    }
}
