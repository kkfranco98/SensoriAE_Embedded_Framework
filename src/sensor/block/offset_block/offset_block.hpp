#pragma once

#include "sensor/block/abstract_block/abstract_block.h"

namespace SensoriAE::Block
{
#define TEMPLATE_INSTANTIATION_MACRO_FOR_OFFSET \
    template <class INPUT_SAMPLE_TYPE>

#define TEMPLATE_ARGUMENTS_MACRO_FOR_OFFSET \
    INPUT_SAMPLE_TYPE

    TEMPLATE_INSTANTIATION_MACRO_FOR_OFFSET
    class Offset_Block : public Dev_stuff::Abstract_Block
    {
    private:
        using OUTPUT_SAMPLE_TYPE = INPUT_SAMPLE_TYPE;
        Subject::Single_Channel_Subject<OUTPUT_SAMPLE_TYPE> _output_channel;

        using value_type = typename INPUT_SAMPLE_TYPE::value_type;
        static constexpr size_t axes = INPUT_SAMPLE_TYPE::axes;

        using offset_type = SensoriAE::N_Axis_Value<value_type, axes>;
        offset_type offset;

        bool update(const Dev_stuff::Abstract_Sample &temp_sample) override
        {
            if (temp_sample.get_type_id() == INPUT_SAMPLE_TYPE::type_id())
            {
                auto casted_sample = (*static_cast<const INPUT_SAMPLE_TYPE *>(&temp_sample));

                offset_type offseted_value = casted_sample.get_value() + offset;

                OUTPUT_SAMPLE_TYPE output_sample(offseted_value, casted_sample.get_time_since_boot_in_microseconds(), casted_sample.get_sample_id());

                _output_channel.publish(output_sample);

                return true;
            }
            else
            {
                SensoriAE_ERR("Offset Block -> static cast NOT COMPATIBLE!");
                return false;
            }
        }

    public:
        void reset() override {};
        bool is_ready() override { return true; }

        template <size_t A = axes>
        typename std::enable_if<A == 1, void>::type
        set_offset(value_type scalar_offset)
        {
            offset[0] = scalar_offset;
        }

        template <size_t A = axes>
        typename std::enable_if<(A > 1), void>::type
        set_offset(const offset_type &new_offset)
        {
            offset = new_offset;
        }

    public:
        Subject::Single_Channel_Subject<OUTPUT_SAMPLE_TYPE> &get_output_channel() { return _output_channel; }

        static constexpr uint32_t input_type_id() { return INPUT_SAMPLE_TYPE::type_id(); }
        static constexpr uint32_t output_type_id() { return OUTPUT_SAMPLE_TYPE::type_id(); }
    };
}