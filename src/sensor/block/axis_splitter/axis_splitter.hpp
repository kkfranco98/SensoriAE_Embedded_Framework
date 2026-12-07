#pragma once

#include "sensor/block/abstract_block/abstract_block.h"
#include "sensor/subject/include.h"

namespace SensoriAE::Block
{

    template <class INPUT_SAMPLE_TYPE, byte... IDS>
    class Axis_Splitter : public Dev_stuff::Abstract_Block
    {
    private:
        static constexpr size_t AXES = INPUT_SAMPLE_TYPE::axes;
        static_assert(sizeof...(IDS) == AXES, "Axis_Splitter: number of byte IDs must match axes");

        using P = typename INPUT_SAMPLE_TYPE::value_type;
        using OUTPUT_SAMPLE_TYPE = Samples::Scalar_Sample<P,
                                                          INPUT_SAMPLE_TYPE::_measurement_unit>;

        std::array<Subject::Single_Channel_Subject<OUTPUT_SAMPLE_TYPE>, INPUT_SAMPLE_TYPE::axes> _output_channels;

        static const std::array<byte, AXES> &byte_ids()
        {
            static const std::array<byte, AXES> ids = {IDS...};
            return ids;
        }

    private:
        bool update(const Dev_stuff::Abstract_Sample &temp_sample) override
        {
            bool handled = false;
            if (temp_sample.get_type_id() == INPUT_SAMPLE_TYPE::type_id())
            {
                auto casted_sample = (*static_cast<const INPUT_SAMPLE_TYPE *>(&temp_sample));
                for (size_t i = 0; i < INPUT_SAMPLE_TYPE::axes; i++)
                {
                    _output_channels[i].publish(OUTPUT_SAMPLE_TYPE(casted_sample.axis(i),
                                                                   casted_sample.get_time_since_boot_in_microseconds(),
                                                                   byte_ids()[i]));
                }

                handled = true;
            }
            else
            {
                SensoriAE_ERR("Axis_Splitter -> static cast NOT COMPATIBLE!");
            }
            return handled;
        }

    public:
        bool is_ready() override { return true; }
        void reset() override {}

    public:
        Subject::Single_Channel_Subject<OUTPUT_SAMPLE_TYPE> &get_output_channel_at(size_t index) { return _output_channels.at(index); }

        static constexpr uint32_t input_type_id() { return INPUT_SAMPLE_TYPE::type_id(); }
        static constexpr uint32_t output_type_id() { return OUTPUT_SAMPLE_TYPE::type_id(); }
    };

}