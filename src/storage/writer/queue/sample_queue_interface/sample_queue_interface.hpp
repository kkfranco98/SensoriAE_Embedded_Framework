#pragma once

#if defined(ESP32)

#include "../../sample_writer_interface/sample_writer_interface.hpp"

#include <Arduino.h>

namespace SensoriAE::Storage::Writer
{
    class Sample_Queue_Interface : public Sample_Writer_Interface
    {
    public:
        virtual ~Sample_Queue_Interface() {}

        virtual bool has_next() const = 0;

        virtual bool copy_next_to(Print &dst,
                                  size_t &out_len,
                                  char *out_id = nullptr,
                                  size_t out_id_len = 0) = 0;

        virtual bool pop_next() = 0;

        virtual bool maintenance_step(uint16_t max_ops = 1) = 0;
    };
}

#endif
