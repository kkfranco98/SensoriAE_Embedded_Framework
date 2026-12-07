#pragma once

#include "sensor/observer/abstract_observer/abstract_observer.h"
#include "sensor/subject/include.h"

namespace SensoriAE
{
    class Connection_Manager; //? forward declaration
}

namespace SensoriAE::Dev_stuff
{
    class Abstract_Block : public Abstract_Observer
    {
    public:
        virtual void reset() = 0;
        // virtual const char *name() const { return "Block"; }
        // virtual bool is_enabled() const { return true; }

        // Default implementation succeeds without clearing any state.
        bool clear_all_updates() override { return true; }
    };
}