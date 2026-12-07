#pragma once

#include "SensoriAE_configuration/SensoriAE_configuration.h"

#ifdef INA237_I2C_ADAFRUIT_LIBRARY_MOUNTED

#include <Adafruit_INA237.h>
#include <limits>
#include <type_traits>

#include "sensor/device/abstract_device/abstract_device.h"

#define TEMPLATE_INSTANTIATION_MACRO_FOR_INA_237_ADAFRUIT                                              \
    template <typename TYPE_VOLTAGE, Measurement_Unit VOLTAGE_MEASUREMENT_UNIT, byte VOLTAGE_BYTE_ID, \
              typename TYPE_CURRENT, Measurement_Unit CURRENT_MEASUREMENT_UNIT, byte CURRENT_BYTE_ID>

#define TEMPLATE_ARGUMENTS_MACRO_FOR_INA_237_ADAFRUIT        \
    TYPE_VOLTAGE, VOLTAGE_MEASUREMENT_UNIT, VOLTAGE_BYTE_ID, \
        TYPE_CURRENT, CURRENT_MEASUREMENT_UNIT, CURRENT_BYTE_ID

namespace SensoriAE::Device
{
    struct INA_237_I2C_Adafruit_Config
    {
        float shunt_resistance_ohm = 0.1f;
        float max_expected_current_a = 1.7f;

        bool is_valid() const
        {
            // INA237 datasheet, section 8.1.2. SHUNT_CAL is a 15-bit value.
            const float current_lsb = max_expected_current_a / 32768.0f;
            const float shunt_cal = 819.2e6 * current_lsb * shunt_resistance_ohm;

            return shunt_resistance_ohm > 0.0f && max_expected_current_a > 0.0f &&
                   shunt_cal >= 1.0f && shunt_cal < 32768.0f;
        }
    };

    TEMPLATE_INSTANTIATION_MACRO_FOR_INA_237_ADAFRUIT
    class INA_237_I2C_Adafruit : public Dev_stuff::Abstract_Device
    {
        static_assert(VOLTAGE_MEASUREMENT_UNIT == Measurement_Unit::voltage_VOLT ||
                          VOLTAGE_MEASUREMENT_UNIT == Measurement_Unit::voltage_MILLI_VOLT ||
                          VOLTAGE_MEASUREMENT_UNIT == Measurement_Unit::voltage_MICRO_VOLT ||
                          VOLTAGE_MEASUREMENT_UNIT == Measurement_Unit::voltage_NANO_VOLT,
                      "INA237: Voltage measurement unit not supported");

        static_assert(CURRENT_MEASUREMENT_UNIT == Measurement_Unit::current_AMPERE ||
                          CURRENT_MEASUREMENT_UNIT == Measurement_Unit::current_MILLI_AMPERE ||
                          CURRENT_MEASUREMENT_UNIT == Measurement_Unit::current_MICRO_AMPERE ||
                          CURRENT_MEASUREMENT_UNIT == Measurement_Unit::current_NANO_AMPERE,
                      "INA237: Current measurement unit not supported");

        using Voltage_Sample = Samples::Scalar_Sample<TYPE_VOLTAGE, VOLTAGE_MEASUREMENT_UNIT>;
        using Current_Sample = Samples::Scalar_Sample<TYPE_CURRENT, CURRENT_MEASUREMENT_UNIT>;
        using Voltage_Channel = Subject::Single_Channel_Subject<Voltage_Sample>;
        using Current_Channel = Subject::Single_Channel_Subject<Current_Sample>;

        uint8_t _i2c_address;
        Adafruit_INA237 _ina237;
        INA_237_I2C_Adafruit_Config _config;
        Voltage_Channel _voltage_channel;
        Current_Channel _current_channel;

        template <typename T>
        static T to_sample_value(double value)
        {
            if (std::is_integral<T>::value && !std::is_same<T, bool>::value)
            {
                // Keep the NO_DATA sentinel outside the range of valid samples.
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

    public:
        explicit INA_237_I2C_Adafruit(uint8_t i2c_address, const INA_237_I2C_Adafruit_Config &config = {});

        bool begin() override;
        bool begin(const INA_237_I2C_Adafruit_Config &config);
        void refresh_value() override;

        Voltage_Channel &get_voltage_channel() { return _voltage_channel; }
        Current_Channel &get_current_channel() { return _current_channel; }
    };
}

#include "ina_237_i2c_adafruit.tpp"

#endif
