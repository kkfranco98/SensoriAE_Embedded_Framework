#pragma once

#include "sensor/subject/abstract_subject/abstract_subject.h"

#define SENSORIAE_SAMPLE_AS(TYPE, BASE_OBJ) \
    static_cast<const TYPE &>(BASE_OBJ)

namespace SensoriAE::Dev_stuff
{
    class Abstract_Observer
    {
    protected:
        uint64_t _last_update_in_microseconds = 0;
        bool _is_attached = false;

    public:
        // virtual ~Abstract_Observer() = default;

        virtual bool at_least_one_update() const { return _last_update_in_microseconds != 0; }
        virtual uint64_t get_last_update_in_microseconds(const int64_t &offset) const { return _last_update_in_microseconds + offset; }

        virtual bool is_ready() = 0;
        virtual bool clear_all_updates() = 0;

        friend class Abstract_Node;
        friend class Abstract_Subject;
        friend class Abstract_Block;

        virtual bool is_already_attached() const { return _is_attached; } // TODO forse ora non serve più che sia virtual

    private:
        virtual bool update(const Abstract_Sample &temp_sample) = 0;
    };
}
