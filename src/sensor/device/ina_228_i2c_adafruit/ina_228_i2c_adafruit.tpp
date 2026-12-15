#pragma once

#ifdef INA228_I2C_ADAFRUIT_LIBRARY_MOUNTED

#include "ina_228_i2c_adafruit.hpp"

namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_INA_228_ADAFRUIT
    bool INA_228_I2C_Adafruit<TEMPLATE_ARGUMENTS_MACRO_FOR_INA_228_ADAFRUIT>::Checked_INA228::read_counts(uint8_t address, uint32_t &counts)
    {
        uint8_t bytes[3];
        Adafruit_I2CRegister measurement(i2c_dev, address, sizeof(bytes), MSBFIRST);
        // The low four bits are reserved and always read as zero.
        if (!measurement.read(bytes, sizeof(bytes)) || (bytes[2] & 0x0F) != 0)
            return false;

        counts = (uint32_t(bytes[0]) << 12) | (uint32_t(bytes[1]) << 4) | (bytes[2] >> 4);
        return true;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_INA_228_ADAFRUIT
    bool INA_228_I2C_Adafruit<TEMPLATE_ARGUMENTS_MACRO_FOR_INA_228_ADAFRUIT>::Checked_INA228::read_bus_voltage(float &voltage_v)
    {
        uint32_t counts;
        if (!read_counts(INA2XX_REG_VBUS, counts) || (counts & 0x80000) != 0)
            return false;

        voltage_v = counts * 195.3125 / 1e6;
        return true;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_INA_228_ADAFRUIT
    bool INA_228_I2C_Adafruit<TEMPLATE_ARGUMENTS_MACRO_FOR_INA_228_ADAFRUIT>::Checked_INA228::read_current(float &current_ma)
    {
        uint32_t counts;
        if (!read_counts(INA2XX_REG_CURRENT, counts))
            return false;

        int32_t signed_counts = int32_t(counts);
        if ((counts & 0x80000) != 0)
            signed_counts -= 0x100000;
        current_ma = signed_counts * double(_current_lsb) * 1000.0;
        return true;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_INA_228_ADAFRUIT
    INA_228_I2C_Adafruit<TEMPLATE_ARGUMENTS_MACRO_FOR_INA_228_ADAFRUIT>::INA_228_I2C_Adafruit(uint8_t I2C_address)
        : _I2C_address(I2C_address), _config() {}

    TEMPLATE_INSTANTIATION_MACRO_FOR_INA_228_ADAFRUIT
    INA_228_I2C_Adafruit<TEMPLATE_ARGUMENTS_MACRO_FOR_INA_228_ADAFRUIT>::INA_228_I2C_Adafruit(uint8_t I2C_address,
                                                                                               const INA_228_I2C_Adafruit_Config &config)
        : _I2C_address(I2C_address), _config(config) {}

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

#if defined(ARDUINO_ARCH_ESP32)
        const auto bus_semaphore = _semaphore_for_bus;
        if (bus_semaphore != nullptr && xSemaphoreTake(bus_semaphore, _bus_timeout) != pdTRUE)
        {
            SensoriAE_WARN("INA_228_I2C_Adafruit: bus semaphore not taken");
            return false;
        }
#endif

        const bool ready = _ina228.begin(_I2C_address);
        if (ready)
        {
            _config = config;
            if (_config.configure_shunt)
                _ina228.setShunt(_config.shunt_resistance_ohm, _config.max_expected_current_a);
        }

#if defined(ARDUINO_ARCH_ESP32)
        if (bus_semaphore != nullptr)
            xSemaphoreGive(bus_semaphore);
#endif

        this->_is_ready = ready;
        return ready;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_INA_228_ADAFRUIT
    void INA_228_I2C_Adafruit<TEMPLATE_ARGUMENTS_MACRO_FOR_INA_228_ADAFRUIT>::refresh_value()
    {
        if (!this->_is_ready)
        {
            SensoriAE_WARN("INA_228_I2C_Adafruit: you must call begin() before calling refresh_value()");
            return;
        }

#if defined(ARDUINO_ARCH_ESP32)
        const auto bus_semaphore = _semaphore_for_bus;
        if (bus_semaphore != nullptr && xSemaphoreTake(bus_semaphore, _bus_timeout) != pdTRUE)
        {
            SensoriAE_WARN("INA_228_I2C_Adafruit: bus semaphore not taken");
            return;
        }
#endif

        uint64_t temp_micros = SensoriAE::Time::Micros_Timer::get_micros();

        float voltage = 0.0f;
        float current = 0.0f;
        const bool voltage_ok = _ina228.read_bus_voltage(voltage);
        const bool current_ok = _ina228.read_current(current);

#if defined(ARDUINO_ARCH_ESP32)
        if (bus_semaphore != nullptr)
            xSemaphoreGive(bus_semaphore);
#endif

        if (!voltage_ok && !current_ok)
            return;

#if defined(ARDUINO_ARCH_ESP32)
        const auto publish_semaphore = _semaphore_for_publish;
        if (publish_semaphore != nullptr && xSemaphoreTake(publish_semaphore, _publish_timeout) != pdTRUE)
        {
            SensoriAE_WARN("INA_228_I2C_Adafruit: publish semaphore not taken");
            return;
        }
#endif

        if (voltage_ok)
        {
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
        }

        if (current_ok)
        {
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
        }

        // TODO aggiungere gli altri
#if defined(ARDUINO_ARCH_ESP32)
        if (publish_semaphore != nullptr)
            xSemaphoreGive(publish_semaphore);
#endif
    }
}

#endif
