#pragma once

#include <Arduino.h>

#include "../../utility/utility.h"

#include "exporter/exporter_interface/exporter_interface.hpp"

namespace SensoriAE::Dev_stuff
{
    class Abstract_Sample
    {
    protected:
        uint64_t _time_since_boot_in_microseconds;
        byte _sample_id;

    public:
        Abstract_Sample() : _time_since_boot_in_microseconds(0),
                            _sample_id(0x00) {}

        Abstract_Sample(uint64_t t = 0,
                        byte sample_id = 0x00) : _time_since_boot_in_microseconds(t),
                                                 _sample_id(sample_id) {}

        Abstract_Sample(const Abstract_Sample &other)
        {
            _time_since_boot_in_microseconds = other._time_since_boot_in_microseconds;
            _sample_id = other._sample_id;
        }

        //  virtual ~Abstract_Sample() { Serial.println(" ## DELETE abstract"); }

        virtual bool is_valid() const = 0;

        const byte &get_sample_id() const { return _sample_id; }
        virtual Measurement_Unit get_measurement_unit() const = 0;
        const uint64_t &get_time_since_boot_in_microseconds() const { return _time_since_boot_in_microseconds; }

        virtual Abstract_Sample *clone() const = 0;
        virtual String to_string() const = 0;

        virtual uint32_t get_type_id() const = 0;

        virtual void set_to_invalid() = 0;

        virtual void accept_exporter(Dev_stuff::Exporter_Interface &exporter, Print &out) const = 0; //! questo per visitor
    };
}
