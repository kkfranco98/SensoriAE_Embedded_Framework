#pragma once

#include <Arduino.h>

#include <inttypes.h>

namespace SensoriAE::Utility
{
    inline String to_string(uint64_t value)
    {
        char buf[32];
        snprintf(buf, sizeof(buf), "%" PRIu64, value);
        return String(buf);
    }

    inline String to_string(int64_t value)
    {
        char buf[32];
        snprintf(buf, sizeof(buf), "%" PRId64, value);
        return String(buf);
    }
}
