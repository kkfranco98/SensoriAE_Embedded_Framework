#pragma once

#ifdef LSM9DS1_I2C_ARDUINO_LIBRARY_MOUNTED

#include "LSM9DS1_i2c_arduino.hpp"

namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_LSM9DS1_I2C_ARDUINO
    LSM9DS1_I2C_Arduino<TEMPLATE_ARGUMENTS_MACRO_FOR_LSM9DS1_I2C_ARDUINO>::LSM9DS1_I2C_Arduino(
        TwoWire &wire) : _imu_instance(wire),
                         _is_initialized(false),
                         _enable_accelerometer_notify(true), _enable_gyroscope_notify(true), _enable_magnetometer_notify(true) {}

    TEMPLATE_INSTANTIATION_MACRO_FOR_LSM9DS1_I2C_ARDUINO
    bool LSM9DS1_I2C_Arduino<TEMPLATE_ARGUMENTS_MACRO_FOR_LSM9DS1_I2C_ARDUINO>::begin()
    {
        _is_initialized = this->_imu_instance.begin();

        return _is_initialized;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_LSM9DS1_I2C_ARDUINO
    void LSM9DS1_I2C_Arduino<TEMPLATE_ARGUMENTS_MACRO_FOR_LSM9DS1_I2C_ARDUINO>::refresh_value() // TODO da testare
    {
        if (!_is_initialized)
        {
            SensoriAE_WARN("LSM9DS1_I2C_Arduino: you must call begin() before calling refresh_value()");
            return;
        }

        if (this->_imu_instance.accelerationAvailable() and this->_enable_accelerometer_notify)
        {
            bool accelerometer_notify_handled = false;
            uint64_t accelerometer_timestamp = SensoriAE::Time::Micros_Timer::get_micros();

            SensoriAE::_3_Axis_Value<float> _3_Axis_value_accelerometer; // la classe ci da float quindi il cast si fa dopo
            this->_imu_instance.readAcceleration(_3_Axis_value_accelerometer[0], _3_Axis_value_accelerometer[1], _3_Axis_value_accelerometer[2]);

            switch (ACCELEROMETER_MEASUREMENT_UNIT)
            {
            case Measurement_Unit::acceleration_CENTIMETERS_PER_SECOND_SQUARED:
                accelerometer_notify_handled =
                    this->_accelerometer_channel.publish(Samples::_3_Axis_Sample<TYPE_ACCELEROMETER, // TODO da modificare per accettare queste operazioni con N>1
                                                                                 ACCELEROMETER_MEASUREMENT_UNIT>(9.80665 * 100.0 * _3_Axis_value_accelerometer,
                                                                                                                 accelerometer_timestamp,
                                                                                                                 ACC_BYTE_ID));
                break;

            case Measurement_Unit::acceleration_METERS_PER_SECOND_SQUARED:
                accelerometer_notify_handled =
                    this->_accelerometer_channel.publish(Samples::_3_Axis_Sample<TYPE_ACCELEROMETER,
                                                                                 ACCELEROMETER_MEASUREMENT_UNIT>(9.80665 * _3_Axis_value_accelerometer,
                                                                                                                 accelerometer_timestamp,
                                                                                                                 ACC_BYTE_ID));
                break;

            case Measurement_Unit::acceleration_G:
                accelerometer_notify_handled =
                    this->_accelerometer_channel.publish(Samples::_3_Axis_Sample<TYPE_ACCELEROMETER,
                                                                                 ACCELEROMETER_MEASUREMENT_UNIT>(_3_Axis_value_accelerometer,
                                                                                                                 accelerometer_timestamp,
                                                                                                                 ACC_BYTE_ID));
                break;

            default:
                SensoriAE_PANIC("😕 LSM9DS1_I2C_Arduino: acceleration measurement unit not supported");
                break;
            }

            if (!accelerometer_notify_handled)
                SensoriAE_WARN("👋🧐 LSM9DS1_I2C_Arduino: accelerometer does not have any attached observer, you can disable accelerometer notify");
        }

        if (this->_imu_instance.gyroscopeAvailable() and this->_enable_gyroscope_notify)
        {
            bool gyroscope_notify_handled = false;
            uint64_t gyroscope_timestamp = SensoriAE::Time::Micros_Timer::get_micros();

            SensoriAE::N_Axis_Value<float, 3> _3_Axis_value_gyroscope; // la classe ci da float quindi il cast si fa dopo
            this->_imu_instance.readGyroscope(_3_Axis_value_gyroscope[0], _3_Axis_value_gyroscope[1], _3_Axis_value_gyroscope[2]);

            switch (GYROSCOPE_MEASUREMENT_UNIT)
            {
            case Measurement_Unit::angular_speed_DEGREE_PER_SECOND:
                gyroscope_notify_handled =
                    this->_gyroscope_channel.publish(Samples::_3_Axis_Sample<TYPE_GYROSCOPE,
                                                                             GYROSCOPE_MEASUREMENT_UNIT>(_3_Axis_value_gyroscope,
                                                                                                         gyroscope_timestamp,
                                                                                                         GYRO_BYTE_ID));
                break;

            case Measurement_Unit::angular_speed_DEGREE_PER_MINUTE:
                gyroscope_notify_handled =
                    this->_gyroscope_channel.publish(Samples::_3_Axis_Sample<TYPE_GYROSCOPE,
                                                                             GYROSCOPE_MEASUREMENT_UNIT>(60.0 * _3_Axis_value_gyroscope,
                                                                                                         gyroscope_timestamp,
                                                                                                         GYRO_BYTE_ID));
                break;

            case Measurement_Unit::angular_speed_RADIAN_PER_SECOND:
                gyroscope_notify_handled =
                    this->_gyroscope_channel.publish(Samples::_3_Axis_Sample<TYPE_GYROSCOPE,
                                                                             GYROSCOPE_MEASUREMENT_UNIT>(0.01745329251994329576923690768489 * _3_Axis_value_gyroscope,
                                                                                                         gyroscope_timestamp,
                                                                                                         GYRO_BYTE_ID));
                break;

            default:
                SensoriAE_PANIC("😕 LSM9DS1_I2C_Arduino: gyroscope measurement unit not supported");
                break;
            }

            if (!gyroscope_notify_handled)
                SensoriAE_WARN("👋🧐 LSM9DS1_I2C_Arduino: gyroscope does not have any attached observer, you can disable gyroscope notify");
        }

        if (this->_imu_instance.magneticFieldAvailable() and this->_enable_magnetometer_notify)
        {
            bool magnetometer_notify_handled = false;
            uint64_t magnetometer_timestamp = SensoriAE::Time::Micros_Timer::get_micros();

            SensoriAE::_3_Axis_Value<float> _3_Axis_value_magnetometer; // la classe ci da float quindi il cast si fa dopo
            this->_imu_instance.readMagneticField(_3_Axis_value_magnetometer[0], _3_Axis_value_magnetometer[1], _3_Axis_value_magnetometer[2]);

            switch (MAGNETOMETER_MEASUREMENT_UNIT)
            {
            case Measurement_Unit::magnetic_field_TESLA:
                magnetometer_notify_handled =
                    this->_magnetometer_channel.publish(Samples::_3_Axis_Sample<TYPE_MAGNETOMETER,
                                                                                MAGNETOMETER_MEASUREMENT_UNIT>(1e-6 * _3_Axis_value_magnetometer,
                                                                                                               magnetometer_timestamp,
                                                                                                               MAG_BYTE_ID));
                break;

            case Measurement_Unit::magnetic_field_MILLI_TESLA:
                magnetometer_notify_handled =
                    this->_magnetometer_channel.publish(Samples::_3_Axis_Sample<TYPE_MAGNETOMETER,
                                                                                MAGNETOMETER_MEASUREMENT_UNIT>(1e-3 * _3_Axis_value_magnetometer,
                                                                                                               magnetometer_timestamp,
                                                                                                               MAG_BYTE_ID));
                break;

            case Measurement_Unit::magnetic_field_MICRO_TESLA:
                magnetometer_notify_handled =
                    this->_magnetometer_channel.publish(Samples::_3_Axis_Sample<TYPE_MAGNETOMETER,
                                                                                MAGNETOMETER_MEASUREMENT_UNIT>(_3_Axis_value_magnetometer,
                                                                                                               magnetometer_timestamp,
                                                                                                               MAG_BYTE_ID));
                break;

            case Measurement_Unit::magnetic_field_GAUSS:
                magnetometer_notify_handled =
                    this->_magnetometer_channel.publish(Samples::_3_Axis_Sample<TYPE_MAGNETOMETER,
                                                                                MAGNETOMETER_MEASUREMENT_UNIT>(1e-2 * _3_Axis_value_magnetometer,
                                                                                                               magnetometer_timestamp,
                                                                                                               MAG_BYTE_ID));
                break;

            default:
                SensoriAE_PANIC("😕 LSM9DS1_I2C_Arduino: magnetometer measurement unit not supported");
                break;
            }

            if (!magnetometer_notify_handled)
                SensoriAE_WARN("👋🧐 LSM9DS1_I2C_Arduino: magnetometer does not have any attached observer, you can disable magnetometer notify");
        }
    }
}

#endif