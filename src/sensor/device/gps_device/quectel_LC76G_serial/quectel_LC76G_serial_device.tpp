#pragma once

#ifdef QUECTEL_LC76G_TINY_GPS_PLUS_LIBRARY_MOUNTED

#include "quectel_LC76G_serial_device.hpp"
#include "../gps_debug.hpp"
#include "../pair/pair_command.hpp"

#include <cstdio>

namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    Quectel_LC76G_Serial<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>::Quectel_LC76G_Serial(
        HardwareSerial &serial, uint32_t baud_rate, uint8_t rx_pin, uint8_t tx_pin)
        : Generic_GPS_Device<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>(
              serial, baud_rate, rx_pin, tx_pin)
    {
        // Allow short gaps between sentences in a burst even at 115200 baud.
        this->_nmea_idle_timeout_us = Quectel_LC76G_Config::default_nmea_idle_timeout_us;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    bool Quectel_LC76G_Serial<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>::begin()
    {
        Quectel_LC76G_Config config;
        config.baud = this->_baud_rate;
        config.rx_pin = this->_rx_micro;
        config.tx_pin = this->_tx_micro;
        return begin(config);
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    bool Quectel_LC76G_Serial<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>::begin(const Quectel_LC76G_Config &config)
    {
        if (!config.is_valid())
        {
            SENSORIAE_GPS_DBG_PRINTLN("[GPS CFG] invalid LC76G config");
            return false;
        }

        this->_baud_rate = config.baud;
        this->_rx_micro = static_cast<uint8_t>(config.rx_pin);
        this->_tx_micro = static_cast<uint8_t>(config.tx_pin);
        this->_nmea_idle_timeout_us = config.nmea_idle_timeout_us;

        SENSORIAE_GPS_DBG("[GPS CFG] LC76G baud=%lu rx=%d tx=%d idle_us=%lu\n",
                          static_cast<unsigned long>(config.baud), config.rx_pin, config.tx_pin,
                          static_cast<unsigned long>(config.nmea_idle_timeout_us));
        this->_attached_serial.begin(config.baud, SERIAL_8N1, config.rx_pin, config.tx_pin);
        return apply_config(config);
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    void Quectel_LC76G_Serial<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>::begin_for_specific_gps_type_code()
    {
        (void)apply_config(Quectel_LC76G_Config{});
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    bool Quectel_LC76G_Serial<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>::apply_config(
        const Quectel_LC76G_Config &config)
    {
        // Read the GGA output rate to check that the module has finished starting up.
        bool responding = false;
        for (unsigned attempt = 0; attempt < 3 && !responding; ++attempt)
        {
            if (attempt > 0)
                delay(100);
            responding = PAIR::send_command(this->_attached_serial, 63, "0");
        }

        if (!responding)
            return false;

        if (config.configure_nmea_output)
        {
            const auto &output = config.nmea_output;
            // The array order corresponds to the PAIR062 NMEA sentence IDs.
            const uint8_t rates[] = {output.gga, output.gll, output.gsa, output.gsv, output.rmc, output.vtg};
            for (unsigned sentence = 0; sentence < sizeof(rates); ++sentence)
            {
                char parameters[8];
                std::snprintf(parameters, sizeof(parameters), "%u,%u", sentence, static_cast<unsigned>(rates[sentence]));
                if (!PAIR::send_command(this->_attached_serial, 62, parameters))
                    return false;
            }
        }

        if (config.configure_sbas)
        {
            const bool enabled = config.sbas_enabled;
            if (!PAIR::send_command(this->_attached_serial, 410, enabled ? "1" : "0") ||
                !PAIR::send_command(this->_attached_serial, 400, enabled ? "2" : "0"))
                return false;
        }

        return true;
    }
}

#endif
