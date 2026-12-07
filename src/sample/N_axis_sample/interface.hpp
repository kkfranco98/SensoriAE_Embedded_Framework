#pragma once

#include "sample/abstract_sample/abstract_sample.hpp"

namespace SensoriAE::Dev_stuff
{
    class Interface_N_Axis_Sample : public Dev_stuff::Abstract_Sample
    {
    public:
        Interface_N_Axis_Sample(uint64_t t = 0, byte sample_id = 0x00) : Dev_stuff::Abstract_Sample(t, sample_id) {}
        Interface_N_Axis_Sample(const Interface_N_Axis_Sample &other) : Dev_stuff::Abstract_Sample(other) {}

        virtual size_t how_many_axes() const = 0;
        virtual Helper::Sample_Type get_sample_type() const = 0;
        virtual const void *get_raw_values() const = 0;
        virtual size_t get_raw_values_size() const = 0;

        void accept_exporter(Dev_stuff::Exporter_Interface &exporter, Print &out) const override { exporter.export_sample(*this, out); }
    };
}