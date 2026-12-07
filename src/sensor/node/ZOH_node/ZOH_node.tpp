#pragma once

#include "ZOH_node.hpp"

namespace SensoriAE::Node
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_ZOH_NODE
    bool ZOH_Node<TEMPLATE_ARGUMENTS_MACRO_FOR_ZOH_NODE>::update(const Dev_stuff::Abstract_Sample &temp_sample)
    {
        bool handled = false;

        if (temp_sample.get_type_id() == this->input_type_id())
        {
            // SensoriAE_DBG("Size: " + String(_samples.size()));

            // Facciamo il cast direttamente senza allocare memoria
            _samples.push_back(*static_cast<const INPUT_SAMPLE_TYPE *>(&temp_sample));

            this->_t_newest = _samples.newest_element().get_time_since_boot_in_microseconds();
            this->_t_oldest = _samples.oldest_element().get_time_since_boot_in_microseconds();

            handled = true;
            SensoriAE_DBG("ZOH Node Updated (Concrete Sample template) with value: " + String(_samples.newest_element().to_string()));

            this->send_message(); //* manda il messaggio al mediator
        }
        else
        {
            SensoriAE_ERR("ZOH Node -> static cast NOT COMPATIBLE!");
        }

        return handled;
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_ZOH_NODE
    const Dev_stuff::Abstract_Sample &ZOH_Node<TEMPLATE_ARGUMENTS_MACRO_FOR_ZOH_NODE>::retrieve_processed_sample_at(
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

        const int64_t target_signed = epoch_in_micros - offset;
        if (target_signed < 0)
        {
            node_op_result = Dev_stuff::NODE_OP_RESULT::ERROR_TARGET_TIME_IS_NEGATIVE;
            return INPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();
        }

        const uint64_t t_req = static_cast<uint64_t>(target_signed);

        const uint64_t t_min = _samples.oldest_element().get_time_since_boot_in_microseconds();
        const uint64_t t_max = _samples.newest_element().get_time_since_boot_in_microseconds();

        if (t_req < t_min)
        {
            node_op_result = Dev_stuff::NODE_OP_RESULT::SAMPLE_TOO_OLD;
            return INPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();
        }

        if (t_req <= t_max)
        {
            node_op_result = Dev_stuff::NODE_OP_RESULT::OK;
            return this->get_sample_at(epoch_in_micros, offset);
        }

        if ((t_req - t_max) <= _forward_hold_time_us)
        {
            node_op_result = Dev_stuff::NODE_OP_RESULT::OK;
            return this->get_sample_at(epoch_in_micros, offset);
        }

        node_op_result = Dev_stuff::NODE_OP_RESULT::SAMPLE_NOT_YET_AVAILABLE;
        return INPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();
    }

    TEMPLATE_INSTANTIATION_MACRO_FOR_ZOH_NODE
    const INPUT_SAMPLE_TYPE &ZOH_Node<TEMPLATE_ARGUMENTS_MACRO_FOR_ZOH_NODE>::get_sample_at(const int64_t &epoch_in_micros, const int64_t &offset) const
    {
        // Input validation
        if (_samples.empty() || epoch_in_micros < 0 || offset < 0)
        {
            SensoriAE_ERR("ZOH Node -> get_sample_at -> invalid input or empty buffer");
            return INPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();
        }

        const int64_t target_signed = epoch_in_micros - offset;
        if (target_signed < 0)
        {
            SensoriAE_ERR("ZOH Node -> get_sample_at -> negative target time");
            return INPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();
        }

        const size_t vector_size = _samples.size();

        // target time = epoch - offset
        const uint64_t t1 = static_cast<uint64_t>(target_signed);

        const uint64_t t_min = _samples.oldest_element().get_time_since_boot_in_microseconds();
        const uint64_t t_max = _samples.newest_element().get_time_since_boot_in_microseconds();

        SensoriAE_DBG("target: " + String(t1) +
                      " min: " + String(t_min) +
                      " max: " + String(t_max) +
                      " size: " + String(vector_size) +
                      " hold: " + String(_forward_hold_time_us));

        // fuori range -> nessun dato prima del primo sample, hold sull'ultimo sample se entro finestra ZOH
        if (t1 < t_min)
        {
            SensoriAE_ERR("ZOH Node -> get_sample_at -> target before oldest sample");
            return INPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();
        }

        if (t1 >= t_max)
        {
            if ((t1 - t_max) <= _forward_hold_time_us)
                return _samples.newest_element();

            SensoriAE_ERR("ZOH Node -> get_sample_at -> target after newest sample and outside hold window");
            return INPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();
        }

        // ricerca lineare (da sostituire con binary search)
        int i = static_cast<int>(vector_size) - 1;
        while (i >= 0 && _samples.at(i).get_time_since_boot_in_microseconds() > t1)
            --i;

        if (i < 0)
        {
            SensoriAE_ERR("ZOH Node -> get_sample_at -> internal search error");
            return INPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();
        }

        return _samples.at(i);
    }

}
