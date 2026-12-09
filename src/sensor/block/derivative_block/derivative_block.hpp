#pragma once

#include "sensor/block/abstract_block/abstract_block.h"

#include <FIR_Filter_post_multiplication/FIR_Filter_post_multiplication.hpp>

namespace SensoriAE::Block
{
    template <class INPUT_SAMPLE_TYPE, typename OUTPUT_SAMPLE_VALUE_TYPE, byte OUTPUT_BYTE_ID>
    class Derivative_Block : public Dev_stuff::Abstract_Block
    {
    public:
        using T = typename INPUT_SAMPLE_TYPE::value_type;

        using OUTPUT_SAMPLE_TYPE =
            Samples::N_Axis_Sample<OUTPUT_SAMPLE_VALUE_TYPE,
                                   SensoriAE_DERIVATIVE_OF(INPUT_SAMPLE_TYPE::_measurement_unit),
                                   INPUT_SAMPLE_TYPE::axes>;

    private:
        std::array<FIR_Filters::FIR_Filter_post_multiplication<OUTPUT_SAMPLE_VALUE_TYPE, 2>,
                   INPUT_SAMPLE_TYPE::axes>
            _filters_for_derivative;

        Subject::Single_Channel_Subject<OUTPUT_SAMPLE_TYPE> _output_channel;

    private:
        bool update(const Dev_stuff::Abstract_Sample &temp_sample) override
        {
            bool handled = false;

            if (temp_sample.get_type_id() == this->input_type_id())
            {
                auto casted_sample = (*static_cast<const INPUT_SAMPLE_TYPE *>(&temp_sample));

                for (size_t i = 0; i < INPUT_SAMPLE_TYPE::axes; i++)
                {
                    _filters_for_derivative[i].add_sample(casted_sample.axis(i),
                                                          casted_sample.get_time_since_boot_in_microseconds(),
                                                          FIR_Filters::TimeUnit::MICROSECONDS);
                }

                handled = true;
                SensoriAE_DBG("Derivative Block Updated with: " + casted_sample.to_string());

                if (this->is_ready())
                {
                    N_Axis_Value<OUTPUT_SAMPLE_VALUE_TYPE, INPUT_SAMPLE_TYPE::axes> derivative_value;

                    for (size_t i = 0; i < INPUT_SAMPLE_TYPE::axes; i++)
                    {
                        derivative_value[i] = _filters_for_derivative[i].get_instantaneous_derivative();
                    }

                    _output_channel.publish(OUTPUT_SAMPLE_TYPE(derivative_value, casted_sample.get_time_since_boot_in_microseconds(), OUTPUT_BYTE_ID));
                }
                else
                {
                    SensoriAE_DBG(" 🤷‍♂️ Derivative Block NOT READY!");
                }
            }
            else
            {
                SensoriAE_ERR("Derivative Block -> static cast NOT COMPATIBLE!");
            }

            return handled;
        }

    public:
        bool is_ready() override { return _filters_for_derivative.at(0).filter_is_loaded(); }

        void reset() override
        {
            for (size_t i = 0; i < INPUT_SAMPLE_TYPE::axes; i++)
            {
                _filters_for_derivative[i].reset();
            }
        }

        Subject::Single_Channel_Subject<OUTPUT_SAMPLE_TYPE> &get_output_channel() { return _output_channel; }

        static constexpr uint32_t input_type_id() { return INPUT_SAMPLE_TYPE::type_id(); }
        static constexpr uint32_t output_type_id() { return OUTPUT_SAMPLE_TYPE::type_id(); }
    };
}
