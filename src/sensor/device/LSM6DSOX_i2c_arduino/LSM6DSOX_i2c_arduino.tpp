#pragma once

#ifdef LSM6DSOX_I2C_ARDUINO_LIBRARY_MOUNTED

#include <cmath>
#include <limits>
#include <type_traits>

namespace SensoriAE::Device
{
    namespace lsm6dsox_detail
    {
        template <typename T, Measurement_Unit FROM, Measurement_Unit TO>
        inline T convert_axis(float raw)
        {
            const double value = Dev_stuff::convert_value<FROM, TO>(static_cast<double>(raw));
            if (std::is_integral<T>::value && !std::is_same<T, bool>::value)
            {
                // Leave the framework's NO_DATA sentinel outside the range of valid values.
                constexpr T lowest = std::numeric_limits<T>::lowest();
                constexpr T highest = (std::numeric_limits<T>::max)();
                constexpr T min_value = std::is_signed<T>::value ? lowest + 1 : lowest;
                constexpr T max_value = std::is_signed<T>::value ? highest : highest - 1;
                if (value <= static_cast<double>(min_value))
                    return min_value;
                if (value >= static_cast<double>(max_value))
                    return max_value;
            }

            return static_cast<T>(value);
        }

        template <Measurement_Unit FROM, typename Sample>
        inline void publish_axes(Subject::Single_Channel_Subject<Sample> &channel,
                                 float x, float y, float z, uint64_t timestamp, byte id)
        {
            if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z))
                return;

            using T = typename Sample::value_type;
            constexpr Measurement_Unit TO = Sample::_measurement_unit;
            channel.publish(Sample(_3_Axis_Value<T>(convert_axis<T, FROM, TO>(x),
                                                   convert_axis<T, FROM, TO>(y),
                                                   convert_axis<T, FROM, TO>(z)),
                                   timestamp, id));
        }
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_LSM6DSOX_I2C_ARDUINO
    bool LSM6DSOX_I2C_Arduino<TEMPLATE_ARGUMENTS_MACRO_FOR_LSM6DSOX_I2C_ARDUINO>::begin()
    {
        _is_ready = _imu_instance.begin() == 1;
        return _is_ready;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_LSM6DSOX_I2C_ARDUINO
    void LSM6DSOX_I2C_Arduino<TEMPLATE_ARGUMENTS_MACRO_FOR_LSM6DSOX_I2C_ARDUINO>::refresh_value()
    {
        if (!_is_ready)
            return;

        const uint64_t timestamp = Time::Micros_Timer::get_micros();
        float x, y, z;
        if (_imu_instance.accelerationAvailable() > 0 && _imu_instance.readAcceleration(x, y, z) == 1)
            lsm6dsox_detail::publish_axes<Measurement_Unit::acceleration_G>(_accelerometer_channel, x, y, z, timestamp, ACC_BYTE_ID);

        if (_imu_instance.gyroscopeAvailable() > 0 && _imu_instance.readGyroscope(x, y, z) == 1)
            lsm6dsox_detail::publish_axes<Measurement_Unit::angular_speed_DEGREE_PER_SECOND>(_gyroscope_channel, x, y, z, timestamp, GYRO_BYTE_ID);
    }
}

#endif
