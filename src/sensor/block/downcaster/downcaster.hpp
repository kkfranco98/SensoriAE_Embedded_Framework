#pragma once

#include "sensor/block/abstract_block/abstract_block.h"

namespace SensoriAE::Block
{
#define TEMPLATE_INSTANTIATION_MACRO_FOR_DOWNCASTER \
    template <class INPUT_SAMPLE_TYPE, class OUTPUT_SAMPLE_TYPE>

#define TEMPLATE_ARGUMENTS_MACRO_FOR_DOWNCASTER \
    INPUT_SAMPLE_TYPE, OUTPUT_SAMPLE_TYPE

    TEMPLATE_INSTANTIATION_MACRO_FOR_DOWNCASTER
    class Downcaster : public Dev_stuff::Abstract_Block
    {
    private:
        Subject::Single_Channel_Subject<OUTPUT_SAMPLE_TYPE> _output_channel;

        bool update(const Dev_stuff::Abstract_Sample &temp_sample) override
        {
            if (temp_sample.get_type_id() == INPUT_SAMPLE_TYPE::type_id())
            {
                auto casted_sample = (*static_cast<const INPUT_SAMPLE_TYPE *>(&temp_sample));
                _output_channel.publish(OUTPUT_SAMPLE_TYPE(casted_sample));

                return true;
            }
            else
            {
                SensoriAE_ERR("Downcaster -> static cast NOT COMPATIBLE!");
                return false;
            }
        }

    public:
        void reset() override {};                 // non ha stati o oggetti da resettare anche se in teoria si può resettare last_update_in_microseconds
        bool is_ready() override { return true; } // essendo un downcaster è sempre ready (non ha qualcosa da caricare come un filtro)

    public:
        Subject::Single_Channel_Subject<OUTPUT_SAMPLE_TYPE> &get_output_channel() { return _output_channel; }

        static constexpr uint32_t input_type_id() { return INPUT_SAMPLE_TYPE::type_id(); }
        static constexpr uint32_t output_type_id() { return OUTPUT_SAMPLE_TYPE::type_id(); }
    };
}