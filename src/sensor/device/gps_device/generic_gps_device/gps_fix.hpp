#pragma once

#include <TinyGPSPlus.h>
#include "UnixTime.h"
#include <cmath>
#include <cstdlib>

namespace SensoriAE::Device
{
    enum GPS_Field : uint32_t
    {
        Epoch      = 1U << 0,
        Position   = 1U << 1,
        Altitude   = 1U << 2,
        Speed      = 1U << 3,
        Course     = 1U << 4,
        Satellites = 1U << 5,
        HDOP       = 1U << 6,
        PDOP       = 1U << 7,
        VDOP       = 1U << 8
    };
}

namespace SensoriAE::Device::GPS_Detail
{
    // TinyGPS++ commits some cached values even when their terms are empty.
    // Track which terms were present in the sentence that passed its checksum.
    struct NMEA_Terms
    {
        uint32_t present = 0;
        unsigned index = 0;
        bool reading = false;

        void read(char c)
        {
            if (c == '$')
            {
                present = 0;
                index = 0;
                reading = true;
            }
            else if (reading)
            {
                if (c == '*' || c == '\r' || c == '\n')
                    reading = false;
                else if (c == ',' && index < 32)
                    ++index;
                else if (c != ',' && index < 32)
                    present |= uint32_t{1} << index;
            }
        }

        bool has(unsigned term) const { return term < 32 && (present & (uint32_t{1} << term)) != 0; }
        bool has_all(uint32_t terms) const { return (present & terms) == terms; }
    };

    struct DOP_Reading
    {
        float value = 0;
        unsigned priority = 0;

        void collect(TinyGPSCustom &source, bool term_present, unsigned talker_priority)
        {
            if (!source.isUpdated())
                return;

            const char *text = source.value();
            if (!term_present || talker_priority < priority)
                return;

            char *end = nullptr;
            const float parsed = static_cast<float>(std::strtod(text, &end));
            if (end != text && *end == '\0' && std::isfinite(parsed))
            {
                value = parsed;
                priority = talker_priority;
            }
        }
    };

    struct Pending_GPS_Fix
    {
        struct Coordinates
        {
            double latitude;
            double longitude;
        };

        int64_t epoch = 0;
        Coordinates rmc_location{};
        Coordinates gga_location{};
        int32_t speed = 0;    // Hundredths of a knot, as returned by TinyGPS++.
        int32_t course = 0;   // Hundredths of a degree.
        int32_t altitude = 0; // Hundredths of a meter.
        uint32_t satellites = 0;
        float hdop = 0;
        DOP_Reading pdop;
        DOP_Reading vdop;

        uint32_t rmc_utc = 0;
        uint32_t gga_utc = 0;
        uint32_t rmc_fields = 0;
        uint32_t gga_fields = 0;
        bool has_utc = false;
        bool multiple_utc_values = false;
        uint32_t first_utc = 0;

        void collect(TinyGPSPlus &gps, const NMEA_Terms &terms, UnixTime &unix_time)
        {
            if (!gps.time.isUpdated())
                return;

            const uint32_t utc = gps.time.value();
            const bool has_time = terms.has(1) && gps.time.hour() < 24 &&
                                  gps.time.minute() < 60 && gps.time.second() <= 60;
            if (has_time)
            {
                if (has_utc && first_utc != utc)
                    multiple_utc_values = true;
                else
                    first_utc = utc;
                has_utc = true;
            }

            // TinyGPS++ updates the date only on RMC and the time on both RMC and GGA.
            const bool is_rmc = gps.date.isUpdated();
            const bool location_updated = gps.location.isUpdated();
            if (is_rmc)
            {
                rmc_fields = 0;
                rmc_utc = utc;
                if (has_time && terms.has(9))
                {
                    const auto month = gps.date.month();
                    const auto day = gps.date.day();
                    if (month >= 1 && month <= 12 && day >= 1 && day <= 31)
                    {
                        unix_time.setDateTime(gps.date.year(), month, day,
                                              gps.time.hour(), gps.time.minute(), gps.time.second());
                        epoch = unix_time.getUnix();
                        rmc_fields |= GPS_Field::Epoch;
                    }
                }
                if (has_time && location_updated && terms.has_all(0x0FU << 3))
                {
                    rmc_location = {gps.location.lat(), gps.location.lng()};
                    rmc_fields |= GPS_Field::Position;
                }
                if (has_time && gps.speed.isUpdated() && terms.has(7))
                {
                    speed = gps.speed.value();
                    rmc_fields |= GPS_Field::Speed;
                }
                if (has_time && gps.course.isUpdated() && terms.has(8))
                {
                    course = gps.course.value();
                    rmc_fields |= GPS_Field::Course;
                }

                gps.date.value();
                gps.speed.value();
                gps.course.value();
            }
            else
            {
                gga_fields = 0;
                gga_utc = utc;
                if (has_time && location_updated && terms.has_all(0x0FU << 2))
                {
                    gga_location = {gps.location.lat(), gps.location.lng()};
                    gga_fields |= GPS_Field::Position;
                }
                if (has_time && gps.altitude.isUpdated() && terms.has(9))
                {
                    altitude = gps.altitude.value();
                    gga_fields |= GPS_Field::Altitude;
                }
                if (has_time && gps.satellites.isUpdated() && terms.has(7))
                {
                    satellites = gps.satellites.value();
                    gga_fields |= GPS_Field::Satellites;
                }
                if (has_time && gps.hdop.isUpdated() && terms.has(8))
                {
                    hdop = static_cast<float>(gps.hdop.hdop());
                    gga_fields |= GPS_Field::HDOP;
                }

                gps.altitude.value();
                gps.satellites.value();
                gps.hdop.value();
            }
            gps.location.rawLat();
        }

        uint32_t available_fields() const
        {
            if ((rmc_fields & GPS_Field::Epoch) == 0)
                return 0;

            uint32_t fields = rmc_fields;
            if (gga_utc == rmc_utc)
                fields |= gga_fields;

            // GSA has no UTC field. Use it only when the burst has a single fix time.
            if (!multiple_utc_values && pdop.priority != 0)
                fields |= GPS_Field::PDOP;
            if (!multiple_utc_values && vdop.priority != 0)
                fields |= GPS_Field::VDOP;
            return fields;
        }

        const Coordinates &location() const
        {
            return gga_utc == rmc_utc && (gga_fields & GPS_Field::Position)
                       ? gga_location
                       : rmc_location;
        }
    };
}
