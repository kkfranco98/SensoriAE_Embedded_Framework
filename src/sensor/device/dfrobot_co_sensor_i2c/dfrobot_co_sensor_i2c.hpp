#pragma once

#include "sensor/device/abstract_device/abstract_device.h"
#include "sensor/subject/include.h"

#define TEMPLATE_INSTANTIATION_MACRO_FOR_DFROBOT_CO_SENSOR_I2C \
    template <typename TYPE_PPM, byte PPM_BYTE_ID, byte TEMPERATURE_BYTE_ID, byte VOLTAGE_BYTE_ID, byte DIAGNOSTIC_BYTE_ID>

#define TEMPLATE_ARGUMENTS_MACRO_FOR_DFROBOT_CO_SENSOR_I2C \
    TYPE_PPM, PPM_BYTE_ID, TEMPERATURE_BYTE_ID, VOLTAGE_BYTE_ID, DIAGNOSTIC_BYTE_ID

#ifdef DFROBOT_MULTI_GAS_SENSOR_LIBRARY_MOUNTED

#include <Wire.h>
#include <DFRobot_MultiGasSensor.h>

#if defined(ARDUINO_ARCH_ESP32)
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#define SENSORIAE_HAS_FREERTOS 1
#else
#define SENSORIAE_HAS_FREERTOS 0
#endif

namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_DFROBOT_CO_SENSOR_I2C
    class DFRobot_CO_Sensor_I2C : public Dev_stuff::Abstract_Device
    {
    public:
        enum class Diagnostic_Status : uint8_t
        {
            OK = 0,
            OK_ZERO_GAS = 1,
            BOARD_NOT_FOUND = 2,
            COMM_FAULT = 3,
            WRONG_TYPE = 4,
            PROBE_FAULT_OR_MISSING = 5
        };

    protected:
        //! ----- fixed sample/channel types -----
        using PPM_Sample_Type = Samples::Scalar_Sample<TYPE_PPM, Measurement_Unit::ppm>;
        using Temperature_Sample_Type = Samples::Scalar_Sample<float, Measurement_Unit::temperature_CELSIUS>;
        using Voltage_Sample_Type = Samples::Scalar_Sample<float, Measurement_Unit::voltage_VOLT>;
        using Diagnostic_Sample_Type = Samples::Scalar_Sample<uint8_t, Measurement_Unit::none_DIMENSIONLESS>;

        using Class_PPM_Channel = Subject::Single_Channel_Subject<PPM_Sample_Type>;
        using Class_Temperature_Channel = Subject::Single_Channel_Subject<Temperature_Sample_Type>;
        using Class_Voltage_Channel = Subject::Single_Channel_Subject<Voltage_Sample_Type>;
        using Class_Diagnostic_Channel = Subject::Single_Channel_Subject<Diagnostic_Sample_Type>;

        //! ----- bus / address -----
        TwoWire *_wire;
        uint8_t _I2C_address;

        //! ----- sensor -----
        DFRobot_GAS_I2C _gas;

        //! ----- configuration -----
        bool _enable_temp_compensation;
        uint8_t _diagnostic_samples_count;
        float _zero_threshold_ppm;
        float _min_valid_voltage_v;
        float _max_valid_voltage_v;

        //! ----- publish policy -----
        bool _force_publish_invalid_ppm;

        //! ----- latest data -----
        float _last_ppm;
        float _last_temperature_c;
        float _last_voltage_v;
        bool _last_type_is_co;
        Diagnostic_Status _last_status;

        //! ----- channels -----
        Class_PPM_Channel _ppm_channel;
        Class_Temperature_Channel _temperature_channel;
        Class_Voltage_Channel _voltage_channel;
        Class_Diagnostic_Channel _diagnostic_channel;

#if SENSORIAE_HAS_FREERTOS
        static constexpr TickType_t default_bus_timeout = pdMS_TO_TICKS(100);
        SemaphoreHandle_t _semaphore_for_bus = nullptr;
        TickType_t _bus_timeout = default_bus_timeout;
        SemaphoreHandle_t _semaphore_for_publish;
#endif

    public:
        DFRobot_CO_Sensor_I2C() = delete;
        DFRobot_CO_Sensor_I2C(const DFRobot_CO_Sensor_I2C &) = delete;

        DFRobot_CO_Sensor_I2C(
            TwoWire *wire,
            uint8_t I2C_address,
            bool enable_temp_compensation = true,
            uint8_t diagnostic_samples_count = 5,
            float zero_threshold_ppm = 1.0f,
            float min_valid_voltage_v = 0.4f,
            float max_valid_voltage_v = 3.1f);

#if SENSORIAE_HAS_FREERTOS
        // The caller owns the semaphore and configures it before starting the tasks.
        void set_semaphore_for_bus(SemaphoreHandle_t semaphore, TickType_t timeout = default_bus_timeout)
        {
            _semaphore_for_bus = semaphore;
            _bus_timeout = timeout;
        }

        void set_semaphore_for_publish(SemaphoreHandle_t &semaphore) { _semaphore_for_publish = semaphore; }
#endif

        bool begin() override;
        void refresh_value() override;

        Diagnostic_Status run_diagnostic();

        void set_force_publish_invalid_ppm(bool enable) { _force_publish_invalid_ppm = enable; }
        bool get_force_publish_invalid_ppm() const { return _force_publish_invalid_ppm; }

        //! Non const: internamente dipende dallo stato aggiornato da metodi DFRobot non const
        bool is_current_reading_valid_for_ppm_publish();

        DFRobot_GAS_I2C &get_gas_object() { return _gas; }

        Class_PPM_Channel &get_ppm_channel() { return _ppm_channel; }
        Class_Temperature_Channel &get_temperature_channel() { return _temperature_channel; }
        Class_Voltage_Channel &get_voltage_channel() { return _voltage_channel; }
        Class_Diagnostic_Channel &get_diagnostic_channel() { return _diagnostic_channel; }

        // TODO forse da mettere private
        float get_last_ppm() const { return _last_ppm; }
        float get_last_temperature_c() const { return _last_temperature_c; }
        float get_last_voltage_v() const { return _last_voltage_v; }
        bool get_last_type_is_co() const { return _last_type_is_co; }
        Diagnostic_Status get_last_status() const { return _last_status; }

        static const char *diagnostic_status_to_string(Diagnostic_Status status);

    protected:
        //! Non const: queryGasType() nella libreria DFRobot non è const
        bool _read_type_is_co();
    };
}

#include "dfrobot_co_sensor_i2c.tpp"

#else

namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_DFROBOT_CO_SENSOR_I2C
    struct DFRobot_CO_Sensor_I2C
    {
        static void require_macro_defined()
        {
            static_assert(always_false<TYPE_PPM>::value,
                          "\n\n ❌ ⚠️ 🔧 WRONG CONFIGURATION: YOU ARE TRYING TO INSTANTIATE A DFRobot_CO_Sensor_I2C WITHOUT DEFINING IT IN THE SensoriAE_user_configuration.h FILE \n\n");
        }

        DFRobot_CO_Sensor_I2C(...)
        {
            require_macro_defined();
        }
    };
}

#endif

#undef TEMPLATE_INSTANTIATION_MACRO_FOR_DFROBOT_CO_SENSOR_I2C
#undef TEMPLATE_ARGUMENTS_MACRO_FOR_DFROBOT_CO_SENSOR_I2C
