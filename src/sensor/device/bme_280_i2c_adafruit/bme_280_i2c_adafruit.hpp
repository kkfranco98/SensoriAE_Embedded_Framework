#pragma once

#include "sensor/device/abstract_device/abstract_device.h"
#include "sensor/subject/include.h"

#define TEMPLATE_INSTANTIATION_MACRO_FOR_BME_280_I2C_ADAFRUIT                                                     \
    template <typename TYPE_PRESSURE, Measurement_Unit PRESSURE_MEASUREMENT_UNIT, byte PRESSURE_BYTE_ID,          \
              typename TYPE_TEMPERATURE, Measurement_Unit TEMPERATURE_MEASUREMENT_UNIT, byte TEMPERATURE_BYTE_ID, \
              typename TYPE_ALTITUDE, Measurement_Unit ALTITUDE_MEASUREMENT_UNIT, byte ALTITUDE_BYTE_ID,          \
              typename TYPE_HUMIDITY, Measurement_Unit HUMIDITY_MEASUREMENT_UNIT, byte HUMIDITY_BYTE_ID>

#define TEMPLATE_ARGUMENTS_MACRO_FOR_BME_280_I2C_ADAFRUIT                    \
    TYPE_PRESSURE, PRESSURE_MEASUREMENT_UNIT, PRESSURE_BYTE_ID,              \
        TYPE_TEMPERATURE, TEMPERATURE_MEASUREMENT_UNIT, TEMPERATURE_BYTE_ID, \
        TYPE_ALTITUDE, ALTITUDE_MEASUREMENT_UNIT, ALTITUDE_BYTE_ID,          \
        TYPE_HUMIDITY, HUMIDITY_MEASUREMENT_UNIT, HUMIDITY_BYTE_ID

#ifdef BME280_I2C_ADAFRUIT_LIBRARY_MOUNTED
// #pragma message("\n" BRIGHT_GREEN "✅ BME280_I2C_ADAFRUIT_LIBRARY_MOUNTED_SUCCESSFULLY" RESET) //TODO da sistemare

#include <Wire.h>
#include <Adafruit_BME280.h>

#if defined(ARDUINO_ARCH_ESP32)
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#endif

namespace SensoriAE::Device
{

#define SEALEVELPRESSURE_HPA (1013.25)

    TEMPLATE_INSTANTIATION_MACRO_FOR_BME_280_I2C_ADAFRUIT
    class BME_280_I2C_Adafruit : public Dev_stuff::Abstract_Device
    {
        static_assert(PRESSURE_MEASUREMENT_UNIT == Measurement_Unit::pressure_ATMOSPHERE or
                          PRESSURE_MEASUREMENT_UNIT == Measurement_Unit::pressure_BAR or
                          PRESSURE_MEASUREMENT_UNIT == Measurement_Unit::pressure_HECTOPASCAL or
                          PRESSURE_MEASUREMENT_UNIT == Measurement_Unit::pressure_MILLIBAR or
                          PRESSURE_MEASUREMENT_UNIT == Measurement_Unit::pressure_PASCAL,
                      "BME280: Measurement Unit pressure not supported");

        static_assert(TEMPERATURE_MEASUREMENT_UNIT == Measurement_Unit::temperature_CELSIUS or
                          TEMPERATURE_MEASUREMENT_UNIT == Measurement_Unit::temperature_FAHRENHEIT or
                          TEMPERATURE_MEASUREMENT_UNIT == Measurement_Unit::temperature_KELVIN,
                      "BME280: Measurement Unit temperature not supported");

        static_assert(ALTITUDE_MEASUREMENT_UNIT == Measurement_Unit::distance_FEET or
                          ALTITUDE_MEASUREMENT_UNIT == Measurement_Unit::distance_KILOMETERS or
                          ALTITUDE_MEASUREMENT_UNIT == Measurement_Unit::distance_METERS,
                      "BME280: Measurement Unit altitude not supported");

        static_assert(HUMIDITY_MEASUREMENT_UNIT == Measurement_Unit::humidity_PERCENTAGE,
                      "BME280: Measurement Unit humidity not supported");

    protected:
        //! ----- I2C address -----
        uint8_t _I2C_address;

        //! ----- sensor -----
        Adafruit_BME280 _bme280;

        //! ----- channels -----
        using Class_Pressure_Channel = Subject::Single_Channel_Subject<Samples::Scalar_Sample<TYPE_PRESSURE, PRESSURE_MEASUREMENT_UNIT>>;
        using Class_Temperature_Channel = Subject::Single_Channel_Subject<Samples::Scalar_Sample<TYPE_TEMPERATURE, TEMPERATURE_MEASUREMENT_UNIT>>;
        using Class_Altitude_Channel = Subject::Single_Channel_Subject<Samples::Scalar_Sample<TYPE_ALTITUDE, ALTITUDE_MEASUREMENT_UNIT>>;
        using Class_Humidity_Channel = Subject::Single_Channel_Subject<Samples::Scalar_Sample<TYPE_HUMIDITY, HUMIDITY_MEASUREMENT_UNIT>>;

        Class_Pressure_Channel _pressure_channel;
        Class_Temperature_Channel _temperature_channel;
        Class_Altitude_Channel _altitude_channel;
        Class_Humidity_Channel _humidity_channel;

#if defined(ARDUINO_ARCH_ESP32)
        static constexpr TickType_t default_semaphore_timeout = pdMS_TO_TICKS(100);
        SemaphoreHandle_t _semaphore_for_bus = nullptr;
        SemaphoreHandle_t _semaphore_for_publish = nullptr;
        TickType_t _bus_timeout = default_semaphore_timeout;
        TickType_t _publish_timeout = default_semaphore_timeout;
#endif

    public:
        BME_280_I2C_Adafruit() = delete;
        BME_280_I2C_Adafruit(const BME_280_I2C_Adafruit &) = delete;

        BME_280_I2C_Adafruit(uint8_t I2C_address);

        bool begin() override;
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

        Adafruit_BME280 &get_bme280_object() { return _bme280; };

        Class_Pressure_Channel &get_pressure_channel() { return _pressure_channel; };
        Class_Temperature_Channel &get_temperature_channel() { return _temperature_channel; };
        Class_Altitude_Channel &get_altitude_channel() { return _altitude_channel; };
        Class_Humidity_Channel &get_humidity_channel() { return _humidity_channel; };
    };
}

#include "bme_280_i2c_adafruit.tpp"

#else
namespace SensoriAE::Device
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_BME_280_I2C_ADAFRUIT
    struct BME_280_I2C_Adafruit
    {
        // questo viene valutato solo se la classe viene istanziata
        static void require_macro_defined()
        {
            static_assert(always_false<TYPE_PRESSURE>::value,
                          "\n\n ❌ ⚠️ 🔧 WRONG CONFIGURATION: YOU ARE TRYING TO INSTANTIATE A BME_280_I2C_Adafruit WITHOUT DEFINING IT IN THE SensoriAE_user_configuration.h FILE \n\n");
        }

        // costruttore
        BME_280_I2C_Adafruit(...)
        {
            require_macro_defined(); // genera errore subito se la classe viene istanziata
        }
    };
}

#endif

#undef TEMPLATE_INSTANTIATION_MACRO_FOR_BME_280_I2C_ADAFRUIT
#undef TEMPLATE_ARGUMENTS_MACRO_FOR_BME_280_I2C_ADAFRUIT
