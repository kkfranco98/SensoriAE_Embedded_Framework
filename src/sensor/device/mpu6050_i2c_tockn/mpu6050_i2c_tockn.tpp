#pragma once

#ifdef MPU6050_I2C_TOCKN_LIBRARY_MOUNTED

#include "mpu6050_i2c_tockn.hpp"

#include "SensoriAE_configuration/SensoriAE_configuration.h"

namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_MPU6050_I2C_TOCKN
    bool MPU_6050_Tockn_I2C<TEMPLATE_ARGUMENTS_MACRO_FOR_MPU6050_I2C_TOCKN>::begin()
    {
        bool result = Wire.begin();
        _imu_instance.begin();
        _imu_instance.calcGyroOffsets(true); // TODO da rivedere per come si fa la calibrazione

        return result;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_MPU6050_I2C_TOCKN
    void MPU_6050_Tockn_I2C<TEMPLATE_ARGUMENTS_MACRO_FOR_MPU6050_I2C_TOCKN>::refresh_value()
    {
        _imu_instance.update();
        uint64_t temp_micros = SensoriAE::Time::Micros_Timer::get_micros();

        //? espresso in forza G
        _3_Axis_Value<TYPE_ACCELEROMETER> temp_acceleration(_imu_instance.getAccX(),
                                                            _imu_instance.getAccY(),
                                                            _imu_instance.getAccZ());

        //? espresso in gradi sessagesimali su secondo
        _3_Axis_Value<TYPE_GYROSCOPE> temp_turn_rate(_imu_instance.getGyroX(),
                                                     _imu_instance.getGyroY(),
                                                     _imu_instance.getGyroZ());

        switch (ACCELEROMETER_MEASUREMENT_UNIT)
        {
        case Measurement_Unit::acceleration_G:
            this->_accelerometer_channel.publish(Samples::_3_Axis_Sample<TYPE_ACCELEROMETER, ACCELEROMETER_MEASUREMENT_UNIT>(
                temp_acceleration,
                temp_micros,
                ACC_BYTE_ID));
            break;

        case Measurement_Unit::acceleration_METERS_PER_SECOND_SQUARED:
            this->_accelerometer_channel.publish(Samples::_3_Axis_Sample<TYPE_ACCELEROMETER, ACCELEROMETER_MEASUREMENT_UNIT>(
                temp_acceleration * 9.81f,
                temp_micros,
                ACC_BYTE_ID));
            break;

        case Measurement_Unit::acceleration_CENTIMETERS_PER_SECOND_SQUARED:
            this->_accelerometer_channel.publish(Samples::_3_Axis_Sample<TYPE_ACCELEROMETER, ACCELEROMETER_MEASUREMENT_UNIT>(
                temp_acceleration * 9.81f * 100,
                temp_micros,
                ACC_BYTE_ID));
            break;

        default:
            SensoriAE_PANIC("Accelerometer measurement unit of mpu6050");
            break;
        }

        switch (GYROSCOPE_MEASUREMENT_UNIT)
        {
        case Measurement_Unit::angular_speed_DEGREE_PER_SECOND:
            this->_gyroscope_channel.publish(Samples::_3_Axis_Sample<TYPE_GYROSCOPE, GYROSCOPE_MEASUREMENT_UNIT>(
                temp_turn_rate,
                temp_micros,
                GYRO_BYTE_ID));
            break;

        case Measurement_Unit::angular_speed_DEGREE_PER_MINUTE:
            this->_gyroscope_channel.publish(Samples::_3_Axis_Sample<TYPE_GYROSCOPE, GYROSCOPE_MEASUREMENT_UNIT>(
                temp_turn_rate * 60,
                temp_micros,
                GYRO_BYTE_ID));
            break;

        default:
            SensoriAE_PANIC("Gyroscope measurement unit of mpu6050");
            break;
        }
    }
}

#endif