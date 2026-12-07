#pragma once

#include "window_average_node.hpp"

namespace SensoriAE::Node
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_WINDOW_AVERAGE_NODE
    bool Window_Average_Node<TEMPLATE_ARGUMENTS_MACRO_FOR_WINDOW_AVERAGE_NODE>::update(const Dev_stuff::Abstract_Sample &temp_sample)
    {
        if (temp_sample.get_type_id() != this->input_type_id())
        {
            SensoriAE_ERR("Window_Average_Node -> static cast NOT COMPATIBLE!");
            return false;
        }

        const INPUT_SAMPLE_TYPE &new_sample = *static_cast<const INPUT_SAMPLE_TYPE *>(&temp_sample);

        _samples.push_back(new_sample);

        this->_t_oldest = _samples.oldest_element().get_time_since_boot_in_microseconds();
        this->_t_newest = _samples.newest_element().get_time_since_boot_in_microseconds();

        SensoriAE_DBG("Window_Average_Node -> sample stored: " + String(_samples.newest_element().to_string()));
        this->send_message();
        return true;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_WINDOW_AVERAGE_NODE
    bool Window_Average_Node<TEMPLATE_ARGUMENTS_MACRO_FOR_WINDOW_AVERAGE_NODE>::clear_all_updates()
    {
        _samples = Tiny_Ring_Buffer<INPUT_SAMPLE_TYPE, N>();
        _average_sample.set_to_invalid();
        this->_t_oldest = 0;
        this->_t_newest = 0;
        return true;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_WINDOW_AVERAGE_NODE
    const Dev_stuff::Abstract_Sample &Window_Average_Node<TEMPLATE_ARGUMENTS_MACRO_FOR_WINDOW_AVERAGE_NODE>::retrieve_processed_sample_at(
        Dev_stuff::NODE_OP_RESULT &node_op_result,
        const int64_t &epoch_in_micros,
        const int64_t &offset) const
    {
        if (_samples.empty())
        {
            node_op_result = Dev_stuff::NODE_OP_RESULT::SAMPLE_NOT_YET_AVAILABLE;
            return OUTPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();
        }

        if (epoch_in_micros < 0 || offset < 0)
        {
            node_op_result = Dev_stuff::NODE_OP_RESULT::ERROR_INVALID_REQUEST;
            return OUTPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();
        }

        const int64_t target_time_signed = epoch_in_micros - offset;
        if (target_time_signed < 0)
        {
            node_op_result = Dev_stuff::NODE_OP_RESULT::ERROR_TARGET_TIME_IS_NEGATIVE;
            return OUTPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();
        }

        const uint64_t t_req = static_cast<uint64_t>(target_time_signed);
        const uint64_t t_oldest = _samples.oldest_element().get_time_since_boot_in_microseconds();
        const uint64_t t_newest = _samples.newest_element().get_time_since_boot_in_microseconds();

        if (t_req < t_oldest)
        {
            node_op_result = Dev_stuff::NODE_OP_RESULT::SAMPLE_TOO_OLD;
            return OUTPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();
        }

        if (t_req > t_newest && (t_req - t_newest) > _window_close_tolerance_us)
        {
            node_op_result = Dev_stuff::NODE_OP_RESULT::SAMPLE_NOT_YET_AVAILABLE;
            return OUTPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();
        }

        const uint64_t window_start = (t_req >= _valid_window_us) ? (t_req - _valid_window_us) : 0;

        if (window_start < t_oldest)
        {
            node_op_result = Dev_stuff::NODE_OP_RESULT::SAMPLE_TOO_OLD;
            return OUTPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();
        }

        double sums[OUTPUT_SAMPLE_TYPE::axes] = {};
        size_t count = 0;
        byte output_sample_id = 0x00;

        for (size_t i = 0; i < _samples.size(); i++)
        {
            const INPUT_SAMPLE_TYPE &candidate = _samples.at(i);
            const uint64_t t_sample = candidate.get_time_since_boot_in_microseconds();

            if (t_sample < window_start || t_sample > t_req)
                continue;

            const auto &value = candidate.get_value();
            for (size_t axis = 0; axis < OUTPUT_SAMPLE_TYPE::axes; axis++)
                sums[axis] += static_cast<double>(value[axis]);

            if (count == 0)
                output_sample_id = candidate.get_sample_id();

            count++;
        }

        if (count == 0)
        {
            node_op_result = Dev_stuff::NODE_OP_RESULT::SAMPLE_TOO_OLD;
            return OUTPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();
        }

        SensoriAE::N_Axis_Value<typename OUTPUT_SAMPLE_TYPE::value_type, OUTPUT_SAMPLE_TYPE::axes> average_value;
        for (size_t axis = 0; axis < OUTPUT_SAMPLE_TYPE::axes; axis++)
        {
            average_value[axis] = static_cast<typename OUTPUT_SAMPLE_TYPE::value_type>(sums[axis] / static_cast<double>(count));
        }

        _average_sample.set_sample(average_value, t_req, output_sample_id);

        node_op_result = Dev_stuff::NODE_OP_RESULT::OK;
        return _average_sample;
    }
}
