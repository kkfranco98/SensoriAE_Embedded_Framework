#include "generic_gps_device.hpp"

#include "SensoriAE_configuration/SensoriAE_configuration.h"
#include "../gps_debug.hpp"

namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    bool Generic_GPS_Device<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>::begin()
    {
        delay(100);
        _attached_serial.begin(_baud_rate, SERIAL_8N1, _rx_micro, _tx_micro);
        delay(100);

        this->begin_for_specific_gps_type_code(); //! da implementare nelle classi concrete

        delay(100);

        return true;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    void Generic_GPS_Device<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>::refresh_value()
    {
        this->refresh_value(SensoriAE::Time::Micros_Timer::get_micros());
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    void Generic_GPS_Device<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>::refresh_value(uint64_t sample_reference_boot_us)
    {
        if (!_attached_serial.available())
            return;

        GPS_Detail::Pending_GPS_Fix fix;
        GPS_Detail::NMEA_Terms terms;
        _last_character_read_us = Time::Micros_Timer::get_micros();

        while (Time::Micros_Timer::get_micros() - _last_character_read_us < _nmea_idle_timeout_us)
        {
            if (_attached_serial.available())
            {
                _last_character_read_us = Time::Micros_Timer::get_micros();

                const char c = _attached_serial.read();
                GPS_Debug::print_rx_char(c);
                terms.read(c);
                if (_tiny_gps.encode(c))
                {
                    fix.collect(_tiny_gps, terms, _unixtime_converter);
                    for (unsigned i = 0; i < gsa_talker_count; ++i)
                    {
                        fix.pdop.collect(_gsa_pdop[i], terms.has(15), i + 1);
                        fix.vdop.collect(_gsa_vdop[i], terms.has(17), i + 1);
                    }
                    terms = GPS_Detail::NMEA_Terms{};
                }
            }
            else
            {
                vTaskDelay(pdMS_TO_TICKS(1));
            }
        }

        const uint32_t fields = fix.available_fields();
        if ((fields & _required_fields) != _required_fields)
            return;

#if SENSORIAE_HAS_FREERTOS
        const auto semaphore = _semaphore_for_notify;
        if (semaphore != nullptr && xSemaphoreTake(semaphore, 1000 / portTICK_PERIOD_MS) != pdTRUE)
        {
            SensoriAE_WARN("Warning: GPS semaphore not taken");
            return;
        }
#endif

        publish_fix(fix, fields, sample_reference_boot_us);

#if SENSORIAE_HAS_FREERTOS
        if (semaphore != nullptr)
            xSemaphoreGive(semaphore);
#endif
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_GENERIC_GPS_DEVICE
    void Generic_GPS_Device<TEMPLATE_ARGUMENTS_MACRO_FOR_GENERIC_GPS_DEVICE>::publish_fix(
        const GPS_Detail::Pending_GPS_Fix &fix, uint32_t fields, uint64_t sample_time_us)
    {
        //! ----- epoch notify -----
        switch (EPOCH_MEASUREMENT_UNIT)
        {
        case Measurement_Unit::time_SECONDS:
            _epoch_channel.publish(Samples::Scalar_Sample<TYPE_EPOCH, EPOCH_MEASUREMENT_UNIT>(fix.epoch, sample_time_us, EPOCH_BYTE_ID));
            break;

        case Measurement_Unit::time_MILLI_SECONDS:
            _epoch_channel.publish(Samples::Scalar_Sample<TYPE_EPOCH, EPOCH_MEASUREMENT_UNIT>(fix.epoch * 1000, sample_time_us, EPOCH_BYTE_ID));
            break;

        case Measurement_Unit::time_MICRO_SECONDS:
            _epoch_channel.publish(Samples::Scalar_Sample<TYPE_EPOCH, EPOCH_MEASUREMENT_UNIT>(fix.epoch * 1000000, sample_time_us, EPOCH_BYTE_ID));
            break;

        default:
            SensoriAE_PANIC("Panic Error in Generic_GPS_Device: Epoch measurement unit not supported");
            break;
        }

        //! ----- latitude and longitude notify -----
        if (fields & GPS_Field::Position)
        {
            const auto &location = fix.location();
            _lat_lon_channel.publish(
                Samples::N_Axis_Sample<TYPE_LAT_LON, LAT_LON_MEASUREMENT_UNIT, 2>(
                    N_Axis_Value<TYPE_LAT_LON, 2>(location.latitude, location.longitude), sample_time_us, LAT_LON_BYTE_ID));
        }

        //! ----- altitude notify -----
        if (fields & GPS_Field::Altitude)
        {
            switch (ALTITUDE_MEASUREMENT_UNIT)
            {
            case Measurement_Unit::distance_FEET:
                _altitude_channel.publish(Samples::Scalar_Sample<TYPE_ALTITUDE, ALTITUDE_MEASUREMENT_UNIT>(
                    _GPS_FEET_PER_METER * fix.altitude / 100.0, sample_time_us, ALTITUDE_BYTE_ID));
                break;

            case Measurement_Unit::distance_METERS:
                _altitude_channel.publish(Samples::Scalar_Sample<TYPE_ALTITUDE, ALTITUDE_MEASUREMENT_UNIT>(
                    fix.altitude / 100.0, sample_time_us, ALTITUDE_BYTE_ID));
                break;

            default:
                SensoriAE_PANIC("Panic Error in Generic_GPS_Device: Altitude measurement unit not supported");
                break;
            }
        }

        //! ----- speed notify -----
        if (fields & GPS_Field::Speed)
        {
            switch (SPEED_MEASUREMENT_UNIT)
            {
            case Measurement_Unit::speed_KNOTS:
                _speed_channel.publish(Samples::Scalar_Sample<TYPE_SPEED, SPEED_MEASUREMENT_UNIT>(
                    fix.speed / 100.0, sample_time_us, SPEED_BYTE_ID));
                break;

            case Measurement_Unit::speed_METERS_PER_SECOND:
                _speed_channel.publish(Samples::Scalar_Sample<TYPE_SPEED, SPEED_MEASUREMENT_UNIT>(
                    _GPS_MPS_PER_KNOT * fix.speed / 100.0, sample_time_us, SPEED_BYTE_ID));
                break;

            case Measurement_Unit::speed_KILOMETERS_PER_HOUR:
                _speed_channel.publish(Samples::Scalar_Sample<TYPE_SPEED, SPEED_MEASUREMENT_UNIT>(
                    _GPS_KMPH_PER_KNOT * fix.speed / 100.0, sample_time_us, SPEED_BYTE_ID));
                break;

            case Measurement_Unit::speed_MILES_PER_HOUR:
                _speed_channel.publish(Samples::Scalar_Sample<TYPE_SPEED, SPEED_MEASUREMENT_UNIT>(
                    _GPS_MPH_PER_KNOT * fix.speed / 100.0, sample_time_us, SPEED_BYTE_ID));
                break;

            default:
                SensoriAE_PANIC("Panic Error in Generic_GPS_Device: Speed measurement unit not supported");
                break;
            }
        }

        if (fields & GPS_Field::Satellites)
            _number_of_satellites_channel.publish(
                Samples::Scalar_Sample<uint16_t, Measurement_Unit::none_DIMENSIONLESS>(
                    fix.satellites, sample_time_us, NUMBER_OF_SATELLITES_BYTE_ID));

        if (fields & GPS_Field::HDOP)
            _hdop_channel.publish(Samples::Scalar_Sample<float, Measurement_Unit::none_DIMENSIONLESS>(
                fix.hdop, sample_time_us, HDOP_BYTE_ID));

        if (fields & GPS_Field::PDOP)
            _pdop_channel.publish(Samples::Scalar_Sample<float, Measurement_Unit::none_DIMENSIONLESS>(
                fix.pdop.value, sample_time_us, PDOP_BYTE_ID));

        if (fields & GPS_Field::VDOP)
            _vdop_channel.publish(Samples::Scalar_Sample<float, Measurement_Unit::none_DIMENSIONLESS>(
                fix.vdop.value, sample_time_us, VDOP_BYTE_ID));

        //! ----- course notify -----
        if (fields & GPS_Field::Course)
        {
            switch (COURSE_MEASUREMENT_UNIT)
            {
            case Measurement_Unit::angle_DEGREE:
                _course_channel.publish(Samples::Scalar_Sample<TYPE_COURSE, COURSE_MEASUREMENT_UNIT>(
                    fix.course / 100.0, sample_time_us, COURSE_BYTE_ID));
                break;

            case Measurement_Unit::angle_RADIAN:
                _course_channel.publish(Samples::Scalar_Sample<TYPE_COURSE, COURSE_MEASUREMENT_UNIT>(
                    radians(fix.course / 100.0), sample_time_us, COURSE_BYTE_ID));
                break;

            default:
                SensoriAE_PANIC("Panic Error in Generic_GPS_Device: Course measurement unit not supported");
                break;
            }
        }
    }
}
