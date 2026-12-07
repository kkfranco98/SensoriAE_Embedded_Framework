#include "quectel_L76L_M33_config.hpp"

namespace SensoriAE::Device
{
    namespace
    {
        bool is_valid_dgps_mode(Quectel_L76L_M33_Dgps_Mode mode)
        {
            switch (mode)
            {
            case Quectel_L76L_M33_Dgps_Mode::None:
            case Quectel_L76L_M33_Dgps_Mode::WaasSbas:
                return true;
            default:
                return false;
            }
        }

        bool is_valid_periodic_mode(Quectel_L76L_M33_Periodic_Mode mode)
        {
            switch (mode)
            {
            case Quectel_L76L_M33_Periodic_Mode::Normal:
            case Quectel_L76L_M33_Periodic_Mode::Periodic_Backup:
            case Quectel_L76L_M33_Periodic_Mode::Periodic_Standby:
            case Quectel_L76L_M33_Periodic_Mode::Perpetual_Backup:
            case Quectel_L76L_M33_Periodic_Mode::AlwaysLocate_Standby:
            case Quectel_L76L_M33_Periodic_Mode::AlwaysLocate_Backup:
                return true;
            default:
                return false;
            }
        }
    }

    Quectel_L76L_M33_Nmea_Output_Config Quectel_L76L_M33_Nmea_Output_Config::rmc_vtg_gga()
    {
        Quectel_L76L_M33_Nmea_Output_Config cfg;
        cfg.gll = 0;
        cfg.rmc = 1;
        cfg.vtg = 1;
        cfg.gga = 1;
        cfg.gsa = 0;
        cfg.gsv = 0;
        return cfg;
    }

    Quectel_L76L_M33_Nmea_Output_Config Quectel_L76L_M33_Nmea_Output_Config::rmc_vtg_gga_gsa()
    {
        Quectel_L76L_M33_Nmea_Output_Config cfg = rmc_vtg_gga();
        cfg.gsa = 1;
        return cfg;
    }

    bool Quectel_L76L_M33_Nmea_Output_Config::is_valid() const
    {
        return gll <= 5 && rmc <= 5 && vtg <= 5 &&
               gga <= 5 && gsa <= 5 && gsv <= 5;
    }

    bool Quectel_L76L_M33_Config::is_valid() const
    {
        if (baud == 0 || rx_pin < 0 || rx_pin > 255 || tx_pin < 0 || tx_pin > 255)
            return false;

        if (configure_nmea_output && !nmea_output.is_valid())
            return false;

        if (configure_fix_interval && fix_interval_ms < 200)
            return false;

        if (configure_gnss_search_mode &&
            !gps_enabled &&
            !glonass_enabled &&
            !galileo_enabled &&
            !beidou_enabled &&
            !qzss_enabled)
            return false;

        if (configure_dgps_mode && !is_valid_dgps_mode(dgps_mode))
            return false;

        if (configure_periodic_mode && !is_valid_periodic_mode(periodic_mode))
            return false;

        return true;
    }
}
