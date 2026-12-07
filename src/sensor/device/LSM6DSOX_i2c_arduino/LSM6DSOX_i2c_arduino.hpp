#pragma once

#include "SensoriAE_configuration/SensoriAE_configuration.h"
#include "sensor/device/abstract_device/abstract_device.h"

#define TEMPLATE_INSTANTIATION_MACRO_FOR_LSM6DSOX_I2C_ARDUINO                                      \
    template <typename TYPE_ACCELEROMETER, Measurement_Unit ACCELEROMETER_MEASUREMENT_UNIT, byte ACC_BYTE_ID, \
              typename TYPE_GYROSCOPE, Measurement_Unit GYROSCOPE_MEASUREMENT_UNIT, byte GYRO_BYTE_ID>

#define TEMPLATE_ARGUMENTS_MACRO_FOR_LSM6DSOX_I2C_ARDUINO \
    TYPE_ACCELEROMETER, ACCELEROMETER_MEASUREMENT_UNIT, ACC_BYTE_ID, \
        TYPE_GYROSCOPE, GYROSCOPE_MEASUREMENT_UNIT, GYRO_BYTE_ID

#ifdef LSM6DSOX_I2C_ARDUINO_LIBRARY_MOUNTED

#include <Arduino_LSM6DSOX.h>

#include "utility/unit_convert_table.h"

namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_LSM6DSOX_I2C_ARDUINO
    class LSM6DSOX_I2C_Arduino : public Dev_stuff::Abstract_Device
    {
        static_assert(Dev_stuff::unit_convert<Measurement_Unit::acceleration_G, ACCELEROMETER_MEASUREMENT_UNIT>::available,
                      "LSM6DSOX: Accelerometer measurement unit not supported");
        static_assert(Dev_stuff::unit_convert<Measurement_Unit::angular_speed_DEGREE_PER_SECOND, GYROSCOPE_MEASUREMENT_UNIT>::available,
                      "LSM6DSOX: Gyroscope measurement unit not supported");

        using Accelerometer_Sample = Samples::_3_Axis_Sample<TYPE_ACCELEROMETER, ACCELEROMETER_MEASUREMENT_UNIT>;
        using Gyroscope_Sample = Samples::_3_Axis_Sample<TYPE_GYROSCOPE, GYROSCOPE_MEASUREMENT_UNIT>;
        
        using Accelerometer_Channel = Subject::Single_Channel_Subject<Accelerometer_Sample>;
        using Gyroscope_Channel = Subject::Single_Channel_Subject<Gyroscope_Sample>;

        LSM6DSOXClass _imu_instance;
        Accelerometer_Channel _accelerometer_channel;
        Gyroscope_Channel _gyroscope_channel;

    public:
        LSM6DSOX_I2C_Arduino(TwoWire &wire, uint8_t i2c_address)
            : _imu_instance(wire, i2c_address) {}

        bool begin() override;
        void refresh_value() override;

        LSM6DSOXClass &get_imu_instance() { return _imu_instance; }
        Accelerometer_Channel &get_accelerometer_channel() { return _accelerometer_channel; }
        Gyroscope_Channel &get_gyroscope_channel() { return _gyroscope_channel; }
    };
}

#include "LSM6DSOX_i2c_arduino.tpp"

#else

namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_LSM6DSOX_I2C_ARDUINO
    struct LSM6DSOX_I2C_Arduino
    {
        LSM6DSOX_I2C_Arduino(...)
        {
            static_assert(always_false<TYPE_ACCELEROMETER>::value,
                          "Enable LSM6DSOX_I2C_ARDUINO_LIBRARY_MOUNTED in SensoriAE_user_configuration.h");
        }
    };
}

#endif

#undef TEMPLATE_INSTANTIATION_MACRO_FOR_LSM6DSOX_I2C_ARDUINO
#undef TEMPLATE_ARGUMENTS_MACRO_FOR_LSM6DSOX_I2C_ARDUINO
