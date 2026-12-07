#pragma once

#ifdef INA237_I2C_ADAFRUIT_LIBRARY_MOUNTED

#include "ina_237_i2c_adafruit.hpp"

namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_INA_237_ADAFRUIT
    INA_237_I2C_Adafruit<TEMPLATE_ARGUMENTS_MACRO_FOR_INA_237_ADAFRUIT>::INA_237_I2C_Adafruit(
        uint8_t i2c_address, const INA_237_I2C_Adafruit_Config &config)
        : _i2c_address(i2c_address), _config(config)
    {
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_INA_237_ADAFRUIT
    bool INA_237_I2C_Adafruit<TEMPLATE_ARGUMENTS_MACRO_FOR_INA_237_ADAFRUIT>::begin()
    {
        return begin(_config);
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_INA_237_ADAFRUIT
    bool INA_237_I2C_Adafruit<TEMPLATE_ARGUMENTS_MACRO_FOR_INA_237_ADAFRUIT>::begin(const INA_237_I2C_Adafruit_Config &config)
    {
        this->_is_ready = false;

        if (!config.is_valid())
        {
            SensoriAE_WARN("INA_237_I2C_Adafruit: invalid shunt calibration");
            return false;
        }

        // Adafruit begin() resets the ADC to the default +/-163.84 mV shunt range.
        if (!_ina237.begin(_i2c_address))
            return false;

        _ina237.setShunt(config.shunt_resistance_ohm, config.max_expected_current_a);
        _config = config;
        this->_is_ready = true;
        return true;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_INA_237_ADAFRUIT
    void INA_237_I2C_Adafruit<TEMPLATE_ARGUMENTS_MACRO_FOR_INA_237_ADAFRUIT>::refresh_value()
    {
        if (!this->_is_ready)
        {
            SensoriAE_WARN("INA_237_I2C_Adafruit: you must call begin() before calling refresh_value()");
            return;
        }

        const uint64_t sample_time_us = Time::Micros_Timer::get_micros();
        double voltage = _ina237.readBusVoltage(); // V
        double current = _ina237.readCurrent();    // mA

        if (VOLTAGE_MEASUREMENT_UNIT == Measurement_Unit::voltage_MILLI_VOLT)
            voltage *= 1e3;
        else if (VOLTAGE_MEASUREMENT_UNIT == Measurement_Unit::voltage_MICRO_VOLT)
            voltage *= 1e6;
        else if (VOLTAGE_MEASUREMENT_UNIT == Measurement_Unit::voltage_NANO_VOLT)
            voltage *= 1e9;

        if (CURRENT_MEASUREMENT_UNIT == Measurement_Unit::current_AMPERE)
            current /= 1e3;
        else if (CURRENT_MEASUREMENT_UNIT == Measurement_Unit::current_MICRO_AMPERE)
            current *= 1e3;
        else if (CURRENT_MEASUREMENT_UNIT == Measurement_Unit::current_NANO_AMPERE)
            current *= 1e6;

        _voltage_channel.publish(Voltage_Sample(to_sample_value<TYPE_VOLTAGE>(voltage), sample_time_us, VOLTAGE_BYTE_ID));
        _current_channel.publish(Current_Sample(to_sample_value<TYPE_CURRENT>(current), sample_time_us, CURRENT_BYTE_ID));
    }
}

#endif
