#pragma once

#include "sensor/subject/abstract_subject/abstract_subject.h"

#define TEMPLATE_INSTANTIATION_MACRO_FOR_SINGLE_CHANNEL_SUBJECT \
    template <class OUTPUT_SAMPLE_TYPE>

#define TEMPLATE_ARGUMENTS_MACRO_FOR_SINGLE_CHANNEL_SUBJECT \
    OUTPUT_SAMPLE_TYPE

namespace SensoriAE::Subject
{
    TEMPLATE_INSTANTIATION_MACRO_FOR_SINGLE_CHANNEL_SUBJECT
    class Single_Channel_Subject : public Dev_stuff::Abstract_Subject
    {
    public:
        Single_Channel_Subject() = default;

        // wrapper per il notify
        bool publish(const OUTPUT_SAMPLE_TYPE &sample)
        {
            return this->notify(sample);
        }

        static constexpr uint32_t output_type_id()
        {
            return OUTPUT_SAMPLE_TYPE::type_id();
        }
    };
}