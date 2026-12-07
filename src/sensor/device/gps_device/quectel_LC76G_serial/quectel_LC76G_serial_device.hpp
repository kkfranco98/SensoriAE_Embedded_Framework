#pragma once

#include "SensoriAE_configuration/SensoriAE_configuration.h"
#include "../generic_gps_device/generic_gps_device.hpp"

#ifdef QUECTEL_LC76G_TINY_GPS_PLUS_LIBRARY_MOUNTED

#include "quectel_LC76G_config.hpp"

namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    class Quectel_LC76G_Serial : public Generic_GPS_Device<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>
    {
    public:
        Quectel_LC76G_Serial(HardwareSerial &serial, uint8_t rx_pin, uint8_t tx_pin)
            : Quectel_LC76G_Serial(serial, Quectel_LC76G_Config::default_baud, rx_pin, tx_pin)
        {
        }

        Quectel_LC76G_Serial(HardwareSerial &serial, uint32_t baud_rate, uint8_t rx_pin, uint8_t tx_pin);

        bool begin() override;
        bool begin(const Quectel_LC76G_Config &config);
        void begin_for_specific_gps_type_code() override;

    private:
        bool apply_config(const Quectel_LC76G_Config &config);
    };
}

#include "quectel_LC76G_serial_device.tpp"

#endif
