#pragma once

#include <Arduino.h>
#include <cstddef>

namespace SensoriAE::Device::PMTK
{
    uint8_t compute_checksum(const char *body);
    bool build_command(const char *body, char *output, size_t output_size);
}
