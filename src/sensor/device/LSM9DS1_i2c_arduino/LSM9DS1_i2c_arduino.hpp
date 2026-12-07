#pragma once

#include "sensor/device/abstract_device/abstract_device.h"
#include "sensor/subject/include.h"

#define TEMPLATE_INSTANTIATION_MACRO_FOR_LSM9DS1_I2C_ARDUINO                                                  \
    template <typename TYPE_ACCELEROMETER, Measurement_Unit ACCELEROMETER_MEASUREMENT_UNIT, byte ACC_BYTE_ID, \
              typename TYPE_GYROSCOPE, Measurement_Unit GYROSCOPE_MEASUREMENT_UNIT, byte GYRO_BYTE_ID,        \
              typename TYPE_MAGNETOMETER, Measurement_Unit MAGNETOMETER_MEASUREMENT_UNIT, byte MAG_BYTE_ID>

#define TEMPLATE_ARGUMENTS_MACRO_FOR_LSM9DS1_I2C_ARDUINO             \
    TYPE_ACCELEROMETER, ACCELEROMETER_MEASUREMENT_UNIT, ACC_BYTE_ID, \
        TYPE_GYROSCOPE, GYROSCOPE_MEASUREMENT_UNIT, GYRO_BYTE_ID,    \
        TYPE_MAGNETOMETER, MAGNETOMETER_MEASUREMENT_UNIT, MAG_BYTE_ID

#ifdef LSM9DS1_I2C_ARDUINO_LIBRARY_MOUNTED
// #pragma message("\n" BRIGHT_GREEN "✅ LSM9DS1_I2C_ARDUINO_LIBRARY_MOUNTED_SUCCESSFULLY" RESET) //TODO da sistemare

#include <Arduino_LSM9DS1.h>
#ifdef CUSTOM_LSM9DS1_ADDRESS
#undef LSM9DS1_ADDRESS
#define LSM9DS1_ADDRESS (CUSTOM_LSM9DS1_ADDRESS) // TODO da rivedere come farlo
#endif

namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_LSM9DS1_I2C_ARDUINO
    class LSM9DS1_I2C_Arduino : public Dev_stuff::Abstract_Device // TODO da rivedere con single channel subject
    {
        static_assert(ACCELEROMETER_MEASUREMENT_UNIT == Measurement_Unit::acceleration_G or
                          ACCELEROMETER_MEASUREMENT_UNIT == Measurement_Unit::acceleration_METERS_PER_SECOND_SQUARED or
                          ACCELEROMETER_MEASUREMENT_UNIT == Measurement_Unit::acceleration_CENTIMETERS_PER_SECOND_SQUARED or
                          ACCELEROMETER_MEASUREMENT_UNIT == Measurement_Unit::acceleration_MILLIMETERS_PER_SECOND_SQUARED,
                      "LSM9DS1: Accelerometer Measurement Unit pressure not supported");

        static_assert(GYROSCOPE_MEASUREMENT_UNIT == Measurement_Unit::angular_speed_DEGREE_PER_SECOND or
                          GYROSCOPE_MEASUREMENT_UNIT == Measurement_Unit::angular_speed_DEGREE_PER_MINUTE or
                          GYROSCOPE_MEASUREMENT_UNIT == Measurement_Unit::angular_speed_RADIAN_PER_SECOND,
                      "\nLSM9DS1: Gyroscope Measurement Unit temperature not supported");

        static_assert(MAGNETOMETER_MEASUREMENT_UNIT == Measurement_Unit::magnetic_field_TESLA or
                          MAGNETOMETER_MEASUREMENT_UNIT == Measurement_Unit::magnetic_field_MILLI_TESLA or
                          MAGNETOMETER_MEASUREMENT_UNIT == Measurement_Unit::magnetic_field_MICRO_TESLA or
                          MAGNETOMETER_MEASUREMENT_UNIT == Measurement_Unit::magnetic_field_GAUSS, // 1 Gauss = 100 µT
                      "LSM9DS1: Magnetometer Measurement Unit magnetic field not supported");

    protected:
        // TODO aggiungere temp

        LSM9DS1Class _imu_instance;

        bool _is_initialized;

        bool _enable_accelerometer_notify,
            _enable_gyroscope_notify,
            _enable_magnetometer_notify;

        using Class_Accelerometer_Channel = Subject::Single_Channel_Subject<Samples::_3_Axis_Sample<TYPE_ACCELEROMETER, ACCELEROMETER_MEASUREMENT_UNIT>>;
        using Class_Gyroscope_Channel = Subject::Single_Channel_Subject<Samples::_3_Axis_Sample<TYPE_GYROSCOPE, GYROSCOPE_MEASUREMENT_UNIT>>;
        using Class_Magnetometer_Channel = Subject::Single_Channel_Subject<Samples::_3_Axis_Sample<TYPE_MAGNETOMETER, MAGNETOMETER_MEASUREMENT_UNIT>>;
        // TODO aggiungere temperatura

        Class_Accelerometer_Channel _accelerometer_channel;
        Class_Gyroscope_Channel _gyroscope_channel;
        Class_Magnetometer_Channel _magnetometer_channel;

    public:
        // LSM9DS1_I2C_Arduino() = delete;
        LSM9DS1_I2C_Arduino(const LSM9DS1_I2C_Arduino &) = delete;

        LSM9DS1_I2C_Arduino(TwoWire &wire = Wire1);

        bool begin() override;
        void refresh_value() override;

        LSM9DS1Class &get_imu_instance() { return _imu_instance; }

        Class_Accelerometer_Channel &get_accelerometer_channel() { return _accelerometer_channel; }
        Class_Gyroscope_Channel &get_gyroscope_channel() { return _gyroscope_channel; }
        Class_Magnetometer_Channel &get_magnetometer_channel() { return _magnetometer_channel; }

        void set_enable_accelerometer_notify(bool value) { _enable_accelerometer_notify = value; }
        void set_enable_gyroscope_notify(bool value) { _enable_gyroscope_notify = value; }
        void set_enable_magnetometer_notify(bool value) { _enable_magnetometer_notify = value; }
    };
}

#include "LSM9DS1_i2c_arduino.tpp"

#else
namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_LSM9DS1_I2C_ARDUINO
    struct LSM9DS1_I2C_Arduino
    {
        // questo viene valutato solo se la classe viene istanziata
        static void require_macro_defined()
        {
            static_assert(always_false<TYPE_ACCELEROMETER>::value,
                          "\n\n ❌ ⚠️ 🔧 WRONG CONFIGURATION: YOU ARE TRYING TO INSTANTIATE A LSM9DS1 WITHOUT DEFINING IT IN THE SensoriAE_user_configuration.h FILE \n\n");
        }

        // costruttore
        LSM9DS1_I2C_Arduino(...)
        {
            require_macro_defined(); // genera errore subito se la classe viene istanziata
        }
    };
}

#endif

#undef TEMPLATE_INSTANTIATION_MACRO_FOR_LSM9DS1_I2C_ARDUINO
#undef TEMPLATE_ARGUMENTS_MACRO_FOR_LSM9DS1_I2C_ARDUINO