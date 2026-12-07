#pragma once

#include "window_maxmin_node.hpp"

namespace SensoriAE::Node
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_WINDOW_MINMAX_NODE
    bool Window_MinMax_Node<TEMPLATE_ARGUMENTS_MACRO_FOR_WINDOW_MINMAX_NODE>::update(const Dev_stuff::Abstract_Sample &temp_sample)
    {
        if (temp_sample.get_type_id() != this->input_type_id())
        {
            SensoriAE_ERR("Window_MinMax_Node -> static cast NOT COMPATIBLE!");
            return false;
        }

        const INPUT_SAMPLE_TYPE &new_sample = *static_cast<const INPUT_SAMPLE_TYPE *>(&temp_sample);

        _samples.push_back(new_sample);

        this->_t_oldest = _samples.oldest_element().get_time_since_boot_in_microseconds();
        this->_t_newest = _samples.newest_element().get_time_since_boot_in_microseconds();

        SensoriAE_DBG("Window_MinMax_Node -> sample stored: " + String(_samples.newest_element().to_string()));
        this->send_message();
        return true;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_WINDOW_MINMAX_NODE
    bool Window_MinMax_Node<TEMPLATE_ARGUMENTS_MACRO_FOR_WINDOW_MINMAX_NODE>::clear_all_updates()
    {
        _samples = Tiny_Ring_Buffer<INPUT_SAMPLE_TYPE, N>();
        this->_t_oldest = 0;
        this->_t_newest = 0;
        return true;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_WINDOW_MINMAX_NODE
    bool Window_MinMax_Node<TEMPLATE_ARGUMENTS_MACRO_FOR_WINDOW_MINMAX_NODE>::is_better(const INPUT_SAMPLE_TYPE &candidate,
                                                                                        const INPUT_SAMPLE_TYPE &current) const
    {
        const auto candidate_value = candidate.get_value();
        const auto current_value = current.get_value();

        if (_mode == MinMax_Mode::MAX)
            return candidate_value > current_value;

        return candidate_value < current_value;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_WINDOW_MINMAX_NODE
    bool Window_MinMax_Node<TEMPLATE_ARGUMENTS_MACRO_FOR_WINDOW_MINMAX_NODE>::is_sample_valid_for_request(const int64_t &epoch_in_micros,
                                                                                                          const int64_t &offset) const
    {
        if (_samples.empty())
            return false;

        if (epoch_in_micros < 0 || offset < 0)
            return false;

        const int64_t target_time = epoch_in_micros - offset;
        if (target_time < 0)
            return false;

        const uint64_t t_req = static_cast<uint64_t>(target_time);

        const uint64_t t_newest = _samples.newest_element().get_time_since_boot_in_microseconds();

        if (t_req > t_newest && (t_req - t_newest) > _window_close_tolerance_us)
            return false;

        const uint64_t window_start = (t_req >= _valid_window_us) ? (t_req - _valid_window_us) : 0;

        if (window_start < _samples.oldest_element().get_time_since_boot_in_microseconds())
            return false;

        for (size_t i = 0; i < _samples.size(); i++)
        {
            const uint64_t t_sample = _samples.at(i).get_time_since_boot_in_microseconds();

            if (t_sample >= window_start && t_sample <= t_req)
                return true;
        }

        return false;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_WINDOW_MINMAX_NODE
    const Dev_stuff::Abstract_Sample &Window_MinMax_Node<TEMPLATE_ARGUMENTS_MACRO_FOR_WINDOW_MINMAX_NODE>::retrieve_processed_sample_at(
        Dev_stuff::NODE_OP_RESULT &node_op_result,
        const int64_t &epoch_in_micros,
        const int64_t &offset) const
    {
        if (_samples.empty())
        {
            node_op_result = Dev_stuff::NODE_OP_RESULT::SAMPLE_NOT_YET_AVAILABLE;
            return INPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();
        }

        if (epoch_in_micros < 0 || offset < 0)
        {
            node_op_result = Dev_stuff::NODE_OP_RESULT::ERROR_INVALID_REQUEST;
            return INPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();
        }

        const int64_t target_time_signed = epoch_in_micros - offset;
        if (target_time_signed < 0)
        {
            node_op_result = Dev_stuff::NODE_OP_RESULT::ERROR_TARGET_TIME_IS_NEGATIVE;
            return INPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();
        }

        const uint64_t t_req = static_cast<uint64_t>(target_time_signed);
        const uint64_t t_oldest = _samples.oldest_element().get_time_since_boot_in_microseconds();
        const uint64_t t_newest = _samples.newest_element().get_time_since_boot_in_microseconds();

        if (t_req < t_oldest)
        {
            node_op_result = Dev_stuff::NODE_OP_RESULT::SAMPLE_TOO_OLD;
            return INPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();
        }

        if (t_req > t_newest && (t_req - t_newest) > _window_close_tolerance_us)
        {
            node_op_result = Dev_stuff::NODE_OP_RESULT::SAMPLE_NOT_YET_AVAILABLE;
            return INPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();
        }

        const uint64_t window_start = (t_req >= _valid_window_us) ? (t_req - _valid_window_us) : 0;

        if (window_start < t_oldest)
        {
            node_op_result = Dev_stuff::NODE_OP_RESULT::SAMPLE_TOO_OLD;
            return INPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();
        }

        bool found = false;
        size_t best_index = 0;

        for (size_t i = 0; i < _samples.size(); i++)
        {
            const INPUT_SAMPLE_TYPE &candidate = _samples.at(i);
            const uint64_t t_sample = candidate.get_time_since_boot_in_microseconds();

            if (t_sample < window_start || t_sample > t_req)
                continue;

            if (!found || is_better(candidate, _samples.at(best_index)))
            {
                best_index = i;
                found = true;
            }
        }

        if (!found)
        {
            node_op_result = Dev_stuff::NODE_OP_RESULT::SAMPLE_TOO_OLD;
            return INPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();
        }

        node_op_result = Dev_stuff::NODE_OP_RESULT::OK;
        return _samples.at(best_index);
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_WINDOW_MINMAX_NODE
    const INPUT_SAMPLE_TYPE &Window_MinMax_Node<TEMPLATE_ARGUMENTS_MACRO_FOR_WINDOW_MINMAX_NODE>::get_best_sample() const
    {
        if (_samples.empty())
            return INPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();

        size_t best_index = 0;

        for (size_t i = 1; i < _samples.size(); i++)
        {
            if (is_better(_samples.at(i), _samples.at(best_index)))
                best_index = i;
        }

        return _samples.at(best_index);
    }
}
