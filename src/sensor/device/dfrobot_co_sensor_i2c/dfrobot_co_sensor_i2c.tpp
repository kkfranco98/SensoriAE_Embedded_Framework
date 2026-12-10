#pragma once

#ifdef DFROBOT_MULTI_GAS_SENSOR_LIBRARY_MOUNTED

#include "dfrobot_co_sensor_i2c.hpp"

#include "SensoriAE_configuration/SensoriAE_configuration.h"

namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_DFROBOT_CO_SENSOR_I2C
    DFRobot_CO_Sensor_I2C<TEMPLATE_ARGUMENTS_MACRO_FOR_DFROBOT_CO_SENSOR_I2C>::DFRobot_CO_Sensor_I2C(
        TwoWire *wire,
        uint8_t I2C_address,
        bool enable_temp_compensation,
        uint8_t diagnostic_samples_count,
        float zero_threshold_ppm,
        float min_valid_voltage_v,
        float max_valid_voltage_v)
        : _wire(wire),
          _I2C_address(I2C_address),
          _gas(wire, I2C_address),
          _enable_temp_compensation(enable_temp_compensation),
          _diagnostic_samples_count(diagnostic_samples_count),
          _zero_threshold_ppm(zero_threshold_ppm),
          _min_valid_voltage_v(min_valid_voltage_v),
          _max_valid_voltage_v(max_valid_voltage_v),
          _force_publish_invalid_ppm(false),
          _last_ppm(0.0f),
          _last_temperature_c(0.0f),
          _last_voltage_v(0.0f),
          _last_type_is_co(false),
          _last_status(Diagnostic_Status::BOARD_NOT_FOUND)
#if SENSORIAE_HAS_FREERTOS
          ,
          _semaphore_for_publish(nullptr)
#endif
    {
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_DFROBOT_CO_SENSOR_I2C
    bool DFRobot_CO_Sensor_I2C<TEMPLATE_ARGUMENTS_MACRO_FOR_DFROBOT_CO_SENSOR_I2C>::begin()
    {
#if SENSORIAE_HAS_FREERTOS
        const auto bus_semaphore = _semaphore_for_bus;
        if (bus_semaphore != nullptr && xSemaphoreTake(bus_semaphore, _bus_timeout) != pdTRUE)
        {
            SensoriAE_WARN("DFRobot_CO_Sensor_I2C: bus semaphore not taken");
            return false;
        }
#endif

        this->_is_ready = _gas.begin();
        bool passive_mode_set = false;
        if (this->_is_ready)
        {
            passive_mode_set = _gas.changeAcquireMode(DFRobot_GAS::PASSIVITY);
            _gas.setTempCompensation(_enable_temp_compensation ? DFRobot_GAS::ON : DFRobot_GAS::OFF);
        }

#if SENSORIAE_HAS_FREERTOS
        if (bus_semaphore != nullptr)
            xSemaphoreGive(bus_semaphore);
#endif

        if (!this->_is_ready)
        {
            _last_status = Diagnostic_Status::BOARD_NOT_FOUND;
            return false;
        }

        if (!passive_mode_set)
        {
            SensoriAE_WARN("DFRobot_CO_Sensor_I2C: failed to set PASSIVITY mode");
        }

        _last_status = Diagnostic_Status::OK;
        return true;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_DFROBOT_CO_SENSOR_I2C
    const char *DFRobot_CO_Sensor_I2C<TEMPLATE_ARGUMENTS_MACRO_FOR_DFROBOT_CO_SENSOR_I2C>::diagnostic_status_to_string(Diagnostic_Status status)
    {
        switch (status)
        {
        case Diagnostic_Status::OK:
            return "OK";
        case Diagnostic_Status::OK_ZERO_GAS:
            return "OK_ZERO_GAS";
        case Diagnostic_Status::BOARD_NOT_FOUND:
            return "BOARD_NOT_FOUND";
        case Diagnostic_Status::COMM_FAULT:
            return "COMM_FAULT";
        case Diagnostic_Status::WRONG_TYPE:
            return "WRONG_TYPE";
        case Diagnostic_Status::PROBE_FAULT_OR_MISSING:
            return "PROBE_FAULT_OR_MISSING";
        default:
            return "UNKNOWN";
        }
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_DFROBOT_CO_SENSOR_I2C
    bool DFRobot_CO_Sensor_I2C<TEMPLATE_ARGUMENTS_MACRO_FOR_DFROBOT_CO_SENSOR_I2C>::_read_type_is_co()
    {
        return (_gas.queryGasType() == "CO");
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_DFROBOT_CO_SENSOR_I2C
    typename DFRobot_CO_Sensor_I2C<TEMPLATE_ARGUMENTS_MACRO_FOR_DFROBOT_CO_SENSOR_I2C>::Diagnostic_Status
    DFRobot_CO_Sensor_I2C<TEMPLATE_ARGUMENTS_MACRO_FOR_DFROBOT_CO_SENSOR_I2C>::run_diagnostic()
    {
        if (!this->_is_ready)
        {
            _last_status = Diagnostic_Status::BOARD_NOT_FOUND;
            return _last_status;
        }

        uint8_t ok_count = 0;
        uint8_t wrong_type_count = 0;
        uint8_t bad_voltage_count = 0;
        uint8_t suspicious_temp_count = 0;
        uint8_t zero_count = 0;

        for (uint8_t i = 0; i < _diagnostic_samples_count; ++i)
        {
#if SENSORIAE_HAS_FREERTOS
            const auto bus_semaphore = _semaphore_for_bus;
            if (bus_semaphore != nullptr && xSemaphoreTake(bus_semaphore, _bus_timeout) != pdTRUE)
            {
                SensoriAE_WARN("DFRobot_CO_Sensor_I2C: bus semaphore not taken");
                return Diagnostic_Status::COMM_FAULT;
            }
#endif

            const bool type_is_co = _read_type_is_co();
            const float temperature_c = _gas.readTempC();
            const float voltage_v = _gas.getSensorVoltage();
            const float ppm = _gas.readGasConcentrationPPM();

#if SENSORIAE_HAS_FREERTOS
            if (bus_semaphore != nullptr)
                xSemaphoreGive(bus_semaphore);
#endif

            const bool voltage_ok = (voltage_v >= _min_valid_voltage_v && voltage_v <= _max_valid_voltage_v);
            const bool temp_ok = (temperature_c > -50.0f && temperature_c < 100.0f);

            if (type_is_co && voltage_ok && temp_ok)
            {
                ++ok_count;

                if (ppm <= _zero_threshold_ppm)
                {
                    ++zero_count;
                }
            }
            else
            {
                if (!type_is_co)
                    ++wrong_type_count;

                if (!voltage_ok)
                    ++bad_voltage_count;

                if (!temp_ok)
                    ++suspicious_temp_count;
            }

            delay(100);
        }

        const uint8_t majority_threshold = static_cast<uint8_t>((_diagnostic_samples_count / 2) + 1);

        if (wrong_type_count >= majority_threshold)
        {
            _last_status = Diagnostic_Status::WRONG_TYPE;
        }
        else if (bad_voltage_count >= majority_threshold)
        {
            _last_status = Diagnostic_Status::PROBE_FAULT_OR_MISSING;
        }
        else if (ok_count == 0)
        {
            _last_status = Diagnostic_Status::COMM_FAULT;
        }
        else if (zero_count == ok_count)
        {
            _last_status = Diagnostic_Status::OK_ZERO_GAS;
        }
        else
        {
            _last_status = Diagnostic_Status::OK;
        }

        return _last_status;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_DFROBOT_CO_SENSOR_I2C
    bool DFRobot_CO_Sensor_I2C<TEMPLATE_ARGUMENTS_MACRO_FOR_DFROBOT_CO_SENSOR_I2C>::is_current_reading_valid_for_ppm_publish()
    {
        return (_last_status == Diagnostic_Status::OK ||
                _last_status == Diagnostic_Status::OK_ZERO_GAS);
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_DFROBOT_CO_SENSOR_I2C
    void DFRobot_CO_Sensor_I2C<TEMPLATE_ARGUMENTS_MACRO_FOR_DFROBOT_CO_SENSOR_I2C>::refresh_value()
    {
        if (!this->_is_ready)
        {
            SensoriAE_WARN("DFRobot_CO_Sensor_I2C: you must call begin() before calling refresh_value()");
            _last_status = Diagnostic_Status::BOARD_NOT_FOUND;
            return;
        }

#if SENSORIAE_HAS_FREERTOS
        const auto bus_semaphore = _semaphore_for_bus;
        if (bus_semaphore != nullptr && xSemaphoreTake(bus_semaphore, _bus_timeout) != pdTRUE)
        {
            SensoriAE_WARN("DFRobot_CO_Sensor_I2C: bus semaphore not taken");
            return;
        }
#endif

        const uint64_t temp_micros = SensoriAE::Time::Micros_Timer::get_micros();

        _last_type_is_co = _read_type_is_co();
        _last_ppm = _gas.readGasConcentrationPPM();
        _last_temperature_c = _gas.readTempC();
        _last_voltage_v = _gas.getSensorVoltage();

#if SENSORIAE_HAS_FREERTOS
        if (bus_semaphore != nullptr)
            xSemaphoreGive(bus_semaphore);
#endif

        //! ----- quick consistency check -----
        if (!_last_type_is_co)
        {
            _last_status = Diagnostic_Status::WRONG_TYPE;
        }
        else if (_last_voltage_v < _min_valid_voltage_v || _last_voltage_v > _max_valid_voltage_v)
        {
            _last_status = Diagnostic_Status::PROBE_FAULT_OR_MISSING;
        }
        else if (_last_temperature_c <= -50.0f || _last_temperature_c >= 100.0f)
        {
            _last_status = Diagnostic_Status::COMM_FAULT;
        }
        else if (_last_ppm <= _zero_threshold_ppm)
        {
            _last_status = Diagnostic_Status::OK_ZERO_GAS;
        }
        else
        {
            _last_status = Diagnostic_Status::OK;
        }

#if SENSORIAE_HAS_FREERTOS
        if (_semaphore_for_publish == nullptr ||
            xSemaphoreTake(_semaphore_for_publish, pdMS_TO_TICKS(1000)) == pdTRUE)
        {
#endif
            //! ----- ppm notify -----
            if (is_current_reading_valid_for_ppm_publish())
            {
                this->_ppm_channel.publish(
                    PPM_Sample_Type(
                        static_cast<TYPE_PPM>(_last_ppm),
                        temp_micros,
                        PPM_BYTE_ID));
            }
            else if (_force_publish_invalid_ppm)
            {
                this->_ppm_channel.publish(
                    PPM_Sample_Type(
                        static_cast<TYPE_PPM>(-1),
                        temp_micros,
                        PPM_BYTE_ID));
            }

            //! ----- temperature notify -----
            this->_temperature_channel.publish(
                Temperature_Sample_Type(
                    _last_temperature_c,
                    temp_micros,
                    TEMPERATURE_BYTE_ID));

            //! ----- voltage notify -----
            this->_voltage_channel.publish(
                Voltage_Sample_Type(
                    _last_voltage_v,
                    temp_micros,
                    VOLTAGE_BYTE_ID));

            //! ----- diagnostic notify -----
            this->_diagnostic_channel.publish(
                Diagnostic_Sample_Type(
                    static_cast<uint8_t>(_last_status),
                    temp_micros,
                    DIAGNOSTIC_BYTE_ID));

#if SENSORIAE_HAS_FREERTOS
            if (_semaphore_for_publish != nullptr)
                xSemaphoreGive(_semaphore_for_publish);
        }
        else
        {
            SensoriAE_WARN("Warning: DFRobot_CO_Sensor_I2C: semaphore not taken");
        }
#endif
    }
}

#endif
