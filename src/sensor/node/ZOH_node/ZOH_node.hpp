#pragma once

#include "sensor/node/abstract_node/abstract_node.hpp"

#include <TinyRingBuffer.h>

namespace SensoriAE::Node
{
#define TEMPLATE_INSTANTIATION_MACRO_FOR_ZOH_NODE \
    template <class INPUT_SAMPLE_TYPE, size_t N>

#define TEMPLATE_ARGUMENTS_MACRO_FOR_ZOH_NODE \
    INPUT_SAMPLE_TYPE, N

    //*----------------------------------------------------------------------------------------------
    TEMPLATE_INSTANTIATION_MACRO_FOR_ZOH_NODE
    class ZOH_Node : public Dev_stuff::Abstract_Node
    {
    protected:
        Tiny_Ring_Buffer<INPUT_SAMPLE_TYPE, N> _samples;
        uint64_t _forward_hold_time_us = 0;

    public:
        explicit ZOH_Node(uint64_t forward_hold_time_us = 0)
            : _forward_hold_time_us(forward_hold_time_us) { require_valid_sample_type(); }

        static void require_valid_sample_type()
        {
            static_assert(std::is_base_of<Dev_stuff::Abstract_Sample, INPUT_SAMPLE_TYPE>::value,
                          "\n\n ⚠️  📫 ❌ WRONG ZOH NODE CONFIGURATION: Template argument must be derived from Abstract_Sample \n\n");
        }

        void set_forward_hold_time_us(uint64_t v) { _forward_hold_time_us = v; }
        uint64_t get_forward_hold_time_us() const { return _forward_hold_time_us; }

        // virtual ~ZOH_Node() = default;

        bool update(const Dev_stuff::Abstract_Sample &temp_sample) override;

        const Dev_stuff::Abstract_Sample &retrieve_processed_sample_at(Dev_stuff::NODE_OP_RESULT &node_op_result,
                                                                       const int64_t &epoch_in_micros,
                                                                       const int64_t &offset) const override;

        const INPUT_SAMPLE_TYPE &get_sample_at(const int64_t &epoch_in_micros, const int64_t &offset) const;

        const INPUT_SAMPLE_TYPE &get_newest_sample() const
        {
            if (_samples.empty())
                return INPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();

            return _samples.newest_element();
        }

        const INPUT_SAMPLE_TYPE &get_oldest_sample() const
        {
            if (_samples.empty())
                return INPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();

            return _samples.oldest_element();
        }

        bool is_ready() override { return !_samples.empty(); }

        static constexpr uint32_t input_type_id() { return INPUT_SAMPLE_TYPE::type_id(); }
    };
}

#include "ZOH_node.tpp"
