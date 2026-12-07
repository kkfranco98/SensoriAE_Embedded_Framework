#pragma once

#include <Arduino.h>

#include "../gps_debug.hpp"
#include "../nmea/nmea_command.hpp"

#include <cctype>
#include <cstring>

namespace SensoriAE::Device::PAIR
{
    namespace Detail
    {
        inline int read_acknowledgement(Stream &serial, unsigned command_id)
        {
            char prefix[sizeof("$PAIR001,000,")];
            std::snprintf(prefix, sizeof(prefix), "$PAIR001,%03u,", command_id);
            constexpr size_t result_index = sizeof(prefix) - 1;
            constexpr size_t ack_size = sizeof("$PAIR001,000,0*00") - 1;
            char line[ack_size];
            size_t length = 0;

            const uint32_t started_ms = millis();
            constexpr uint32_t ack_timeout_ms = 500;
            while (static_cast<uint32_t>(millis() - started_ms) < ack_timeout_ms)
            {
                const int byte_read = serial.read();
                if (byte_read < 0)
                {
                    delay(1);
                    continue;
                }

                const char c = static_cast<char>(byte_read);
                GPS_Debug::print_rx_char(c);
                if (c == '$')
                    length = 0;
                else if (length == 0 || c == '\r')
                    continue;

                if (c == '\n')
                {
                    if (length == ack_size && std::memcmp(line, prefix, result_index) == 0 &&
                        line[result_index] >= '0' && line[result_index] <= '9' && line[result_index + 1] == '*')
                    {
                        line[result_index + 1] = '\0';
                        const unsigned checksum = NMEA::compute_checksum(line + 1);
                        char expected[3];
                        std::snprintf(expected, sizeof(expected), "%02X", checksum);
                        if (std::toupper(static_cast<unsigned char>(line[result_index + 2])) == expected[0] &&
                            std::toupper(static_cast<unsigned char>(line[result_index + 3])) == expected[1] &&
                            line[result_index] != '1')
                            return line[result_index] - '0';
                    }
                    length = 0;
                }
                else if (length < sizeof(line))
                {
                    line[length++] = c;
                }
                else
                {
                    length = 0;
                }
            }

            return -1;
        }
    }

    inline bool send_command(Stream &serial, unsigned command_id, const char *parameters)
    {
        if (command_id > 999 || parameters == nullptr)
            return false;

        char body[32];
        const int length = std::snprintf(body, sizeof(body), "PAIR%03u,%s", command_id, parameters);
        if (length < 0 || static_cast<size_t>(length) >= sizeof(body))
            return false;

        char command[sizeof(body) + 6];
        if (!NMEA::build_command(body, command, sizeof(command)))
            return false;

        GPS_Debug::print_tx_command(command);
        const size_t command_length = std::strlen(command);
        if (serial.write(reinterpret_cast<const uint8_t *>(command), command_length) != command_length)
        {
            SENSORIAE_GPS_DBG("[GPS TX] PAIR%03u write failed\n", command_id);
            return false;
        }

        const int result = Detail::read_acknowledgement(serial, command_id);
        if (result != 0)
            SENSORIAE_GPS_DBG("[GPS CFG] PAIR%03u ack result=%d (-1 means timeout)\n", command_id, result);

        return result == 0;
    }
}
