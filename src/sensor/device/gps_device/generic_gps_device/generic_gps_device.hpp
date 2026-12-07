#pragma once

#include "sensor/device/abstract_device/abstract_device.h"
#include "sensor/subject/include.h"

#define TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE                                              \
    template <typename TYPE_EPOCH, Measurement_Unit EPOCH_MEASUREMENT_UNIT, byte EPOCH_BYTE_ID,          \
              typename TYPE_LAT_LON, Measurement_Unit LAT_LON_MEASUREMENT_UNIT, byte LAT_LON_BYTE_ID,    \
              typename TYPE_ALTITUDE, Measurement_Unit ALTITUDE_MEASUREMENT_UNIT, byte ALTITUDE_BYTE_ID, \
              typename TYPE_SPEED, Measurement_Unit SPEED_MEASUREMENT_UNIT, byte SPEED_BYTE_ID,          \
              typename TYPE_COURSE, Measurement_Unit COURSE_MEASUREMENT_UNIT, byte COURSE_BYTE_ID,       \
              byte NUMBER_OF_SATELLITES_BYTE_ID, byte HDOP_BYTE_ID, byte PDOP_BYTE_ID, byte VDOP_BYTE_ID>

#define TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE             \
    TYPE_EPOCH, EPOCH_MEASUREMENT_UNIT, EPOCH_BYTE_ID,              \
        TYPE_LAT_LON, LAT_LON_MEASUREMENT_UNIT, LAT_LON_BYTE_ID,    \
        TYPE_ALTITUDE, ALTITUDE_MEASUREMENT_UNIT, ALTITUDE_BYTE_ID, \
        TYPE_SPEED, SPEED_MEASUREMENT_UNIT, SPEED_BYTE_ID,          \
        TYPE_COURSE, COURSE_MEASUREMENT_UNIT, COURSE_BYTE_ID,       \
        NUMBER_OF_SATELLITES_BYTE_ID, HDOP_BYTE_ID,                  \
        PDOP_BYTE_ID, VDOP_BYTE_ID

#ifdef TINY_GPS_PLUS_LIBRARY_MOUNTED
// #pragma message("\n" BRIGHT_GREEN "✅ TINY_GPS_PLUS_LIBRARY_MOUNTED_SUCCESSFULLY" RESET) //TODO da sistemare

#include <TinyGPSPlus.h>
#include "UnixTime.h"
#include "gps_fix.hpp"

#if defined(ARDUINO_ARCH_ESP32)
#define SENSORIAE_HAS_FREERTOS 1
#else
#define SENSORIAE_HAS_FREERTOS 0
#endif

namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    class Generic_GPS_Device : public Dev_stuff::Abstract_Device
    {
        static_assert(EPOCH_MEASUREMENT_UNIT == Measurement_Unit::time_SECONDS or
                          EPOCH_MEASUREMENT_UNIT == Measurement_Unit::time_MILLI_SECONDS or
                          EPOCH_MEASUREMENT_UNIT == Measurement_Unit::time_MICRO_SECONDS,
                      "Generic_GPS_Device: Measurement Unit epoch not supported");

        static_assert(LAT_LON_MEASUREMENT_UNIT == Measurement_Unit::gps_DEGREES,
                      "Generic_GPS_Device: Measurement Unit latitude/longitude not supported");

        static_assert(ALTITUDE_MEASUREMENT_UNIT == Measurement_Unit::distance_METERS or
                          ALTITUDE_MEASUREMENT_UNIT == Measurement_Unit::distance_FEET,
                      "Generic_GPS_Device: Measurement Unit altitude not supported");

        static_assert(SPEED_MEASUREMENT_UNIT == Measurement_Unit::speed_METERS_PER_SECOND or
                          SPEED_MEASUREMENT_UNIT == Measurement_Unit::speed_KILOMETERS_PER_HOUR or
                          SPEED_MEASUREMENT_UNIT == Measurement_Unit::speed_MILES_PER_HOUR or
                          SPEED_MEASUREMENT_UNIT == Measurement_Unit::speed_KNOTS,
                      "Generic_GPS_Device: Measurement Unit speed not supported");

        static_assert(COURSE_MEASUREMENT_UNIT == Measurement_Unit::angle_DEGREE or
                          COURSE_MEASUREMENT_UNIT == Measurement_Unit::angle_RADIAN,
                      "Generic_GPS_Device: Measurement Unit course not supported");

    protected:
        TinyGPSPlus _tiny_gps;
        static constexpr unsigned gsa_talker_count = 4;
        TinyGPSCustom _gsa_pdop[gsa_talker_count];
        TinyGPSCustom _gsa_vdop[gsa_talker_count];

        HardwareSerial _attached_serial;
        uint32_t _baud_rate;
        uint8_t _rx_micro, _tx_micro;

        UnixTime _unixtime_converter; // TODO da rivedere perché ha valori a 32 bit e potrebbe dare problemi quando uso i micro secondi per l'epoch

        uint64_t _last_character_read_us;
        uint64_t _nmea_idle_timeout_us;
        uint32_t _required_fields = GPS_Field::Epoch | GPS_Field::Position;

        static constexpr uint64_t nmea_idle_timeout_for_baud_us(uint32_t baud_rate)
        {
            //* Per trasmettere 1 byte in 8N1 servono 10 bit: 1 di start, 8 di dati e 1 di stop.
            //* Il tempo per byte è 10 / baud_rate in secondi, cioè 10000 / baud_rate in millisecondi.

            //* Il timeout è il tempo massimo di attesa dall'ultimo carattere letto dalla seriale.
            //* Come nel calcolo originale, prendiamo 10 volte il tempo per byte troncato a millisecondi interi.
            //* Convertiamo il risultato in microsecondi e usiamo almeno 10000 µs.
            return baud_rate > 0 && baud_rate <= 10000 ? (10000 / baud_rate) * 10000ULL : 10000ULL;
        }

        //! ----- channels -----
        using Class_Epoch_Channel =
            Subject::Single_Channel_Subject<Samples::Scalar_Sample<TYPE_EPOCH, EPOCH_MEASUREMENT_UNIT>>;

        using Class_Latitude_Longitude_Channel =
            Subject::Single_Channel_Subject<Samples::N_Axis_Sample<TYPE_LAT_LON, LAT_LON_MEASUREMENT_UNIT, 2>>;

        using Class_Altitude_Channel =
            Subject::Single_Channel_Subject<Samples::Scalar_Sample<TYPE_ALTITUDE, ALTITUDE_MEASUREMENT_UNIT>>;

        using Class_Speed_Channel =
            Subject::Single_Channel_Subject<Samples::Scalar_Sample<TYPE_SPEED, SPEED_MEASUREMENT_UNIT>>;

        using Class_Course_Channel =
            Subject::Single_Channel_Subject<Samples::Scalar_Sample<TYPE_COURSE, COURSE_MEASUREMENT_UNIT>>;

        using Class_Number_Of_Satellites_Channel =
            Subject::Single_Channel_Subject<
                Samples::Scalar_Sample<uint16_t, Measurement_Unit::none_DIMENSIONLESS>>;

        using Class_HDOP_Channel =
            Subject::Single_Channel_Subject<
                Samples::Scalar_Sample<float, Measurement_Unit::none_DIMENSIONLESS>>;

        using Class_PDOP_Channel =
            Subject::Single_Channel_Subject<
                Samples::Scalar_Sample<float, Measurement_Unit::none_DIMENSIONLESS>>;

        using Class_VDOP_Channel =
            Subject::Single_Channel_Subject<
                Samples::Scalar_Sample<float, Measurement_Unit::none_DIMENSIONLESS>>;

        Class_Epoch_Channel _epoch_channel;
        Class_Latitude_Longitude_Channel _lat_lon_channel;
        Class_Altitude_Channel _altitude_channel;
        Class_Speed_Channel _speed_channel;
        Class_Course_Channel _course_channel;

        Class_Number_Of_Satellites_Channel _number_of_satellites_channel;
        Class_HDOP_Channel _hdop_channel;
        Class_PDOP_Channel _pdop_channel;
        Class_VDOP_Channel _vdop_channel;

        SemaphoreHandle_t _semaphore_for_notify = nullptr;

    public:
        Generic_GPS_Device(HardwareSerial &temp_serial,
                           uint32_t baud_rate,
                           uint8_t rx_micro, uint8_t tx_micro) : _attached_serial(temp_serial),
                                                                 _baud_rate(baud_rate),
                                                                 _rx_micro(rx_micro),
                                                                 _tx_micro(tx_micro),

                                                                 _unixtime_converter(0),
                                                                 _nmea_idle_timeout_us(nmea_idle_timeout_for_baud_us(baud_rate))

        {
            const char *gsa_names[gsa_talker_count] = {"GPGSA", "GLGSA", "GAGSA", "GNGSA"};
            for (unsigned i = 0; i < gsa_talker_count; ++i)
            {
                _gsa_pdop[i].begin(_tiny_gps, gsa_names[i], 15);
                _gsa_vdop[i].begin(_tiny_gps, gsa_names[i], 17);
            }
        }

#if SENSORIAE_HAS_FREERTOS
        void set_semaphore(SemaphoreHandle_t &semaphore) { _semaphore_for_notify = semaphore; }
#endif

        bool begin() override;
        void refresh_value() override;
        void refresh_value(uint64_t sample_reference_boot_us);

        // Configure before starting acquisition. Epoch supplies the UTC reference for the fix.
        void set_required_fields(uint32_t fields) { _required_fields = fields | GPS_Field::Epoch; }

        virtual void begin_for_specific_gps_type_code() = 0; //! da implementare nelle classi concrete

        Class_Epoch_Channel &get_epoch_channel() { return _epoch_channel; };
        Class_Latitude_Longitude_Channel &get_lat_lon_channel() { return _lat_lon_channel; };
        Class_Altitude_Channel &get_altitude_channel() { return _altitude_channel; };
        Class_Speed_Channel &get_speed_channel() { return _speed_channel; };
        Class_Course_Channel &get_course_channel() { return _course_channel; };

        Class_Number_Of_Satellites_Channel &get_number_of_satellites_channel() { return _number_of_satellites_channel; };
        Class_HDOP_Channel &get_hdop_channel() { return _hdop_channel; };
        Class_PDOP_Channel &get_pdop_channel() { return _pdop_channel; };
        Class_VDOP_Channel &get_vdop_channel() { return _vdop_channel; };

        HardwareSerial &get_attached_serial() { return _attached_serial; }; // TODO da cambiare con stream

    protected:
        void sendPMTKCommand(const char *command)
        {
            _attached_serial.print(command);
            _attached_serial.print("\r\n");
        }

    private:
        void publish_fix(const GPS_Detail::Pending_GPS_Fix &fix, uint32_t fields, uint64_t sample_time_us);
    };
}

#include "generic_gps_device.tpp"

#else

namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    struct Generic_GPS_Device
    {
        static void require_macro_defined()
        {
            static_assert(always_false<TYPE_EPOCH>::value,
                          "\n\n ❌ ⚠️ 🔧 WRONG CONFIGURATION: YOU ARE TRYING TO INSTANTIATE A TINYGPS_OBJECT WITHOUT DEFINING IT IN THE SensoriAE_user_configuration.h FILE \n\n");
        }

        Generic_GPS_Device(...)
        {
            require_macro_defined(); // genera errore subito se la classe viene istanziata
        }
    };
}

#endif
