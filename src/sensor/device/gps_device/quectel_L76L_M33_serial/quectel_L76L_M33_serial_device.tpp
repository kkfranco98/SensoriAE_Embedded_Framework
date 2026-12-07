#include "quectel_L76L_M33_serial_device.hpp"

#include "../gps_debug.hpp"
#include "../pmtk/pmtk_builder.hpp"

#include <cstdio>
#include <cstring>

namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    Quectel_L76L_M33_Serial<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>::Quectel_L76L_M33_Serial(
        HardwareSerial &temp_serial,
        uint32_t baud_rate,
        uint8_t rx_micro,
        uint8_t tx_micro) : Generic_GPS_Device<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>(temp_serial,
                                                                                                 baud_rate,
                                                                                                 rx_micro,
                                                                                                 tx_micro)
    {
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    bool Quectel_L76L_M33_Serial<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>::begin()
    {
        Quectel_L76L_M33_Config cfg;
        cfg.baud = this->_baud_rate;
        cfg.rx_pin = this->_rx_micro;
        cfg.tx_pin = this->_tx_micro;
        return begin(cfg);
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    bool Quectel_L76L_M33_Serial<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>::begin(const Quectel_L76L_M33_Config &cfg)
    {
        if (!cfg.is_valid())
        {
            SENSORIAE_GPS_DBG_PRINTLN("[GPS CFG] invalid config");
            return false;
        }

        SENSORIAE_GPS_DBG("[GPS CFG] baud=%lu rx=%d tx=%d fix={apply:%u,ms:%u} nmea={apply:%u,gll:%u,rmc:%u,vtg:%u,gga:%u,gsa:%u,gsv:%u} gnss={apply:%u,gps:%u,glonass:%u,galileo:%u,beidou:%u,qzss:%u} sbas={apply:%u,en:%u} dgps={apply:%u,mode:%u} periodic={apply:%u,mode:%u} aic={apply:%u,en:%u}\n",
                          static_cast<unsigned long>(cfg.baud),
                          cfg.rx_pin,
                          cfg.tx_pin,
                          cfg.configure_fix_interval ? 1u : 0u,
                          static_cast<unsigned>(cfg.fix_interval_ms),
                          cfg.configure_nmea_output ? 1u : 0u,
                          static_cast<unsigned>(cfg.nmea_output.gll),
                          static_cast<unsigned>(cfg.nmea_output.rmc),
                          static_cast<unsigned>(cfg.nmea_output.vtg),
                          static_cast<unsigned>(cfg.nmea_output.gga),
                          static_cast<unsigned>(cfg.nmea_output.gsa),
                          static_cast<unsigned>(cfg.nmea_output.gsv),
                          cfg.configure_gnss_search_mode ? 1u : 0u,
                          cfg.gps_enabled ? 1u : 0u,
                          cfg.glonass_enabled ? 1u : 0u,
                          cfg.galileo_enabled ? 1u : 0u,
                          cfg.beidou_enabled ? 1u : 0u,
                          cfg.qzss_enabled ? 1u : 0u,
                          cfg.configure_sbas ? 1u : 0u,
                          cfg.sbas_enabled ? 1u : 0u,
                          cfg.configure_dgps_mode ? 1u : 0u,
                          static_cast<unsigned>(cfg.dgps_mode),
                          cfg.configure_periodic_mode ? 1u : 0u,
                          static_cast<unsigned>(cfg.periodic_mode),
                          cfg.configure_aic ? 1u : 0u,
                          cfg.aic_enabled ? 1u : 0u);

        this->_baud_rate = cfg.baud;
        this->_rx_micro = static_cast<uint8_t>(cfg.rx_pin);
        this->_tx_micro = static_cast<uint8_t>(cfg.tx_pin);
        this->_nmea_idle_timeout_us = this->nmea_idle_timeout_for_baud_us(cfg.baud);

        delay(100);
        this->_attached_serial.begin(cfg.baud, SERIAL_8N1, cfg.rx_pin, cfg.tx_pin);
        delay(100);

        drain_serial();
        if (!apply_config(cfg))
            return false;
        drain_serial();

        delay(100);
        return true;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    void Quectel_L76L_M33_Serial<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>::begin_for_specific_gps_type_code()
    {
        Quectel_L76L_M33_Config cfg;
        cfg.baud = this->_baud_rate;
        cfg.rx_pin = this->_rx_micro;
        cfg.tx_pin = this->_tx_micro;
        (void)apply_config(cfg);
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    bool Quectel_L76L_M33_Serial<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>::apply_config(const Quectel_L76L_M33_Config &cfg)
    {
        if (cfg.configure_periodic_mode && !apply_periodic_mode(cfg.periodic_mode))
            return false;

        if (cfg.configure_fix_interval && !apply_fix_interval_ms(cfg.fix_interval_ms))
            return false;

        if (cfg.configure_gnss_search_mode &&
            !apply_gnss_search_mode(cfg.gps_enabled,
                                    cfg.glonass_enabled,
                                    cfg.galileo_enabled,
                                    cfg.beidou_enabled,
                                    cfg.qzss_enabled))
            return false;

        if (cfg.configure_sbas && !apply_sbas_enabled(cfg.sbas_enabled))
            return false;

        if (cfg.configure_dgps_mode && !apply_dgps_mode(cfg.dgps_mode))
            return false;

        if (cfg.configure_aic && !apply_aic_enabled(cfg.aic_enabled))
            return false;

        if (cfg.configure_nmea_output && !apply_nmea_output(cfg.nmea_output))
            return false;

        return true;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    bool Quectel_L76L_M33_Serial<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>::apply_nmea_output(const Quectel_L76L_M33_Nmea_Output_Config &cfg)
    {
        char body[96];
        const int len = std::snprintf(body,
                                      sizeof(body),
                                      "PMTK314,%u,%u,%u,%u,%u,%u,0,0,0,0,0,0,0,0,0,0,0,0,0",
                                      (unsigned)cfg.gll,
                                      (unsigned)cfg.rmc,
                                      (unsigned)cfg.vtg,
                                      (unsigned)cfg.gga,
                                      (unsigned)cfg.gsa,
                                      (unsigned)cfg.gsv);

        return len > 0 && static_cast<size_t>(len) < sizeof(body) && send_pmtk_body(body);
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    bool Quectel_L76L_M33_Serial<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>::apply_fix_interval_ms(uint16_t interval_ms)
    {
        char body[24];
        const int len = std::snprintf(body, sizeof(body), "PMTK220,%u", (unsigned)interval_ms);
        return len > 0 && static_cast<size_t>(len) < sizeof(body) && send_pmtk_body(body);
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    bool Quectel_L76L_M33_Serial<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>::apply_gnss_search_mode(
        bool gps_enabled,
        bool glonass_enabled,
        bool galileo_enabled,
        bool beidou_enabled,
        bool qzss_enabled)
    {
        char body[32];
        const int len = std::snprintf(body,
                                      sizeof(body),
                                      "PMTK353,%u,%u,%u,%u,%u",
                                      gps_enabled ? 1u : 0u,
                                      glonass_enabled ? 1u : 0u,
                                      galileo_enabled ? 1u : 0u,
                                      beidou_enabled ? 1u : 0u,
                                      qzss_enabled ? 1u : 0u);

        return len > 0 && static_cast<size_t>(len) < sizeof(body) && send_pmtk_body(body);
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    bool Quectel_L76L_M33_Serial<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>::apply_sbas_enabled(bool enabled)
    {
        char body[16];
        const int len = std::snprintf(body, sizeof(body), "PMTK313,%u", enabled ? 1u : 0u);
        return len > 0 && static_cast<size_t>(len) < sizeof(body) && send_pmtk_body(body);
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    bool Quectel_L76L_M33_Serial<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>::apply_dgps_mode(
        Quectel_L76L_M33_Dgps_Mode mode)
    {
        char body[16];
        const int len = std::snprintf(body, sizeof(body), "PMTK301,%u", static_cast<unsigned>(mode));
        return len > 0 && static_cast<size_t>(len) < sizeof(body) && send_pmtk_body(body);
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    bool Quectel_L76L_M33_Serial<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>::apply_periodic_mode(
        Quectel_L76L_M33_Periodic_Mode mode)
    {
        char body[16];
        const int len = std::snprintf(body, sizeof(body), "PMTK225,%u", static_cast<unsigned>(mode));
        return len > 0 && static_cast<size_t>(len) < sizeof(body) && send_pmtk_body(body);
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    bool Quectel_L76L_M33_Serial<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>::apply_aic_enabled(bool enabled)
    {
        char body[16];
        const int len = std::snprintf(body, sizeof(body), "PMTK286,%u", enabled ? 1u : 0u);
        return len > 0 && static_cast<size_t>(len) < sizeof(body) && send_pmtk_body(body);
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    bool Quectel_L76L_M33_Serial<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>::send_pmtk_body(const char *body)
    {
        char command[128];
        if (!PMTK::build_command(body, command, sizeof(command)))
            return false;

        const size_t len = std::strlen(command);
        GPS_Debug::print_tx_command(command);

        const size_t written = this->_attached_serial.write(reinterpret_cast<const uint8_t *>(command), len);
        if (written != len)
            SENSORIAE_GPS_DBG("[GPS TX] write failed written=%u len=%u\n",
                              static_cast<unsigned>(written),
                              static_cast<unsigned>(len));

        return written == len;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    void Quectel_L76L_M33_Serial<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>::drain_serial(uint32_t max_duration_ms)
    {
        const uint32_t start_ms = millis();
        while ((millis() - start_ms) < max_duration_ms)
        {
            bool drained_any = false;
            while (this->_attached_serial.available())
            {
                const char c = this->_attached_serial.read();
                GPS_Debug::print_rx_char(c);
                drained_any = true;
            }

            if (!drained_any)
                delay(1);
        }
    }
}
