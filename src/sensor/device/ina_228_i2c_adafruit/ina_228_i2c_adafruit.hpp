#pragma once

#include "sensor/device/abstract_device/abstract_device.h"
#include "sensor/subject/include.h"

#define TEMPLATE_INSTANTIATION_MACRO_FOR_INA_228_ADAFRUIT                                             \
    template <typename TYPE_VOLTAGE, Measurement_Unit VOLTAGE_MEASUREMENT_UNIT, byte VOLTAGE_BYTE_ID, \
              typename TYPE_CURRENT, Measurement_Unit CURRENT_MEASUREMENT_UNIT, byte CURRENT_BYTE_ID>

#define TEMPLATE_ARGUMENTS_MACRO_FOR_INA_228_ADAFRUIT        \
    TYPE_VOLTAGE, VOLTAGE_MEASUREMENT_UNIT, VOLTAGE_BYTE_ID, \
        TYPE_CURRENT, CURRENT_MEASUREMENT_UNIT, CURRENT_BYTE_ID

#ifdef INA228_I2C_ADAFRUIT_LIBRARY_MOUNTED
// #pragma message("\n" BRIGHT_GREEN "✅  " RESET) //TODO da sistemare

#include <Wire.h>
#include <Adafruit_INA228.h>

#if defined(ARDUINO_ARCH_ESP32)
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#endif

namespace SensoriAE::Device
{
    struct INA_228_I2C_Adafruit_Config
    {
        bool configure_shunt = true;
        float shunt_resistance_ohm = 0.1f;
        float max_expected_current_a = 3.2f;

        bool is_valid() const
        {
            if (!configure_shunt)
                return true;

            return shunt_resistance_ohm > 0.0f && max_expected_current_a > 0.0f;
        }
    };

    TEMPLATE_INSTANTIATION_MACRO_FOR_INA_228_ADAFRUIT
    class INA_228_I2C_Adafruit : public Dev_stuff::Abstract_Device
    {
        static_assert(VOLTAGE_MEASUREMENT_UNIT == Measurement_Unit::voltage_VOLT or
                          VOLTAGE_MEASUREMENT_UNIT == Measurement_Unit::voltage_MILLI_VOLT or
                          VOLTAGE_MEASUREMENT_UNIT == Measurement_Unit::voltage_MICRO_VOLT or
                          VOLTAGE_MEASUREMENT_UNIT == Measurement_Unit::voltage_NANO_VOLT,
                      "INA228: Measurement Unit voltage not supported");

        static_assert(CURRENT_MEASUREMENT_UNIT == Measurement_Unit::current_AMPERE or
                          CURRENT_MEASUREMENT_UNIT == Measurement_Unit::current_MILLI_AMPERE or
                          CURRENT_MEASUREMENT_UNIT == Measurement_Unit::current_MICRO_AMPERE or
                          CURRENT_MEASUREMENT_UNIT == Measurement_Unit::current_NANO_AMPERE,
                      "INA228: Measurement Unit current not supported");

        // TODO aggiungere gli altri

        class Checked_INA228 : public Adafruit_INA228
        {
            bool read_counts(uint8_t address, uint32_t &counts);

        public:
            bool read_bus_voltage(float &voltage_v);
            bool read_current(float &current_ma);
        };

    protected:
        //! ----- I2C address -----
        uint8_t _I2C_address;

        //! ----- sensor -----
        Checked_INA228 _ina228;
        INA_228_I2C_Adafruit_Config _config;

        //! ----- channels -----
        using Class_Voltage_Channel = Subject::Single_Channel_Subject<Samples::Scalar_Sample<TYPE_VOLTAGE, VOLTAGE_MEASUREMENT_UNIT>>;
        using Class_Current_Channel = Subject::Single_Channel_Subject<Samples::Scalar_Sample<TYPE_CURRENT, CURRENT_MEASUREMENT_UNIT>>;
        // TODO aggiungere gli altri

        Class_Voltage_Channel _voltage_channel;
        Class_Current_Channel _current_channel;

#if defined(ARDUINO_ARCH_ESP32)
        static constexpr TickType_t default_semaphore_timeout = pdMS_TO_TICKS(100);
        SemaphoreHandle_t _semaphore_for_bus = nullptr;
        SemaphoreHandle_t _semaphore_for_publish = nullptr;
        TickType_t _bus_timeout = default_semaphore_timeout;
        TickType_t _publish_timeout = default_semaphore_timeout;
#endif

    public:
        INA_228_I2C_Adafruit() = delete;
        INA_228_I2C_Adafruit(const INA_228_I2C_Adafruit &) = delete;
        INA_228_I2C_Adafruit(INA_228_I2C_Adafruit &&) = delete;

        INA_228_I2C_Adafruit(uint8_t I2C_address);
        INA_228_I2C_Adafruit(uint8_t I2C_address, const INA_228_I2C_Adafruit_Config &config);

        bool begin() override;
        bool begin(const INA_228_I2C_Adafruit_Config &config);
        void refresh_value() override;

#if defined(ARDUINO_ARCH_ESP32)
        // The caller owns the semaphores and configures them before starting the tasks.
        void set_semaphore_for_bus(SemaphoreHandle_t semaphore, TickType_t timeout = default_semaphore_timeout)
        {
            _semaphore_for_bus = semaphore;
            _bus_timeout = timeout;
        }

        void set_semaphore_for_publish(SemaphoreHandle_t semaphore, TickType_t timeout = default_semaphore_timeout)
        {
            _semaphore_for_publish = semaphore;
            _publish_timeout = timeout;
        }
#endif

        Class_Voltage_Channel &get_voltage_channel() { return _voltage_channel; }
        Class_Current_Channel &get_current_channel() { return _current_channel; }
    };
}

#include "ina_228_i2c_adafruit.tpp"

#endif
