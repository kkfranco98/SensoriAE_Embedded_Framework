#pragma once

#include "sensor/node/abstract_node/abstract_node.hpp"

#include <TinyRingBuffer.h>

namespace SensoriAE::Node
{
#define TEMPLATE_INSTANTIATION_MACRO_FOR_WINDOW_MINMAX_NODE \
    template <class INPUT_SAMPLE_TYPE, size_t N>

#define TEMPLATE_ARGUMENTS_MACRO_FOR_WINDOW_MINMAX_NODE \
    INPUT_SAMPLE_TYPE, N

    enum class MinMax_Mode : uint8_t
    {
        MIN,
        MAX
    };

    TEMPLATE_INSTANTIATION_MACRO_FOR_WINDOW_MINMAX_NODE
    class Window_MinMax_Node : public Dev_stuff::Abstract_Node
    {
    protected:
        Tiny_Ring_Buffer<INPUT_SAMPLE_TYPE, N> _samples;

        uint64_t _valid_window_us = 0;
        uint64_t _window_close_tolerance_us = 0;
        MinMax_Mode _mode = MinMax_Mode::MAX;

    public:
        Window_MinMax_Node () = delete;
        Window_MinMax_Node ( Window_MinMax_Node && ) = delete;

        Window_MinMax_Node(uint64_t valid_window_us,
                           MinMax_Mode mode,
                           uint64_t window_close_tolerance_us = 0)
            : _valid_window_us(valid_window_us),
              _window_close_tolerance_us(window_close_tolerance_us),
              _mode(mode)
        {
            require_valid_sample_type();
        }

        static void require_valid_sample_type()
        {
            static_assert(std::is_base_of<Dev_stuff::Abstract_Sample, INPUT_SAMPLE_TYPE>::value,
                          "\n\n ⚠️  📫 ❌ WRONG WINDOW_MINMAX NODE CONFIGURATION: Template argument must be derived from Abstract_Sample \n\n");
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

        MinMax_Mode get_mode() const { return _mode; }

        [[deprecated("Window_MinMax_Node::get_best_sample() is not time-window aware. Use retrieve_processed_sample_at().")]]
        const INPUT_SAMPLE_TYPE &get_best_sample() const;

    protected:
        bool is_better(const INPUT_SAMPLE_TYPE &candidate,
                       const INPUT_SAMPLE_TYPE &current) const;

        bool is_sample_valid_for_request(const int64_t &epoch_in_micros,
                                         const int64_t &offset) const;
    };
}

#include "window_maxmin_node.tpp"
