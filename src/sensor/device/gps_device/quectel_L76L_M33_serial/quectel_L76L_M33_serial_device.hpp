#pragma once

#include "../generic_gps_device/generic_gps_device.hpp"

#ifdef QUECTEL_L76L_M33_TINY_GPS_PLUS_LIBRARY_MOUNTED
// #pragma message("\n" BRIGHT_GREEN "✅ QUECTEL_L76L_M33_SERIAL_MOUNTED_SUCCESSFULLY" RESET) //TODO da sistemare

#include "quectel_L76L_M33_config.hpp"

namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE //! è comune con quello astratto
    class Quectel_L76L_M33_Serial : public Generic_GPS_Device<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>
    {
    public:
        Quectel_L76L_M33_Serial(HardwareSerial &temp_serial,
                                uint32_t baud_rate,
                                uint8_t rx_micro,
                                uint8_t tx_micro);

        bool begin() override;
        bool begin(const Quectel_L76L_M33_Config &cfg);

        void begin_for_specific_gps_type_code() override;

    protected:
        bool apply_config(const Quectel_L76L_M33_Config &cfg);
        bool apply_nmea_output(const Quectel_L76L_M33_Nmea_Output_Config &cfg);
        bool apply_fix_interval_ms(uint16_t interval_ms);
        bool apply_gnss_search_mode(bool gps_enabled,
                                    bool glonass_enabled,
                                    bool galileo_enabled,
                                    bool beidou_enabled,
                                    bool qzss_enabled);
        bool apply_sbas_enabled(bool enabled);
        bool apply_dgps_mode(Quectel_L76L_M33_Dgps_Mode mode);
        bool apply_periodic_mode(Quectel_L76L_M33_Periodic_Mode mode);
        bool apply_aic_enabled(bool enabled);
        bool send_pmtk_body(const char *body);
        void drain_serial(uint32_t max_duration_ms = 100);
    };
}

#include "quectel_L76L_M33_serial_device.tpp"

#else

namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    struct Quectel_L76L_M33_Serial
    {
        static void require_macro_defined()
        {
            static_assert(always_false<TYPE_EPOCH>::value,
                          "\n\n ❌ ⚠️ 🔧 WRONG CONFIGURATION: YOU ARE TRYING TO INSTANTIATE A QUECTEL_L76L_M33 WITHOUT DEFINING IT IN THE SensoriAE_user_configuration.h FILE \n\n");
        }

        Quectel_L76L_M33_Serial(...)
        {
            require_macro_defined(); // genera errore subito se la classe viene istanziata
        }
    };
}

#endif
