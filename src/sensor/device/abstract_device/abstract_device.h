#pragma once

#include "sensor/subject/include.h"
#include "utility/utility.h"

namespace SensoriAE::Device
{
    // helper: static_assert dipendente da template
    template <typename...> // TODO da spostare in device
    struct always_false : std::false_type
    {
    };
}

namespace SensoriAE::Dev_stuff
{
    class Abstract_Device
    {
    protected:
        bool _is_ready = false;

    public:
        virtual bool begin() = 0;
        virtual void refresh_value() = 0;
    };
}