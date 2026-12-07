#pragma once

#include "sensor/node/abstract_node/abstract_node.hpp"
#include "utility/N_axis_value.h"

#include <TinyRingBuffer.h>
#include <cstddef>
#include <type_traits>

namespace SensoriAE::Node
{
#define TEMPLATE_INSTANTIATION_MACRO_FOR_WINDOW_AVERAGE_NODE \
    template <class INPUT_SAMPLE_TYPE, class OUTPUT_SAMPLE_TYPE, size_t N>

#define TEMPLATE_ARGUMENTS_MACRO_FOR_WINDOW_AVERAGE_NODE \
    INPUT_SAMPLE_TYPE, OUTPUT_SAMPLE_TYPE, N

    TEMPLATE_INSTANTIATION_MACRO_FOR_WINDOW_AVERAGE_NODE
    class Window_Average_Node : public Dev_stuff::Abstract_Node
    {
    protected:
        Tiny_Ring_Buffer<INPUT_SAMPLE_TYPE, N> _samples;
        mutable OUTPUT_SAMPLE_TYPE _average_sample;

        uint64_t _valid_window_us = 0;
        uint64_t _window_close_tolerance_us = 0;

    public:
        Window_Average_Node() = delete;
        Window_Average_Node(Window_Average_Node &&) = delete;

        Window_Average_Node(uint64_t valid_window_us,
                            uint64_t window_close_tolerance_us = 0)
            : _valid_window_us(valid_window_us),
              _window_close_tolerance_us(window_close_tolerance_us)
        {
            require_valid_sample_type();
        }

        static void require_valid_sample_type()
        {
            static_assert(std::is_base_of<Dev_stuff::Abstract_Sample, INPUT_SAMPLE_TYPE>::value,
                          "\n\n ⚠️  📫 ❌ WRONG WINDOW_AVERAGE NODE CONFIGURATION: Input template argument must be derived from Abstract_Sample \n\n");

            static_assert(std::is_base_of<Dev_stuff::Abstract_Sample, OUTPUT_SAMPLE_TYPE>::value,
                          "\n\n ⚠️  📫 ❌ WRONG WINDOW_AVERAGE NODE CONFIGURATION: Output template argument must be derived from Abstract_Sample \n\n");

            static_assert(INPUT_SAMPLE_TYPE::axes == OUTPUT_SAMPLE_TYPE::axes,
                          "\n\n ⚠️  📫 ❌ WRONG WINDOW_AVERAGE NODE CONFIGURATION: Input and output samples must have the same number of axes \n\n");

            static_assert(INPUT_SAMPLE_TYPE::_measurement_unit == OUTPUT_SAMPLE_TYPE::_measurement_unit,
                          "\n\n ⚠️  📫 ❌ WRONG WINDOW_AVERAGE NODE CONFIGURATION: Input and output samples must have the same measurement unit \n\n");
        }

        bool update(const Dev_stuff::Abstract_Sample &temp_sample) override;

        const Dev_stuff::Abstract_Sample &retrieve_processed_sample_at(
            Dev_stuff::NODE_OP_RESULT &node_op_result,
            const int64_t &epoch_in_micros,
            const int64_t &offset) const override;

        bool is_ready() override { return !_samples.empty(); }

        bool clear_all_updates() override;

        static constexpr uint32_t input_type_id() { return INPUT_SAMPLE_TYPE::type_id(); }

        void set_valid_window_us(uint64_t valid_window_us) { _valid_window_us = valid_window_us; }

        uint64_t get_valid_window_us() const { return _valid_window_us; }

        void set_window_close_tolerance_us(uint64_t window_close_tolerance_us) { _window_close_tolerance_us = window_close_tolerance_us; }

        uint64_t get_window_close_tolerance_us() const { return _window_close_tolerance_us; }
    };
}

#include "window_average_node.tpp"
