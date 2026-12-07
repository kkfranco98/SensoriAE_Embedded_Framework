#pragma once

#ifdef INA228_I2C_ADAFRUIT_LIBRARY_MOUNTED

#include "ina_228_i2c_adafruit.hpp"

namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_INA_228_ADAFRUIT
    INA_228_I2C_Adafruit<TEMPLATE_ARGUMENTS_MACRO_FOR_INA_228_ADAFRUIT>::INA_228_I2C_Adafruit(uint8_t I2C_address)
        : _I2C_address(I2C_address), _ina228(Adafruit_INA228()), _config() {}

    TEMPLATE_INSTANTIATION_MACRO_FOR_INA_228_ADAFRUIT
    INA_228_I2C_Adafruit<TEMPLATE_ARGUMENTS_MACRO_FOR_INA_228_ADAFRUIT>::INA_228_I2C_Adafruit(uint8_t I2C_address,
                                                                                               const INA_228_I2C_Adafruit_Config &config)
        : _I2C_address(I2C_address), _ina228(Adafruit_INA228()), _config(config) {}

    TEMPLATE_INSTANTIATION_MACRO_FOR_INA_228_ADAFRUIT
    bool INA_228_I2C_Adafruit<TEMPLATE_ARGUMENTS_MACRO_FOR_INA_228_ADAFRUIT>::begin()
    {
        return begin(_config);
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_INA_228_ADAFRUIT
    bool INA_228_I2C_Adafruit<TEMPLATE_ARGUMENTS_MACRO_FOR_INA_228_ADAFRUIT>::begin(const INA_228_I2C_Adafruit_Config &config)
    {
        this->_is_ready = false;

        if (!config.is_valid())
        {
            SensoriAE_WARN("INA_228_I2C_Adafruit: invalid config");
            return false;
        }

        if (!_ina228.begin(_I2C_address))
        {
            return false;
        }

        _config = config;

        if (_config.configure_shunt)
        {
            _ina228.setShunt(_config.shunt_resistance_ohm, _config.max_expected_current_a);
        }

        this->_is_ready = true;
        return this->_is_ready;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_INA_228_ADAFRUIT
    void INA_228_I2C_Adafruit<TEMPLATE_ARGUMENTS_MACRO_FOR_INA_228_ADAFRUIT>::refresh_value()
    {
        if (!this->_is_ready)
        {
            SensoriAE_WARN("INA_228_I2C_Adafruit: you must call begin() before calling refresh_value()");
            return;
        }

        uint64_t temp_micros = SensoriAE::Time::Micros_Timer::get_micros();

        float voltage = _ina228.readBusVoltage(); //! readBusVoltage() returns voltage in V
        float current = _ina228.readCurrent();    //! readCurrent() returns current in mA
        // TYPE_POWER power = _ina228.getPower(); //TODO

        //! ----- Voltage notify -----
        switch (VOLTAGE_MEASUREMENT_UNIT)
        {
        case Measurement_Unit::voltage_VOLT:
            this->_voltage_channel.publish(Samples::Scalar_Sample<TYPE_VOLTAGE, VOLTAGE_MEASUREMENT_UNIT>(voltage, temp_micros, VOLTAGE_BYTE_ID));
            break;

        case Measurement_Unit::voltage_MILLI_VOLT:
            this->_voltage_channel.publish(Samples::Scalar_Sample<TYPE_VOLTAGE, VOLTAGE_MEASUREMENT_UNIT>(voltage * 1e3, temp_micros, VOLTAGE_BYTE_ID));
            break;

        case Measurement_Unit::voltage_MICRO_VOLT:
            this->_voltage_channel.publish(Samples::Scalar_Sample<TYPE_VOLTAGE, VOLTAGE_MEASUREMENT_UNIT>(voltage * 1e6, temp_micros, VOLTAGE_BYTE_ID));
            break;

        case Measurement_Unit::voltage_NANO_VOLT:
            this->_voltage_channel.publish(Samples::Scalar_Sample<TYPE_VOLTAGE, VOLTAGE_MEASUREMENT_UNIT>(voltage * 1e9, temp_micros, VOLTAGE_BYTE_ID));
            break;

        default:
            SensoriAE_PANIC("Panic Error in INA_228_I2C_Adafruit: VOLTAGE_MEASUREMENT_UNIT not supported");
            break;
        }

        //! ----- Current notify -----
        switch (CURRENT_MEASUREMENT_UNIT)
        {
        case Measurement_Unit::current_AMPERE:
            this->_current_channel.publish(Samples::Scalar_Sample<TYPE_CURRENT, CURRENT_MEASUREMENT_UNIT>(current / 1e3, temp_micros, CURRENT_BYTE_ID));
            break;

        case Measurement_Unit::current_MILLI_AMPERE:
            this->_current_channel.publish(Samples::Scalar_Sample<TYPE_CURRENT, CURRENT_MEASUREMENT_UNIT>(current, temp_micros, CURRENT_BYTE_ID));
            break;

        case Measurement_Unit::current_MICRO_AMPERE:
            this->_current_channel.publish(Samples::Scalar_Sample<TYPE_CURRENT, CURRENT_MEASUREMENT_UNIT>(current * 1e3, temp_micros, CURRENT_BYTE_ID));
            break;

        case Measurement_Unit::current_NANO_AMPERE:
            this->_current_channel.publish(Samples::Scalar_Sample<TYPE_CURRENT, CURRENT_MEASUREMENT_UNIT>(current * 1e6, temp_micros, CURRENT_BYTE_ID));
            break;

        default:
            SensoriAE_PANIC("Panic Error in INA_228_I2C_Adafruit: CURRENT_MEASUREMENT_UNIT not supported");
            break;
        }

        // TODO aggiungere gli altri
    }
}

#endif
