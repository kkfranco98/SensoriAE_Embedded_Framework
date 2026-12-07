#pragma once

#include "sensor/device/abstract_device/abstract_device.h"
#include "sensor/subject/include.h"

#define TEMPLATE_INSTANTIATION_MACRO_FOR_MPU6050_I2C_TOCKN                                  \
    template <typename TYPE_ACCELEROMETER, Measurement_Unit ACCELEROMETER_MEASUREMENT_UNIT, byte ACC_BYTE_ID, \
              typename TYPE_GYROSCOPE, Measurement_Unit GYROSCOPE_MEASUREMENT_UNIT, byte GYRO_BYTE_ID>

#define TEMPLATE_ARGUMENTS_MACRO_FOR_MPU6050_I2C_TOCKN  \
    TYPE_ACCELEROMETER, ACCELEROMETER_MEASUREMENT_UNIT, ACC_BYTE_ID, \
        TYPE_GYROSCOPE, GYROSCOPE_MEASUREMENT_UNIT , GYRO_BYTE_ID

#ifdef MPU6050_I2C_TOCKN_LIBRARY_MOUNTED
// #pragma message("\n" BRIGHT_GREEN "✅ MPU6050_I2C_TOCKN_LIBRARY_MOUNTED_SUCCESSFULLY" RESET) //TODO da sistemare

#include <MPU6050_tockn.h>
#include <Wire.h>

#ifdef CUSTOM_MPU6050_ADDRESS
#undef MPU6050_ADDR
#define MPU6050_ADDR (CUSTOM_MPU6050_ADDRESS) //TODO da rivedere
#endif

namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_MPU6050_I2C_TOCKN
    class MPU_6050_Tockn_I2C : public Dev_stuff::Abstract_Device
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

    protected:
        MPU6050 _imu_instance;

        //! ----- channels -----
        using Class_Accelerometer_Channel = Subject::Single_Channel_Subject<Samples::_3_Axis_Sample<TYPE_ACCELEROMETER, ACCELEROMETER_MEASUREMENT_UNIT>>;
        using Class_Gyroscope_Channel = Subject::Single_Channel_Subject<Samples::_3_Axis_Sample<TYPE_GYROSCOPE, GYROSCOPE_MEASUREMENT_UNIT>>;

        Class_Accelerometer_Channel _accelerometer_channel;
        Class_Gyroscope_Channel _gyroscope_channel;

    public:
        MPU_6050_Tockn_I2C(TwoWire &wire = Wire1) : _imu_instance(MPU6050(Wire)) {}

        bool begin() override;
        void refresh_value() override;

        MPU6050 &get_imu_instance() { return _imu_instance; }

        Class_Accelerometer_Channel &get_accelerometer_channel() { return _accelerometer_channel; }
        Class_Gyroscope_Channel &get_gyroscope_channel() { return _gyroscope_channel; }

        // // static constexpr std::size_t channels = 2; // not override, but shadowing
    };
}

#include "mpu6050_i2c_tockn.tpp"

#else

namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_MPU6050_I2C_TOCKN
    struct MPU_6050_Tockn_I2C
    {
        static void require_macro_defined()
        {
            static_assert(always_false<TYPE_ACCELEROMETER>::value,
                          "\n\n ❌ ⚠️ 🔧 WRONG CONFIGURATION: YOU ARE TRYING TO INSTANTIATE A MPU_6050 WITHOUT DEFINING IT IN THE SensoriAE_user_configuration.h FILE \n\n");
        }

        // costruttore
        MPU_6050_Tockn_I2C(...)
        {
            require_macro_defined(); // genera errore subito se la classe viene istanziata
        }
    };
}

#endif

#undef TEMPLATE_INSTANTIATION_MACRO_FOR_MPU6050_I2C_TOCKN
#undef TEMPLATE_ARGUMENTS_MACRO_FOR_MPU6050_I2C_TOCKN