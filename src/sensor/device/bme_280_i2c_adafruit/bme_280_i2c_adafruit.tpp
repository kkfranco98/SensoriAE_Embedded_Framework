#pragma once

#ifdef BME280_I2C_ADAFRUIT_LIBRARY_MOUNTED

#include "bme_280_i2c_adafruit.hpp"

#include "SensoriAE_configuration/SensoriAE_configuration.h"

namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_BME_280_I2C_ADAFRUIT
    BME_280_I2C_Adafruit<TEMPLATE_ARGUMENTS_MACRO_FOR_BME_280_I2C_ADAFRUIT>::BME_280_I2C_Adafruit(

        uint8_t I2C_address) : _I2C_address(I2C_address),

                               _bme280(Adafruit_BME280())
    {
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_BME_280_I2C_ADAFRUIT
    bool BME_280_I2C_Adafruit<TEMPLATE_ARGUMENTS_MACRO_FOR_BME_280_I2C_ADAFRUIT>::begin()
    {
#if defined(ARDUINO_ARCH_ESP32)
        const auto bus_semaphore = _semaphore_for_bus;
        if (bus_semaphore != nullptr && xSemaphoreTake(bus_semaphore, _bus_timeout) != pdTRUE)
        {
            SensoriAE_WARN("BME_280_I2C_Adafruit: bus semaphore not taken");
            return false;
        }
#endif

        this->_is_ready = _bme280.begin(_I2C_address);

#if defined(ARDUINO_ARCH_ESP32)
        if (bus_semaphore != nullptr)
            xSemaphoreGive(bus_semaphore);
#endif

        return this->_is_ready;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_BME_280_I2C_ADAFRUIT
    void BME_280_I2C_Adafruit<TEMPLATE_ARGUMENTS_MACRO_FOR_BME_280_I2C_ADAFRUIT>::refresh_value()
    {
        if (!this->_is_ready)
        {
            SensoriAE_WARN("BME_280_I2C_Adafruit: you must call begin() before calling refresh_value()");
            return;
        }

#if defined(ARDUINO_ARCH_ESP32)
        const auto bus_semaphore = _semaphore_for_bus;
        if (bus_semaphore != nullptr && xSemaphoreTake(bus_semaphore, _bus_timeout) != pdTRUE)
        {
            SensoriAE_WARN("BME_280_I2C_Adafruit: bus semaphore not taken");
            return;
        }
#endif

        uint64_t temp_micros = SensoriAE::Time::Micros_Timer::get_micros();

        float pressure = _bme280.readPressure();
        float temperature = _bme280.readTemperature();
        float altitude = _bme280.readAltitude(SEALEVELPRESSURE_HPA);
        float humidity = _bme280.readHumidity();

#if defined(ARDUINO_ARCH_ESP32)
        if (bus_semaphore != nullptr)
            xSemaphoreGive(bus_semaphore);

        const auto publish_semaphore = _semaphore_for_publish;
        if (publish_semaphore != nullptr && xSemaphoreTake(publish_semaphore, _publish_timeout) != pdTRUE)
        {
            SensoriAE_WARN("BME_280_I2C_Adafruit: publish semaphore not taken");
            return;
        }
#endif

        //! ----- pressure notify -----
        switch (PRESSURE_MEASUREMENT_UNIT)
        {
        case Measurement_Unit::pressure_ATMOSPHERE:
            this->_pressure_channel.publish(Samples::Scalar_Sample<TYPE_PRESSURE, PRESSURE_MEASUREMENT_UNIT>(pressure / 101300.0, temp_micros, PRESSURE_BYTE_ID));
            break;

        case Measurement_Unit::pressure_BAR:
            this->_pressure_channel.publish(Samples::Scalar_Sample<TYPE_PRESSURE, PRESSURE_MEASUREMENT_UNIT>(pressure / 1e5, temp_micros, PRESSURE_BYTE_ID));
            break;

        case Measurement_Unit::pressure_HECTOPASCAL:
            this->_pressure_channel.publish(Samples::Scalar_Sample<TYPE_PRESSURE, PRESSURE_MEASUREMENT_UNIT>(pressure / 100.0, temp_micros, PRESSURE_BYTE_ID));
            break;

        case Measurement_Unit::pressure_MILLIBAR:
            this->_pressure_channel.publish(Samples::Scalar_Sample<TYPE_PRESSURE, PRESSURE_MEASUREMENT_UNIT>(pressure / 100.0, temp_micros, PRESSURE_BYTE_ID));
            break;

        case Measurement_Unit::pressure_PASCAL:
            this->_pressure_channel.publish(Samples::Scalar_Sample<TYPE_PRESSURE, PRESSURE_MEASUREMENT_UNIT>(pressure, temp_micros, PRESSURE_BYTE_ID));
            break;

        default:
            SensoriAE_PANIC("Panic Error in BME_280_I2C_Adafruit: Pressure measurement unit not supported");
            break;
        }

        //! ----- temperature notify -----
        switch (TEMPERATURE_MEASUREMENT_UNIT)
        {
        case Measurement_Unit::temperature_CELSIUS:
            this->_temperature_channel.publish(Samples::Scalar_Sample<TYPE_TEMPERATURE, TEMPERATURE_MEASUREMENT_UNIT>(temperature, temp_micros, TEMPERATURE_BYTE_ID));
            break;

        case Measurement_Unit::temperature_KELVIN:
            this->_temperature_channel.publish(Samples::Scalar_Sample<TYPE_TEMPERATURE, TEMPERATURE_MEASUREMENT_UNIT>(temperature + 273.15, temp_micros, TEMPERATURE_BYTE_ID));
            break;

        case Measurement_Unit::temperature_FAHRENHEIT:
            this->_temperature_channel.publish(Samples::Scalar_Sample<TYPE_TEMPERATURE, TEMPERATURE_MEASUREMENT_UNIT>((temperature * 1.8) + 32.0, temp_micros, TEMPERATURE_BYTE_ID));
            break;

        default:
            SensoriAE_PANIC("Panic Error in BME_280_I2C_Adafruit: Temperature measurement unit not supported");
            break;
        }

        //! ----- altitude notify -----
        switch (ALTITUDE_MEASUREMENT_UNIT)
        {
        case Measurement_Unit::distance_FEET:
            this->_altitude_channel.publish(Samples::Scalar_Sample<TYPE_ALTITUDE, ALTITUDE_MEASUREMENT_UNIT>(altitude * 3.28084, temp_micros, ALTITUDE_BYTE_ID));
            break;

        case Measurement_Unit::distance_METERS:
            this->_altitude_channel.publish(Samples::Scalar_Sample<TYPE_ALTITUDE, ALTITUDE_MEASUREMENT_UNIT>(altitude, temp_micros, ALTITUDE_BYTE_ID));
            break;

        case Measurement_Unit::distance_KILOMETERS:
            this->_altitude_channel.publish(Samples::Scalar_Sample<TYPE_ALTITUDE, ALTITUDE_MEASUREMENT_UNIT>(altitude / 1000.0, temp_micros, ALTITUDE_BYTE_ID));
            break;

        default:
            SensoriAE_PANIC("Panic Error in BME_280_I2C_Adafruit: Altitude measurement unit not supported");
            break;
        }

        //! ----- humidity notify -----
        switch (HUMIDITY_MEASUREMENT_UNIT)
        {
        case Measurement_Unit::humidity_PERCENTAGE:
            this->_humidity_channel.publish(Samples::Scalar_Sample<TYPE_HUMIDITY, HUMIDITY_MEASUREMENT_UNIT>(humidity, temp_micros, HUMIDITY_BYTE_ID));
            break;

        default:
            SensoriAE_PANIC("Panic Error in BME_280_I2C_Adafruit: Humidity measurement unit not supported");
            break;
        }

#if defined(ARDUINO_ARCH_ESP32)
        if (publish_semaphore != nullptr)
            xSemaphoreGive(publish_semaphore);
#endif
    }
}

#endif
