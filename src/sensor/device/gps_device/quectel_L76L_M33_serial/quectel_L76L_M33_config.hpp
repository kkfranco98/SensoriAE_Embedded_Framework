#pragma once

#include <Arduino.h>

namespace SensoriAE::Device
{
    enum class Quectel_L76L_M33_Dgps_Mode : uint8_t
    {
        None = 0,
        WaasSbas = 2,
    };

    enum class Quectel_L76L_M33_Periodic_Mode : uint8_t
    {
        Normal = 0,
        Periodic_Backup = 1,
        Periodic_Standby = 2,
        Perpetual_Backup = 4,
        AlwaysLocate_Standby = 8,
        AlwaysLocate_Backup = 9,
    };

    struct Quectel_L76L_M33_Nmea_Output_Config
    {
        uint8_t gll = 0;
        uint8_t rmc = 1;
        uint8_t vtg = 1;
        uint8_t gga = 1;
        uint8_t gsa = 0;
        uint8_t gsv = 0;

        static Quectel_L76L_M33_Nmea_Output_Config rmc_vtg_gga();
        static Quectel_L76L_M33_Nmea_Output_Config rmc_vtg_gga_gsa();
        bool is_valid() const;
    };

    struct Quectel_L76L_M33_Config
    {
        uint32_t baud = 9600;
        int rx_pin = -1;
        int tx_pin = -1;

        bool configure_nmea_output = true;
        Quectel_L76L_M33_Nmea_Output_Config nmea_output =
            Quectel_L76L_M33_Nmea_Output_Config::rmc_vtg_gga();

        bool configure_fix_interval = true;
        uint16_t fix_interval_ms = 1000;

        bool configure_gnss_search_mode = false;
        bool gps_enabled = true;
        bool glonass_enabled = true;
        bool galileo_enabled = false;
        bool beidou_enabled = false;
        bool qzss_enabled = false;

        bool configure_sbas = false;
        bool sbas_enabled = false;

        bool configure_dgps_mode = false;
        Quectel_L76L_M33_Dgps_Mode dgps_mode = Quectel_L76L_M33_Dgps_Mode::None;

        bool configure_periodic_mode = false;
        Quectel_L76L_M33_Periodic_Mode periodic_mode = Quectel_L76L_M33_Periodic_Mode::Normal;

        bool configure_aic = false;
        bool aic_enabled = false;

        bool is_valid() const;
    };
}
