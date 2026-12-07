#pragma once

#if defined(ESP32)

#include <Arduino.h>

#include "sample/include.h"

namespace SensoriAE::Storage::Writer
{
    class Sample_Writer_Interface
    {
    public:
        virtual ~Sample_Writer_Interface() {}

        virtual bool begin() = 0;

        virtual void tick() {}

        virtual bool is_ready() = 0;

        virtual bool save(const Samples::Sample_Packet &packet) = 0;
    };
}

#endif