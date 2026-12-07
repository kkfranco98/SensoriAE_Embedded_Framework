#include "pmtk_builder.hpp"

#include "../nmea/nmea_command.hpp"

namespace SensoriAE::Device::PMTK
{
    uint8_t compute_checksum(const char *body)
    {
        return NMEA::compute_checksum(body);
    }

    bool build_command(const char *body, char *output, size_t output_size)
    {
        return NMEA::build_command(body, output, output_size);
    }
}
