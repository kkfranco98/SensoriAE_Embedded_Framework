#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace SensoriAE::Device::NMEA
{
    inline uint8_t compute_checksum(const char *body)
    {
        uint8_t checksum = 0;
        if (body != nullptr)
        {
            for (const char *p = body; *p; ++p)
                checksum ^= static_cast<uint8_t>(*p);
        }
        return checksum;
    }

    inline bool build_command(const char *body, char *output, size_t output_size)
    {
        if (body == nullptr || body[0] == '\0' || output == nullptr || output_size == 0)
            return false;

        const int len = std::snprintf(output, output_size, "$%s*%02X\r\n",
                                      body, static_cast<unsigned>(compute_checksum(body)));
        return len > 0 && static_cast<size_t>(len) < output_size;
    }
}
