#pragma once

#include <Arduino.h>

namespace SensoriAE::Device
{
    struct Quectel_LC76G_Nmea_Output_Config
    {
        uint8_t gga = 1;
        uint8_t gll = 0;
        uint8_t gsa = 1;
        uint8_t gsv = 0;
        uint8_t rmc = 1;
        uint8_t vtg = 1;

        bool is_valid() const
        {
            // PAIR062 uses 0 to disable and 1–20 for the interval in fixes.
            return gga <= 20 && gll <= 20 && gsa <= 20 &&
                   gsv <= 20 && rmc <= 20 && vtg <= 20;
        }
    };

    struct Quectel_LC76G_Config
    {
        static constexpr uint32_t default_baud = 115200;
        static constexpr uint32_t default_nmea_idle_timeout_us = 20000;

        uint32_t baud = default_baud;
        int rx_pin = -1;
        int tx_pin = -1;
        uint32_t nmea_idle_timeout_us = default_nmea_idle_timeout_us;

        bool configure_nmea_output = true;
        Quectel_LC76G_Nmea_Output_Config nmea_output;

        bool configure_sbas = false;
        bool sbas_enabled = false;

        bool is_valid() const
        {
            return baud > 0 && rx_pin >= 0 && rx_pin <= 255 && tx_pin >= 0 && tx_pin <= 255 &&
                   nmea_idle_timeout_us > 0 && nmea_idle_timeout_us < 1000000 &&
                   (!configure_nmea_output || nmea_output.is_valid());
        }
    };
}
