#pragma once

#include <type_traits>
#include "sensor/observer/abstract_observer/abstract_observer.h"

#include "SensoriAE_configuration/SensoriAE_configuration.h"

#include "UnixTime.h"

namespace SensoriAE::Observer
{
    template <class INPUT_SAMPLE_TYPE>
    class Epoch_Offset_Calculator : public Dev_stuff::Abstract_Observer
    {
    public:
        using sample_type = INPUT_SAMPLE_TYPE;
        using value_type = typename sample_type::value_type;

        static constexpr uint32_t input_type_id() { return sample_type::type_id(); }

    private:
        INPUT_SAMPLE_TYPE _last_sample;
        int64_t _offset_us = 0;
        bool _has_offset = false;

        // 📐 Deve essere un sample scalare
        static_assert(sample_type::axes == 1,
                      "\n[❌ 📐  EPOCH OFFSET CALCULATOR] Sample must be SCALAR (axes == 1)");

        // 🔢 Tipo del valore: solo int64_t
        static_assert(std::is_same<value_type, int64_t>::value,
                      "\n[❌ 🔢  EPOCH OFFSET CALCULATOR] value_type must be int64_t");

        // ⏱️ Unità di misura: solo microsecondi
        static_assert(sample_type::_measurement_unit == Measurement_Unit::time_MICRO_SECONDS,
                      "\n[❌ ⏱️  EPOCH OFFSET CALCULATOR] Measurement unit must be MICROSECONDS");

    public:
        Epoch_Offset_Calculator() : _offset_us(0), _has_offset(false) {}
        Epoch_Offset_Calculator(const Epoch_Offset_Calculator &other) = delete;
        Epoch_Offset_Calculator(Epoch_Offset_Calculator &&other) = delete;
        Epoch_Offset_Calculator &operator=(const Epoch_Offset_Calculator &other) = delete;
        Epoch_Offset_Calculator &operator=(Epoch_Offset_Calculator &&other) = delete;
        ~Epoch_Offset_Calculator() {}

        bool is_ready() override { return _has_offset; }
        int64_t get_offset_in_us() const { return _offset_us; }
        int64_t get_last_updated_epoch_in_us() const
        {
            if (!_has_offset)
                return -1;
            return this->_last_sample.get_scalar();
        }

        int64_t get_instantaneous_epoch_in_us() const { return SensoriAE::Time::Micros_Timer::get_micros() + _offset_us; }

        bool clear_all_updates() override
        {
            this->_has_offset = false;
            this->_last_update_in_microseconds = 0;
            this->_offset_us = 0;
            return true;
        }

        void print_datetime()
        {
#if !defined(SENSORIAE_RELEASE_MODE) && !defined(NO_DEBUG_MESSAGES)
            int64_t temp_epoch = this->get_instantaneous_epoch_in_us();

            UnixTime temp_time(0);
            temp_time.getDateTime(temp_epoch / 1e6);

            Serial.println(String(temp_time.year) + "/" + String(temp_time.month) + "/" + String(temp_time.day) + " " +
                           String(temp_time.hour) + ":" + String(temp_time.minute) + ":" + String(temp_time.second) +
                           " (" + String(temp_epoch / 1e3) + " ms)");
#endif
        }

    private:
        bool update(const Dev_stuff::Abstract_Sample &temp_sample) override
        {
            if (temp_sample.get_type_id() != input_type_id())
            {
                SensoriAE_ERR("Epoch_Offset_Calculator -> type_id NOT COMPATIBLE!");
                return false;
            }

            const auto &s = SENSORIAE_SAMPLE_AS(sample_type, temp_sample);

            this->_last_update_in_microseconds = SensoriAE::Time::Micros_Timer::get_micros();

            if (!s.is_valid())
            {
                SensoriAE_WARN("Epoch_Offset_Calculator -> sample not valid");
                return true; // handled, ma offset non aggiornato
            }

            const int64_t temp_epoch_us = s.get_scalar();

            if (temp_epoch_us < 0)
            {
                SensoriAE_WARN("Epoch_Offset_Calculator -> negative temp_epoch_us received");
                return true; // handled, ma offset non aggiornato
            }

            const int64_t epoch_sample_timestamp = (int64_t)s.get_time_since_boot_in_microseconds();

            _offset_us = temp_epoch_us - epoch_sample_timestamp;
            _has_offset = true;

            this->_last_sample = s;

            return true;
        }
    };
}
