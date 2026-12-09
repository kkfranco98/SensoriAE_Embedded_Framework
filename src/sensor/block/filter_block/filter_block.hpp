#pragma once

#include "sensor/block/abstract_block/abstract_block.h"

#include <basics/Sample.hpp>

namespace SensoriAE::Block
{
    template <class FILTER_TYPE, class INPUT_SAMPLE_TYPE, byte OUTPUT_BYTE_ID>
    class Filter_Block : public Dev_stuff::Abstract_Block
    {
    public:
        // Recuperiamo automaticamente il tipo numerico usato dal filtro
        using T = typename FILTER_TYPE::value_type; // TODO trovare un nome più significativo

    private:
        // lo faccio con il duck typing in modo che può essere un qualsiasi filtro FIR o IIR basta che espone gli stessi metodi
        std::array<FILTER_TYPE, INPUT_SAMPLE_TYPE::axes> _filters;

        using OUTPUT_SAMPLE_TYPE = INPUT_SAMPLE_TYPE;
        Subject::Single_Channel_Subject<OUTPUT_SAMPLE_TYPE> _output_channel;

    private:
        bool update(const Dev_stuff::Abstract_Sample &temp_sample) override
        {
            bool handled = false;
            if (temp_sample.get_type_id() == INPUT_SAMPLE_TYPE::type_id())
            {

                auto casted_sample = (*static_cast<const INPUT_SAMPLE_TYPE *>(&temp_sample));

                for (size_t i = 0; i < INPUT_SAMPLE_TYPE::axes; i++)
                {
                    _filters[i].add_sample(casted_sample.axis(i),
                                           casted_sample.get_time_since_boot_in_microseconds(),
                                           FIR_Filters::TimeUnit::MICROSECONDS);
                    handled = true;
                }

                if (this->is_ready())
                {
                    N_Axis_Value<T, INPUT_SAMPLE_TYPE::axes> filtered_value;

                    for (size_t i = 0; i < INPUT_SAMPLE_TYPE::axes; i++)
                    {
                        filtered_value[i] = _filters[i].get_filtered_value();
                    }

                    _output_channel.publish(Samples::N_Axis_Sample<T, INPUT_SAMPLE_TYPE::_measurement_unit, INPUT_SAMPLE_TYPE::axes>(filtered_value, casted_sample.get_time_since_boot_in_microseconds(), OUTPUT_BYTE_ID));
                }
                else
                {
                    SensoriAE_DBG(" 🤷‍♂️ Filter Block NOT READY!");
                }
            }
            return handled;
        }

    public:
        // Feed all axis filters together and use the first one for the readiness check.
        bool is_ready() override { return _filters.at(0).filter_is_loaded(); }

        void reset() override
        {
            for (size_t i = 0; i < INPUT_SAMPLE_TYPE::axes; i++)
            {
                _filters[i].reset();
            }
        }

    public:
        Subject::Single_Channel_Subject<OUTPUT_SAMPLE_TYPE> &get_output_channel() { return _output_channel; }

        static constexpr uint32_t input_type_id() { return INPUT_SAMPLE_TYPE::type_id(); }
        static constexpr uint32_t output_type_id() { return OUTPUT_SAMPLE_TYPE::type_id(); }
    };
}
