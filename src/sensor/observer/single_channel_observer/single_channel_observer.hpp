#pragma once

#include "sensor/observer/abstract_observer/abstract_observer.h"
#include "utility/utility.h"

namespace SensoriAE::Observer
{

#define TEMPLATE_INSTANTIATION_MACRO_FOR_SINGLE_CHANNEL_OBSERVER \
    template <class INPUT_SAMPLE_TYPE>

#define TEMPLATE_ARGUMENTS_MACRO_FOR_SINGLE_CHANNEL_OBSERVER \
    INPUT_SAMPLE_TYPE

    TEMPLATE_INSTANTIATION_MACRO_FOR_SINGLE_CHANNEL_OBSERVER
    class Single_Channel_Observer : public Dev_stuff::Abstract_Observer
    {
    protected:
        INPUT_SAMPLE_TYPE _sample;

    private:
        bool update(const Dev_stuff::Abstract_Sample &temp_sample) override
        {
            bool handled = false;
            if (temp_sample.get_type_id() == this->input_type_id())
            {
                _sample = *static_cast<const INPUT_SAMPLE_TYPE *>(&temp_sample);
                this->_last_update_in_microseconds = SensoriAE::Time::Micros_Timer::get_micros();
                handled = true;

                SensoriAE_DBG("Observer Updated (Concrete Sample template) with sample: " + _sample.to_string());

                if (!_sample.is_valid())
                    SensoriAE_WARN("🧨 Sample is not valid!");
            }
            else
            {
                SensoriAE_ERR("static cast NOT COMPATIBLE!");
            }
            return handled;
        }

    public:
        bool is_ready() override { return this->at_least_one_update(); }

        bool clear_all_updates() override
        {
            this->_sample.set_to_invalid();
            this->_last_update_in_microseconds = 0;
            return true;
        }

        const INPUT_SAMPLE_TYPE &get_newest_sample() { return _sample; }

        static constexpr uint32_t input_type_id() { return INPUT_SAMPLE_TYPE::type_id(); }
    };

}
