#pragma once

#include "sensor/block/abstract_block/abstract_block.h"
#include "sensor/subject/include.h"

#include <array>

namespace SensoriAE::Block
{
    template <class INPUT_SAMPLE_TYPE>
    class Demux : public Dev_stuff::Abstract_Block // TODO da testare
    {
    private:
        static constexpr size_t CHANNELS = INPUT_SAMPLE_TYPE::axes;
        using OUTPUT_SAMPLE_TYPE = INPUT_SAMPLE_TYPE;
        using output_channel_type = Subject::Single_Channel_Subject<OUTPUT_SAMPLE_TYPE>;

    public:
        using selector_fn_t = size_t (*)(const INPUT_SAMPLE_TYPE &sample);

    private:
        std::array<output_channel_type, CHANNELS> _output_channels;
        selector_fn_t _selector = nullptr;

    private:
        bool update(const Dev_stuff::Abstract_Sample &temp_sample) override
        {
            if (temp_sample.get_type_id() != INPUT_SAMPLE_TYPE::type_id())
            {
                SensoriAE_ERR("Demux -> input type mismatch!");
                return false;
            }

            if (_selector == nullptr)
            {
                SensoriAE_ERR("Demux -> selector not set!");
                return false;
            }

            const INPUT_SAMPLE_TYPE &casted_sample =
                *static_cast<const INPUT_SAMPLE_TYPE *>(&temp_sample);

            const size_t selected_channel = _selector(casted_sample);

            if (selected_channel >= CHANNELS)
            {
                SensoriAE_ERR("Demux -> selector returned invalid channel index!");
                return false;
            }

            _output_channels[selected_channel].publish(casted_sample);
            return true;
        }

    public:
        void set_selector(selector_fn_t selector) { _selector = selector; }

        bool is_ready() override
        {
            return (_selector != nullptr);
        }

        void reset() override
        {
            // nessuno stato interno da resettare
        }

    public:
        output_channel_type &get_output_channel_at(size_t index)
        {
            return _output_channels.at(index);
        }

        template <size_t INDEX>
        output_channel_type &get_output_channel()
        {
            static_assert(INDEX < CHANNELS, "Demux -> output channel index out of range");
            return _output_channels[INDEX];
        }

        static constexpr uint32_t input_type_id() { return INPUT_SAMPLE_TYPE::type_id(); }
        static constexpr uint32_t output_type_id() { return OUTPUT_SAMPLE_TYPE::type_id(); }
        static constexpr size_t channels() { return CHANNELS; }
    };
}